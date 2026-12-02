# 10 — Cấu trúc thư mục dự án

```
A.I Project - Game Mode/
├─ A.I Brain - Second Brain/      (13 tệp này — đọc trước)
├─ TECHNICAL_UPDATE_NOTES.md      (nhật ký kỹ thuật bắt buộc)
├─ Game - <7 game>/               (tài liệu/tài nguyên riêng từng game)
└─ Game Mod Launcher/             (MÃ NGUỒN = nội dung repo GitHub)
   ├─ src/            core.h ui.h main ui games config util log net i18n mods packages ui_game ui_settings
   ├─ loader/         yomiloader.cpp → YomiLoader64.exe
   ├─ res/            app.ico, logo.png, app/loader .manifest + .rc
   ├─ third_party/miniz/
   ├─ installer/      YomiGameModLauncher.nsi
   ├─ appx/           stage/{x86,x64,arm64}/AppxManifest.xml + Assets, BUILD_APPXBUNDLE.bat, cert/ (KHÔNG commit pfx)
   ├─ docs/           SPEC_0.0.1.md, ROADMAP.md, HANDOFF_ANTIGRAVITY.md
   ├─ tests/          stubs_ag.cpp (chỉ để kiểm tra biên dịch)
   ├─ QA/             script kiểm thử + install_log
   ├─ tools/          ffmpeg.exe (không commit)
   ├─ build/          exe đã build (obj-* không commit)
   ├─ Output/         Setup.exe, .appxbundle, .cer, 3 Portable zip, QA/{video,screenshots,testmods,portable-*}
   ├─ build.sh, package.sh, README.md, LICENSE (GPL-3.0), TECHNICAL_UPDATE_NOTES.md, AGENTS.md, PROGRESS_TIEN_DO.md
```


## Bổ sung 0.0.3
- `src/modmenu.cpp`, `res/loader.ico`, `docs/SPEC_0.0.3.md`, `tools_src/BUILD_WIN_0.0.3.bat`, `tools_src/sign_file.ps1`.
- `appx/cert/Yomi-Project.cer` (công khai), `Yomi-Project.pfx` + `pfx_password_yomi.txt` (bí mật, gitignore).
- `QA/10_GIA_LAP_GAME_GI.bat`, `QA/11_CAI_CHUNG_CHI_YOMI_ADMIN.bat`; `Output/QA/testmods_003/`, `Output/QA/0.0.3_screenshots/`, `Output/QA/video/0.0.3_*.mkv` (cục bộ).
- `Output/old_0.0.1/`, `Output/old_0.0.2/`: bản cũ (script build tự chuyển, không commit).

## Bổ sung 0.0.4
- `src/assetmods.cpp`, `linux/` (script, install.sh, AppRun, .desktop, icon), `tools_src/package_linux.sh`, `docs/SPEC_0.0.4.md`, `docs/EXTENSION_GUIDE.md`, `docs/LINUX.md`, `docs/GITHUB_ABOUT_0.0.4.md`, `extensions/{ba,pgr,ag,sds}.json`.
- Dữ liệu người dùng mới: `Data\AssetMods\<id>\`, `Data\Icons\`, `Data\Backups\` (FPS HSR/HI3).
- QA: `QA/12_GIA_LAP_GAME_BA.bat`, `QA/13_XEM_TEP_GAME_BA.bat`, `Output/QA/testmods_004/`, `Output/QA/icons_004/`, `Output/QA/fakegame/BlueArchive/`, `Output/QA/0.0.4_screenshots/`, `Output/old_0.0.3/`.


## Bổ sung 0.0.5
- `src/fomod.cpp`, `docs/SPEC_0.0.5.md`, `docs/EXTENSION_GUIDE.html`, `extensions/gta5.json`, `tools_src/BUILD_WIN_0.0.5.bat`, `tools_src/gen_guide_html.py`, `third_party/7zip/` (bin/<arch>/7zz.exe, License.txt, readme.txt). Bỏ `src/builtin_ext.inc` (trên D: còn tệp cũ do không xoá được — không dùng).
- Gói phát hành có thêm `7z\` và `docs\` cạnh exe.
- Dữ liệu người dùng: `Data\Extensions\catalog.cache`, `Data\Icons\ext\<id>.png`.
- QA: `QA/14_…`, `15_…`, `20_…`, `21_…`, `22_…`, `CHECK_CLAUDE_CORE.bat`, `DEBUG_TAR.bat`; `Output/QA/testmods_005/`, `Output/QA/fakegame/GTAV/`, `Output/QA/portable-005-x64/`, `portable-005b-x64/`, `old_0.0.4/`.
- Repo ngoài: `D:\A.I Project\GitHub\Yomi-Website\game-mod\`, `D:\A.I Project\GitHub\7zip\`.

## Bổ sung 0.0.8
- `src/importers.cpp`, `src/importers_fallback.inc`, `src/credits.cpp`, `src/credits_data.inc`; `docs/credits.json`, `docs/importers.json`, `docs/CREDITS.md`, `docs/SPEC_0.0.8.md`, `docs/HANDOFF_CODEX_0.0.8.md`; `PROGRESS_TIEN_DO.md` ở gốc.
- Repo `Yomi-Game-Mod-Model-Importer`: `importers.json`, `d3dx/*.ini`, README, CREDITS.
