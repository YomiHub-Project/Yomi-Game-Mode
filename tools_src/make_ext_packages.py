#!/usr/bin/env python3
"""0.1.0 (Claude): build the content of the 14 *-Mod-Tool-Yomi repos (data/, src/windows/, docs) and their extension.json
"files[]" + "code{}" blocks (content store, docs/SPEC_0.1.0.md section 1).

Phase "stage":    copy data + code + standard files into each repo working tree (commit + push afterwards).
Phase "manifest": write extension.json files[] with URLs pinned to the pushed commit (raw.githubusercontent.com/<repo>/<commit>/<path>),
                  bump the extension version, write extensions.lock + the app copies extensions/<id>.json, update the website catalog.

Manifests keep "schema": 1 so 0.0.9 apps (which reject schema > 1) still install them and simply ignore files[]/code{}.
Usage: make_ext_packages.py stage|manifest --root <dir containing the repo clones> --app <Yomi-Game-Mode clone>
"""
import argparse, hashlib, json, os, re, shutil, subprocess, sys

EXT = {  # id: repo name
    'gi': 'Genshin-Impact-Mod-Tool-Yomi', 'hi3': 'Honkai-Impact-Mod-Tool-Yomi', 'hsr': 'Honkai-Star-Rail-Mod-Tool-Yomi',
    'wuwa': 'Wuthering-Waves-Mod-Tool-Yomi', 'zzz': 'Zenless-Zone-Zero-Mod-Tool-Yomi', 'ef': 'Arknight-Endfield-Mod-Tool-Yomi',
    'tof': 'Tower-Of-Fantasy-Mod-Tool-Yomi', 'ba': 'Blue-Archive-Mod-Tool-Yomi', 'pgr': 'Punishing-Gray-Raven-Mod-Tool-Yomi',
    'ag': 'Aether-Gazer-Mod-Tool-Yomi', 'sds': 'The-Seven-Deadly-Sins-Mod-Tool-Yomi', 'gta5': 'Grand-Theft-Auto-V-Mod-Tool-Yomi',
    'lol': 'League-Of-Legend-Mod-Tool-Yomi', 'w3': 'The-Witcher-3-Mod-Tool-Yomi',
}
# game-specific Windows code that moves out of the app repo (compiled from build\ext-src\<id>\ at build time)
CODE = {'gi': ['gitools.cpp', 'ui_gitools.cpp', 'gi41_table.inc', 'gi72_table.inc']}

# Sheet "Menu Mods" (51 items) - identical in every extension (sheet: every extension must have the same settings/buttons/layout)
MENU_GROUPS = [
    ('launch', 'Khởi chạy', 'Launch', ['Khởi chạy + Mod', 'Chạy không mod', 'Cài/Cập nhật Model Importer', 'Kiểm tra toàn vẹn',
                                      'Nạp lại mod (F10)', 'Chọn file game', 'Tự dò game']),
    ('folders', 'Thư mục & tiện ích', 'Folders & utilities', ['Mở thư mục Mods', 'Mở thư mục Importer', 'Tìm mod', 'Ứng dụng chạy kèm',
                                                             'Tạo shortcut', 'Đổi icon', 'Icon mặc định']),
    ('tools', 'Công cụ', 'Tools', ['Scrip Hook V', 'ReShade', 'Công cụ (game tương ứng)', 'Mẫu khởi chạy', 'Cập nhật bảng nhân vật',
                                   'Công cụ tạo mod (MIMITools)', 'Mở FrameAnalysis', 'Tài liệu MMT/MIMITools']),
    ('types', 'Loại mod', 'Mod types', ['3Dmigoto Mods', '.pak Mods', 'Mod Asset', 'Skin Menu', 'Tham số khởi chạy']),
    ('library', 'Thư viện mod', 'Mod library', ['Tìm mod theo tên, nhóm, phím,...', 'Nhập mod', 'Áp dụng lại tất cả', 'Nhập thư mục',
                                               'Làm mới cục bộ', 'Playlist', 'Làm mới', 'Bật/Tắt tất cả (thay bằng nút gạt)', 'Bật đã chọn',
                                               'Tắt đã chọn', 'Xoá đã chọn']),
    ('fix', 'Sửa & cập nhật', 'Fix & update', ['Mod Menu (Skin)', 'Sửa skin sau cập nhật game', 'Công cụ sửa mod', 'Dọn & kiểm tra mod',
                                              'Kiểm tra cập nhật mod', 'Cập nhật tất cả', 'Khôi phục game gốc', 'Xoá mod',
                                              'Danh sách skin cho Simple Trainer']),
    ('preset', 'Preset', 'Preset', ['Preset', 'Lưu preset', 'Áp dụng', 'Xoá']),
]


