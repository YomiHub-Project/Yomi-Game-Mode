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
