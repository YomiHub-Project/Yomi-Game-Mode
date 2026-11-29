# genshin-fps-unlock (xiaonian233) — nguồn đóng gói trong Yomi-Game Mod Launcher 0.0.7

- Repo: https://github.com/xiaonian233/genshin-fps-unlock (sheet "Project GitHub" XXV.1), commit `dbdd2a1959dd2f940b39328256990a23e9af890e` (09/11/2026).
- Giấy phép: MIT, Copyright (c) 2024 RiceCake — xem `LICENSE`.
- Tệp: `main.cpp`, `inireader.h` (nguyên bản, không sửa).
- Build (tools_src/build_win_impl.ps1, `Invoke-BuildFpsUnlock`): MSVC x64 `/MT /O1 /std:c++17 /source-charset:utf-8 /execution-charset:.936`
  (giống `unlockfps.vcxproj` Release|x64, MultiByte), manifest `requireAdministrator`, ký `CN=Yomi-Project` → `tools\FpsUnlock\unlockfps.exe`.
- Cách Yomi dùng: chép exe vào `PackagesDir()\GI-FPS-Native\`, ghi `fps_config.ini` (`[Setting] Path=… FPS=… hide=1`) rồi chạy;
  công cụ tự mở game và chỉ sửa giá trị giới hạn FPS. Yomi không ghi bộ nhớ game. Không cần .NET.