def sha256(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 16), b''):
            h.update(b)
    return h.hexdigest()


def write(p, data, binary=False):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, 'wb' if binary else 'w', **({} if binary else {'encoding': 'utf-8', 'newline': '\n'})) as f:
        f.write(data)


def gi41_json(app):
    src = open(os.path.join(app, 'src', 'gi41_table.inc'), encoding='utf-8').read()
    rows = re.findall(r'\{L"([0-9a-f]{8})", L"([0-9a-f]{8})", L"([0-9a-f]{8})", L"([^"]*)"\}', src)
    return {'schema': 1, 'tool': 'GameBanana 14912 "4.1 Fix All Character Mods" v2.6',
            'authors': 'SilentNightSound + hash collectors Donat, annplan, Zlevir, Cybertronm, LeoMods, Yorucchi, vp000; V2 script LeoMods',
            'license': 'used with permission', 'fields': ['position_vb', 'old_draw_vb', 'new_draw_vb', 'name'],
            'rows': [list(r) for r in rows]}


def gi72_json(app):
    src = open(os.path.join(app, 'src', 'gi72_table.inc'), encoding='utf-8').read()
    arrays = {m.group(1): re.findall(r'\{ "([0-9a-f]{8})", "([0-9a-f]{8})", "([^"]*)" \}', m.group(2))
              for m in re.finditer(r'static const Gi72Hash (kGi72_\d+)\[\] = \{(.*?)\n\};', src, re.S)}
    groups = [{'version': v, 'rows': [list(r) for r in arrays[a]]}
              for v, a, n in re.findall(r'\{ "([^"]+)", (kGi72_\d+), (\d+) \}', src)]
    maps = {m.group(1): [int(x) for x in m.group(2).split(',')] for m in re.finditer(r'static const int (kGi72Map_\d+)\[\] = \{([^}]*)\};', src)}
    remaps = [{'trigger': t, 'name': n, 'map': maps[a]} for t, n, a, c in
              re.findall(r'\{ "([0-9a-f]{8})", "([^"]+)", (kGi72Map_\d+), (\d+) \}', src)]
    for g, (v, a, n) in zip(groups, re.findall(r'\{ "([^"]+)", (kGi72_\d+), (\d+) \}', src)):
        assert len(g['rows']) == int(n), (v, len(g['rows']), n)
    return {'schema': 1, 'tool': 'GameBanana 16433 "7.2 Fix All Character Mods!" (GIFixVersion72.py v7.2)',
            'authors': 'Gustav0, LeoTorreZ, SilentNightSound', 'license': 'CC BY-NC-ND 4.0, used with the authors\' permission',
            'semantics': 'per version group, old == new and present = already updated -> stop the group; remaps checked after 4.1',
            'groups': groups, 'remaps': remaps}


