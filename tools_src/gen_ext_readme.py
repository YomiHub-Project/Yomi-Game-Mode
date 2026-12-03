#!/usr/bin/env python3
"""0.1.0 (Claude): README.md (template "Standard", The Documentation Compendium) for every *-Mod-Tool-Yomi repo.
Facts come from the repo's extension.json and docs/credits.json - nothing is typed per game by hand.
Usage: gen_ext_readme.py <repo dir> <repo name>
"""
import json, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CRED = json.load(open(os.path.join(ROOT, 'docs', 'credits.json'), encoding='utf-8'))['entries']
GROUP = {'gi': 'Genshin Impact Project', 'hi3': 'Honkai Impact Project', 'hsr': 'Honkai Star Rail Project', 'wuwa': 'Wuthering Waves Project',
         'zzz': 'Zenless Zone Zero Project', 'ef': 'Arknight: Endfield Project', 'tof': 'Tower Of Fantasy Project', 'ba': 'Blue Archive Project',
         'pgr': 'Punishing Gray Raven Project', 'ag': 'Aether Gazer Project', 'sds': 'The Seven Deadly Sins Project',
         'gta5': 'Grand Theft Auto V Project', 'lol': 'League Of Legend Project', 'w3': 'The Witcher 3 Project'}
ST = {'Integrated': 'đã tích hợp', 'Reference': 'tham khảo', 'NotIntegrated': 'không tích hợp', 'Unavailable': 'không còn tồn tại', 'Bundled': 'đi kèm'}
SITES = {'gamebanana': ('GameBanana', 'https://gamebanana.com/games/{}'), 'nexus': ('Nexus Mods', 'https://www.nexusmods.com/{}'),
         'curseforge': ('CurseForge', None), 'modrinth': ('Modrinth', None), 'thunderstore': ('Thunderstore', 'https://thunderstore.io/c/{}/'),
         'steamWorkshop': ('Steam Workshop', 'https://steamcommunity.com/app/{}/workshop/')}
WEB = {'moddb': ('ModDB', 'https://www.moddb.com/'), 'modworkshop': ('ModWorkshop', 'https://modworkshop.net/'), 'gta5mods': ('GTA5-Mods', 'https://www.gta5-mods.com/'),
       'runeforge': ('RuneForge', 'https://www.runeforge.io/'), 'modthesims': ('ModTheSims', 'https://modthesims.info/'),
       'planetminecraft': ('Planet Minecraft', 'https://www.planetminecraft.com/'), 'flightsimto': ('Flightsim.to', 'https://flightsim.to/'),
       'spacedock': ('SpaceDock', 'https://spacedock.info/')}


def loc(v, lang):
    return v.get(lang, '') if isinstance(v, dict) else (v or '')


def sites(m):
    out = []
    s = m.get('search', {}) or {}
    for k, (name, url) in SITES.items():
        v = s.get(k)
        if v:
            out.append(f'[{name}]({url.format(v)})' if url else name)
    for w in s.get('web', []) or []:
        if w in WEB:
            out.append(f'[{WEB[w][0]}]({WEB[w][1]})')
    return out