def stage(root, app, website):
    menu = {'schema': 1, 'standard': 'Yomi-Game Mod Launcher Menu Mods (sheet "Menu Mods", 51 items, same layout in every extension)',
            'groups': [{'id': gid, 'vi': vi, 'en': en, 'items': items} for gid, vi, en, items in MENU_GROUPS]}
    assert sum(len(g['items']) for g in menu['groups']) == 51
    menu_text = json.dumps(menu, ensure_ascii=False, indent=2) + '\n'
    for eid, repo in EXT.items():
        d = os.path.join(root, repo.lower())
        if not os.path.isdir(d):
            sys.exit('missing clone ' + d)
        write(os.path.join(d, 'data', 'menu_mods.json'), menu_text)
        for kind, ext in (('hashdb', 'tsv'), ('hashfix', 'csv')):
            s = os.path.join(website, 'game-mod', kind, f'{eid}.{ext}')
            if os.path.isfile(s):
                write(os.path.join(d, 'data', f'{kind}.{ext}'), open(s, 'rb').read(), binary=True)
        if eid == 'gi':
            write(os.path.join(d, 'data', 'fix_gi41.json'), json.dumps(gi41_json(app), ensure_ascii=False, indent=1) + '\n')
            write(os.path.join(d, 'data', 'fix_gi72.json'), json.dumps(gi72_json(app), ensure_ascii=False, separators=(',', ':')) + '\n')
        code = CODE.get(eid, [])
        for f in code:
            write(os.path.join(d, 'src', 'windows', f), open(os.path.join(app, 'src', f), 'rb').read(), binary=True)
        note = ('# src/windows\n\nGame-specific Windows code of this extension, compiled into Yomi-Game Mod Launcher at build time '
                '(`tools_src/fetch_ext_src.ps1` reads `extensions.lock` and downloads these files pinned by commit + SHA-256).\n\n'
                + ('Files: ' + ', '.join('`' + f + '`' for f in code) + '\n' if code else
                   'This game uses only the shared engines of the app core (3Dmigoto / .pak / asset mods), so it has no game-specific '
                   'Windows code: shared code is kept once in the core instead of being copied into every extension.\n')
                + '\n# src/android\n\nKotlin counterpart for the Android app (Google Antigravity). Same rule: only game-specific code lives here.\n')
        write(os.path.join(d, 'src', 'README.md'), note)
        print('staged', eid, repo)


def git(d, *a):
    return subprocess.check_output(['git', '-C', d] + list(a), text=True).strip()


def bump(v):
    p = [int(x) for x in v.split('.')]
    return f'{p[0]}.{p[1] + 1}.0'


def manifest(root, app, website):
    lock = {'schema': 1, 'comment': 'Pinned game-specific code fetched at build time (tools_src/fetch_ext_src.ps1). Generated by make_ext_packages.py',
            'extensions': []}
    cat_path = os.path.join(website, 'game-mod', 'extensions.json')
    cat = json.load(open(cat_path, encoding='utf-8'))
    for eid, repo in EXT.items():
        d = os.path.join(root, repo.lower())
        commit = git(d, 'rev-parse', 'HEAD')
        m = json.load(open(os.path.join(d, 'extension.json'), encoding='utf-8'))
        files = []
        for base, role in (('data', None),):
            for dirpath, _, names in os.walk(os.path.join(d, base)):
                for n in sorted(names):
                    p = os.path.join(dirpath, n)
                    rel = os.path.relpath(p, d).replace(os.sep, '/')
                    r = ('menu' if n == 'menu_mods.json' else 'hashdb' if n.startswith('hashdb') else 'hashfix' if n.startswith('hashfix')
                         else 'fixtable' if n.startswith('fix_') else 'data')
                    files.append({'path': rel, 'sha256': sha256(p), 'size': os.path.getsize(p), 'role': r,
                                  'url': f'https://raw.githubusercontent.com/YomiHub-Project/{repo}/{commit}/{rel}'})
        m['files'] = files
        code = []
        for f in CODE.get(eid, []):
            p = os.path.join(d, 'src', 'windows', f)
            code.append({'path': f'src/windows/{f}', 'sha256': sha256(p), 'size': os.path.getsize(p)})
        m['code'] = {'repo': f'YomiHub-Project/{repo}', 'commit': commit, 'windows': 'src/windows', 'android': 'src/android'}
        old = m['version']
        m['version'] = bump(old)
        m['schema'] = 1   # 0.0.9 compatibility, see module docstring
        text = json.dumps(m, ensure_ascii=False, indent=2) + '\n'
        write(os.path.join(d, 'extension.json'), text)
        write(os.path.join(app, 'extensions', f'{eid}.json'), text)
        lock['extensions'].append({'id': eid, 'repo': f'YomiHub-Project/{repo}', 'commit': commit, 'files': code})
        for e in cat['extensions']:
            if e['id'] == eid:
                e['version'] = m['version']
        print(f'{eid:5} {old} -> {m["version"]}  files={len(files)} code={len(code)} commit={commit[:10]}')
    cat['updated'] = '2026-12-03'
    write(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + '\n')
    write(os.path.join(app, 'extensions.lock'), json.dumps(lock, ensure_ascii=False, indent=2) + '\n')


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('phase', choices=['stage', 'manifest'])
    ap.add_argument('--root', required=True)
    ap.add_argument('--app', required=True)
    ap.add_argument('--website', required=True)
    a = ap.parse_args()
    (stage if a.phase == 'stage' else manifest)(a.root, a.app, a.website)