def render(d, repo):
    m = json.load(open(os.path.join(d, 'extension.json'), encoding='utf-8'))
    eid, ver = m['id'], m['version']
    nvi, nen = loc(m['name'], 'vi'), loc(m['name'], 'en')
    dvi, den = loc(m.get('description'), 'vi'), loc(m.get('description'), 'en')
    kind = 'Mod asset (chép đè tệp game, có sao lưu)' if m.get('modType') == 'asset' else f"3Dmigoto ({m.get('importer')})"
    exe = ', '.join(f'`{e}`' for e in m.get('exe', []))
    files = m.get('files', [])
    code = (m.get('code') or {})
    st = sites(m)
    authors = [e for e in CRED if e['group'] == GROUP.get(eid) and e['status'] in ('Integrated', 'Reference') and not e.get('nsfw')]
    tools = [f"- [{loc(t['name'], 'vi')}]({t['url']})" for t in m.get('toolLinks', [])]
    note = loc(m.get('contentNote'), 'vi')
    rows = '\n'.join(f"| `{f['path']}` | {f['role']} | {f['size']:,} B | `{f['sha256'][:12]}…` |" for f in files) or '| — | | | |'
    srcfiles = sorted(os.listdir(os.path.join(d, 'src', 'windows'))) if os.path.isdir(os.path.join(d, 'src', 'windows')) else []
    L = []
    L += ['<p align="center">',
          '  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode"><img width=120px height=120px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher"></a>',
          f'  <img width=96px height=96px src="https://yomihub-project.github.io/Yomi-Website/game-mod/icons/{eid}.png" alt="{nen}">', '</p>', '',
          f'<h3 align="center">{repo}</h3>', '', '<div align="center">', '',
          '[![Status](https://img.shields.io/badge/status-active-success.svg)]()',
          f'[![Extension](https://img.shields.io/badge/extension-{eid}%20{ver}-blue.svg)](extension.json)',
          '[![Launcher](https://img.shields.io/badge/launcher-%E2%89%A5%200.1.0-orange.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases)',
          '[![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](LICENSE)', '', '</div>', '', '---', '',
          f'<p align="center"> Extension <b>{nvi}</b> cho <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode">Yomi-Game Mod Launcher</a>: {dvi}.',
          f'    <br> {nen} extension for Yomi-Game Mod Launcher: {den}.', '</p>', '',
          '## 📝 Mục lục / Table of Contents',
          '- [Giới thiệu / About](#about)', '- [Cấu trúc gói 0.1.0 / Package layout](#package)', '- [Bắt đầu / Getting Started](#getting_started)',
          '- [Sử dụng / Usage](#usage)', '- [Kiểm thử / Running the tests](#tests)', '- [Phát hành / Deployment](#deployment)',
          '- [Xây dựng bằng / Built Using](#built_using)', '- [Đóng góp / Contributing](#contributing)', '- [Tác giả / Authors](#authors)',
          '- [Ghi nhận / Acknowledgements](#acknowledgement)', '',
          '## 🧐 Giới thiệu / About <a name = "about"></a>',
          'Mỗi game trong Yomi-Game Mod Launcher là một *extension* (mô hình kho extension của Aniyomi / Mangayomi / Nekoyomi). Extension **không nhúng sẵn** trong app: '
          'launcher đọc danh mục từ [Yomi-Website / game-mod](https://yomihub-project.github.io/Yomi-Website/game-mod/) rồi tải `extension.json` và các tệp dữ liệu từ kho này.', '',
          '| | |', '|---|---|', f'| Mã extension | `{eid}` |', f"| Phiên bản | `{ver}` (cần launcher ≥ `{m.get('minAppVersion', '0.0.2')}`; gói dữ liệu dùng từ `0.1.0`) |",
          f'| Kiểu mod | {kind} |', f'| Tệp game | {exe} |', f"| Nguồn tìm mod | {', '.join(st) if st else 'tìm toàn trang theo tên game'} |", '']
    if note:
        L += [f'> ⚠️ {note}', '']
    L += ['- Chỉ hỗ trợ **mod hình ảnh/skin**. Không có bot, macro, chỉnh bộ nhớ, vượt anti-cheat hay gian lận.', '',
          '## 📦 Cấu trúc gói 0.1.0 / Package layout <a name = "package"></a>',
          '| Thư mục | Nội dung |', '|---|---|',
          '| `extension.json` | mô tả game + `files[]` (đường dẫn, SHA-256, kích thước, URL ghim theo commit) + `code{}` |',
          '| `data/` | dữ liệu riêng game (bảng nhân vật, bảng sửa hash, bảng sửa mod…) và `menu_mods.json` (chuẩn Menu Mods 51 mục, giống hệt ở mọi extension) |',
          f"| `src/windows/` | mã C++ riêng game{': ' + ', '.join('`' + f + '`' for f in srcfiles) if srcfiles else ' (game này chỉ dùng engine chung của lõi app)'} — build lấy về theo `extensions.lock` |",
          '| `src/android/` | phần Kotlin riêng game cho app Android (khi có) |', '',
          '**Chống trùng lặp khi tải:** app lưu mỗi tệp đúng **một lần** trong kho nội dung theo SHA-256 (`Data\\Extensions\\store\\<aa>\\<sha256>`). '
          'Tệp đã có (cùng SHA-256, từ extension khác hoặc bản trước) không tải lại; cập nhật extension chỉ tải tệp đã đổi; gỡ extension chỉ xoá tệp không còn extension nào dùng.', '',
          '| Tệp | Vai trò | Kích thước | SHA-256 |', '|---|---|---|---|', rows, '']
    if code.get('commit'):
        L += [f"Mã nguồn ghim: `{code['repo']}@{code['commit'][:10]}`.", '']
    L += ['## 🏁 Bắt đầu / Getting Started <a name = "getting_started"></a>', '### Yêu cầu / Prerequisites',
          '- [Yomi-Game Mod Launcher](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/latest) ≥ `0.1.0` (Windows 7 SP1+ x86/x64, Windows 10+ ARM64, Android 6.0+, Linux qua Wine/Proton).',
          f'- Đã cài {nvi}.', '', '### Cài đặt / Installing',
          f'1. Mở launcher → **Cài đặt → Extension → Kho Extension** → chọn **{nvi}** → **Cài đặt**.',
          f'2. Hoặc **Thêm Repo Extension** → dán `YomiHub-Project/{repo}` (hoặc link website `https://yomihub-project.github.io/Yomi-Website/game-mod/`).', '',
          f'Open the launcher → **Settings → Extensions → Extension catalog** → **{nen}** → **Install**, or **Add extension repo** → `YomiHub-Project/{repo}`.', '',
          '## 🎈 Sử dụng / Usage <a name="usage"></a>',
          f'1. Chọn **{nvi}** ở thanh bên → **Tự dò game** hoặc **Chọn file game**.',
          '2. **Nhập mod** (.zip/.7z/.rar/.tar/.gz/.xz/.cab/.iso, tệp chia phần, thư mục) hoặc **Tìm mod** ngay trong app (trình duyệt trong app trên Windows 10+/Android).',
          '3. Menu Mods 51 mục giống nhau ở mọi game: bật/tắt, preset, playlist, Mod Menu (Skin), sửa skin sau cập nhật game, kiểm tra cập nhật mod…',
          '4. Bật/tắt extension: **Cài đặt → Extension** (mod được giữ nguyên).', '']
    if tools:
        L += ['**Công cụ (game tương ứng):**'] + tools + ['']
    L += ['> ⚠️ Mod có thể vi phạm điều khoản dịch vụ của game. Người dùng tự chịu rủi ro với tài khoản của mình.', '',
          '## 🔧 Kiểm thử / Running the tests <a name = "tests"></a>',
          'Launcher kiểm tra `extension.json` khi cài (JSON hợp lệ, `id` an toàn, tên exe không chứa đường dẫn, `files[]`: đường dẫn tương đối an toàn, SHA-256 64 hex, URL https) '
          'và kiểm SHA-256 từng tệp sau khi tải. Kiểm thử tự động: `YomiGameModLauncher.exe --selftest --exit` (mục v10 + ExtStore).', '',
          '## 🚀 Phát hành / Deployment <a name = "deployment"></a>',
          'Sửa `data/` hoặc `src/` → push → chạy `tools_src/make_ext_packages.py manifest` trong repo [Yomi-Game-Mode](https://github.com/YomiHub-Project/Yomi-Game-Mode) '
          '(ghi lại `files[]` theo commit mới, tăng `version`, cập nhật `extensions.lock` và danh mục Yomi-Website) → push. Launcher hiện **"Có bản cập nhật"**.', '',
          '## ⛏️ Xây dựng bằng / Built Using <a name = "built_using"></a>',
          '- JSON — [Hướng dẫn tạo Extension](https://github.com/YomiHub-Project/Yomi-Game-Mode/blob/main/docs/EXTENSION_GUIDE.md)',
          '- [Yomi-Game Mod Launcher](https://github.com/YomiHub-Project/Yomi-Game-Mode) — C++17 / Win32 native (Windows), Kotlin / Jetpack Compose (Android)', '',
          '## 🤝 Đóng góp / Contributing <a name = "contributing"></a>',
          'Mở issue hoặc pull request. Giữ nguyên tắc: chỉ mod hình ảnh, không gian lận, không đóng gói tài sản thương hiệu.', '',
          '## ✍️ Tác giả / Authors <a name = "authors"></a>',
          '- [YomiHub-Project](https://github.com/YomiHub-Project) — Publisher: **Yomi-Project** (extension, manifest, launcher).',
          '- Tác giả các dự án GitHub liên quan tới game này / Authors of the related GitHub projects:']
    L += [f"  - [{e['project']}]({e['url']}) — tác giả **{e['author']}**, giấy phép {e['license']} ({ST[e['status']]}{': ' + e['noteVi'] if e.get('noteVi') else ''})" for e in authors]
    L += ['- Danh sách đầy đủ (gồm dự án không tích hợp và lý do): **[CREDITS.md](CREDITS.md)**.', '',
          '## 🎉 Ghi nhận / Acknowledgements <a name = "acknowledgement"></a>',
          '- Mô hình extension: aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi. Quản lý mod: SpectrumQT/XXMI-Launcher, SilvVF/HoyoModManagerGo, '
          'jpbhatt21 & uyujkk/Integrated Mod Manager, Nexus-Mods/NexusMods.App.',
          '- Website: [Yomi-Website](https://yomihub-project.github.io/Yomi-Website/game-mod/) · [Tải về](https://yomihub-project.github.io/Yomi-Website/game-mod/download.html) · '
          '[Hướng dẫn](https://yomihub-project.github.io/Yomi-Website/game-mod/guide.html).',
          '- Tên, logo và nhãn hiệu game thuộc về chủ sở hữu tương ứng; dự án không liên kết với nhà phát hành.', '',
          '## Giấy phép / License', 'GPL-3.0 — xem [LICENSE](LICENSE).', '']
    open(os.path.join(d, 'README.md'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L))


if __name__ == '__main__':
    render(sys.argv[1], sys.argv[2])
