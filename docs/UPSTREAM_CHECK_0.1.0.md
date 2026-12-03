# Kiểm tra repo gốc 0.1.0 (UPSTREAM_CHECK)

Ngày: 03/12/2026 22:10–22:50 (Claude). Phạm vi: **237 repo GitHub** trong sheet "Project GitHub" — mục XXV (Game & Game Launcher MOD) + các dự án nêu ở dòng 29 Update Apps (Aniyomi, Mangayomi, Nekoyomi, Chromium, Browser Fingerprint, Cloudflare, CloudScraper, CloakBrowser, GIF Viewer, Rar/Zip Unpack, SiteCheck).
Cách làm: `git ls-remote HEAD` + tag mới nhất cho từng repo; so với commit ghi ở `UPSTREAM_CHECK_0.0.9.md` (baseline 0.0.9, 52 repo). Repo chưa có baseline nay được ghi baseline 03/12 để bản sau so sánh. Trạng thái tích hợp lấy từ `docs/credits.json` (253 mục; 0.1.0 thêm 111 mục, đọc LICENSE thật của từng repo).

Tổng hợp: {'Không đổi': 45, 'Baseline mới (03/12)': 180, '**CÓ CẬP NHẬT**': 6, 'Không truy cập được (git)': 6}.

Ghi chú quan trọng:
- 0.0.9 chỉ ghi 52/237 repo và hầu hết "chưa kết luận" → bản này lập baseline cho toàn bộ 237 repo và kết luận từng repo (Tích hợp / Tham khảo / Không tích hợp + lý do).
- Không tích hợp: cheat, hack, mod menu, bot/macro gameplay, vượt anti-cheat/anti-debug, vá 18+ can thiệp game, né Cloudflare/dấu vân tay trình duyệt (0.1.0 dùng WebView2 thật thay vì CloudScraper/CloakBrowser).
- Mangayomi (kodjodevf): git báo không truy cập được nhưng trang web vẫn hiện công khai → chưa xác minh, giữ trạng thái cũ.

| Repo | Nhóm | Trạng thái | Commit 0.0.9 | Commit 03/12 | Tag mới nhất | So với 0.0.9 | Kết luận / việc 0.1.0 |
|---|---|---|---|---|---|---|---|
| [bo3b/3Dmigoto](https://github.com/bo3b/3Dmigoto) | 3Dmigoto | Integrated | b52b130412 | b52b130412 | x32-Release | Không đổi |  |
| [alt3ri/AetherGazer_Data](https://github.com/alt3ri/AetherGazer_Data) | Aether Gazer Project | Reference | — | 9a0e927fbb | - | Baseline mới (03/12) |  |
| [qstdnx/AetherGazer-ahk](https://github.com/qstdnx/AetherGazer-ahk) | Aether Gazer Project | NotIntegrated | — | a18a51c3e7 | v3.1 | Baseline mới (03/12) | macro tự động |
| [Sid-1996/AetherGazer-SemiAuto-AHK](https://github.com/Sid-1996/AetherGazer-SemiAuto-AHK) | Aether Gazer Project | NotIntegrated | — | 946b3c4983 | v1.1.2 | Baseline mới (03/12) | macro tự động |
| [Absotively/Android](https://github.com/Absotively/Android) | Android Game Mod Project | Reference | — | 90da4b6ec0 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [afnanrashid110-wq/GameMode](https://github.com/afnanrashid110-wq/GameMode) | Android Game Mod Project | Reference | — | 656b64b2f6 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [AltairEaglewolf/GameAndroid3Module](https://github.com/AltairEaglewolf/GameAndroid3Module) | Android Game Mod Project | Reference | — | a0aa21c624 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [AmpedGems/Auto_ModMenu_Updator_Tool](https://github.com/AmpedGems/Auto_ModMenu_Updator_Tool) | Android Game Mod Project | NotIntegrated | — | be07a6745e | - | Baseline mới (03/12) | công cụ cập nhật mod menu |
| [Araib-Shafiq/play-games-module](https://github.com/Araib-Shafiq/play-games-module) | Android Game Mod Project | Reference | — | 58961d21d2 | 0.1.4.0 | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [aremis1984/AndroidAppMod](https://github.com/aremis1984/AndroidAppMod) | Android Game Mod Project | NotIntegrated | — | 591b8080f9 | - | Baseline mới (03/12) | sửa APK ứng dụng |
| [castle-engine/castle-model-viewer-mobile](https://github.com/castle-engine/castle-model-viewer-mobile) | Android Game Mod Project | Reference | — | 7b3986df98 | v1.7.1^{} | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [DarkSlim/Play-Game-Services-Android-Module-for-Godot](https://github.com/DarkSlim/Play-Game-Services-Android-Module-for-Godot) | Android Game Mod Project | Reference | — | 76f2213b92 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [engi26718-sketch/Tool-injector-Mod-Menu](https://github.com/engi26718-sketch/Tool-injector-Mod-Menu) | Android Game Mod Project | NotIntegrated | — | 2b98a33dec | v2.0.0^{} | Baseline mới (03/12) | công cụ tiêm mod menu |
| [GamerX3560/GamerX-Performance-Magisk-Module](https://github.com/GamerX3560/GamerX-Performance-Magisk-Module) | Android Game Mod Project | NotIntegrated | — | bcb2d84f8b | V2.23 | Baseline mới (03/12) | module Magisk cần root |
| [havenow/AndroidGameModify](https://github.com/havenow/AndroidGameModify) | Android Game Mod Project | NotIntegrated | — | f1390d6d43 | - | Baseline mới (03/12) | sửa bộ nhớ game Android |
| [huytu36/website-mod-game-android](https://github.com/huytu36/website-mod-game-android) | Android Game Mod Project | Reference | — | c153821779 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [LeadRDRK/UmaPatcher](https://github.com/LeadRDRK/UmaPatcher) | Android Game Mod Project | Reference | — | 078975a41d | v1.0.1 | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [mostafa4444/GameModularization](https://github.com/mostafa4444/GameModularization) | Android Game Mod Project | Reference | — | a7df8257ea | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [oobbb/Android-Mod-Menu-BNM](https://github.com/oobbb/Android-Mod-Menu-BNM) | Android Game Mod Project | NotIntegrated | — | bad8fd2bdb | - | Baseline mới (03/12) | mod menu tiêm vào game Android |
| [PixelXPro/Android-gaming-modules](https://github.com/PixelXPro/Android-gaming-modules) | Android Game Mod Project | Reference | — | e9d5486e5c | Gaming | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [realistis/App-Inventor-Extension-to-Godot-Android-Module](https://github.com/realistis/App-Inventor-Extension-to-Godot-Android-Module) | Android Game Mod Project | Reference | — | 1a591f6235 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [RusJJ/AndroidModLoader](https://github.com/RusJJ/AndroidModLoader) | Android Game Mod Project | Reference | — | ff1cd71cff | 1.2.1 | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [Shuu-Maiko/GameSync](https://github.com/Shuu-Maiko/GameSync) | Android Game Mod Project | Reference | — | 3f1ec037f5 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [TheRealJunior/Modded-Android-Games](https://github.com/TheRealJunior/Modded-Android-Games) | Android Game Mod Project | NotIntegrated | — | a4c5fed1f4 | - | Baseline mới (03/12) | APK game đã bị sửa |
| [thiagoperea/game_mode_android](https://github.com/thiagoperea/game_mode_android) | Android Game Mod Project | Reference | — | 96b8e4c450 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [tomluko/modules-for-android-games](https://github.com/tomluko/modules-for-android-games) | Android Game Mod Project | Reference | — | 3b53ae9495 | - | Baseline mới (03/12) | tham khảo mô-đun/công cụ game Android; không tích hợp mã |
| [aniyomiorg/aniyomi](https://github.com/aniyomiorg/aniyomi) | Aniyomi | Integrated | 97414446b8 | 97414446b8 | v0.18.2.1^{} | Không đổi | mô hình kho extension, Cài đặt ứng dụng, Giới thiệu |
| [Dr-hydra/Better-Endfield](https://github.com/Dr-hydra/Better-Endfield) | Arknight: Endfield Project | Reference | — | 4546c71673 | v4.3.2^{} | Baseline mới (03/12) | tham khảo tinh chỉnh Endfield |
| [DynamiByte/Endfield-Uncensored](https://github.com/DynamiByte/Endfield-Uncensored) | Arknight: Endfield Project | NotIntegrated | — | 17fecaa9a8 | v5.1.1 | Baseline mới (03/12) | vá runtime/tiêm DLL vào game (18+) |
| [EightySixK/Arknights-Endfield-FPS-Unlocker](https://github.com/EightySixK/Arknights-Endfield-FPS-Unlocker) | Arknight: Endfield Project | NotIntegrated | — | 0900219a4f | release | Baseline mới (03/12) | dùng ace_inject.dll can thiệp anti-cheat ACE |
| [jing-hy/EndfieldModController](https://github.com/jing-hy/EndfieldModController) | Arknight: Endfield Project | Integrated | b379f4ce49 | 866c08825e | v1.7.3 | **CÓ CẬP NHẬT** | v1.7.3: mốc tệp gốc (sao lưu/kiểm tra/khôi phục tệp hệ thống game chỉ từ bản đã xác minh), cache shader cũ đổi tên thay vì xoá; mod vật lý 18+ bỏ qua → ý tưởng đưa vào ROADMAP (Kiểm tra toàn vẹn/Khôi phục game gốc) |
| [SpectrumQT/EFMI-Package](https://github.com/SpectrumQT/EFMI-Package) | Arknight: Endfield Project | Integrated | 45e0ca07af | 45e0ca07af | v1.5.1 | Không đổi |  |
| [SpectrumQT/EFMI-Tools](https://github.com/SpectrumQT/EFMI-Tools) | Arknight: Endfield Project | Reference | — | b59d851db0 | v0.7.1 | Baseline mới (03/12) |  |
| [uyujkk/EndfieldBridge](https://github.com/uyujkk/EndfieldBridge) | Arknight: Endfield Project | Reference | — | c3608fea9d | v0.3.2^{} | Baseline mới (03/12) |  |
| [wakka810/3dmigoto-arknights-endfield](https://github.com/wakka810/3dmigoto-arknights-endfield) | Arknight: Endfield Project | Integrated | 431ab35d32 | 431ab35d32 | 431ab35 | Không đổi |  |
| [Agent-0808/BA-characters-internal-id](https://github.com/Agent-0808/BA-characters-internal-id) | Blue Archive Project | Reference | — | 948a06bd4a | v3.2.1 | Baseline mới (03/12) | tiện ích/dữ liệu BA (thay font/thuật ngữ, ID nhân vật) |
| [Agent-0808/BA-Favorites](https://github.com/Agent-0808/BA-Favorites) | Blue Archive Project | Reference | — | 8b896ae41a | - | Baseline mới (03/12) | tiện ích/dữ liệu BA (thay font/thuật ngữ, ID nhân vật) |
| [Agent-0808/BA-Font-Replacer](https://github.com/Agent-0808/BA-Font-Replacer) | Blue Archive Project | Reference | — | 4519cd4d2c | - | Baseline mới (03/12) | tiện ích/dữ liệu BA (thay font/thuật ngữ, ID nhân vật) |
| [Agent-0808/BA-Modding-Toolkit](https://github.com/Agent-0808/BA-Modding-Toolkit) | Blue Archive Project | Integrated | 05c596adc4 | 39700f3e24 | v2.13.0 | **CÓ CẬP NHẬT** | commit mới sau v2.13.0 (chưa có release) → theo dõi, chưa tích hợp |
| [Agent-0808/BA-Term-Replacer](https://github.com/Agent-0808/BA-Term-Replacer) | Blue Archive Project | Reference | — | 614b891ac6 | v1.0.0 | Baseline mới (03/12) | tiện ích/dữ liệu BA (thay font/thuật ngữ, ID nhân vật) |
| [Agent-0808/Blue-Archive-Mod-Loader](https://github.com/Agent-0808/Blue-Archive-Mod-Loader) | Blue Archive Project | Reference | — | c4c73b03c0 | - | Baseline mới (03/12) | tham khảo nạp mod BA (app dùng cách chép asset) |
| [Agent-0808/bluearchive-api-kivowiki](https://github.com/Agent-0808/bluearchive-api-kivowiki) | Blue Archive Project | Reference | — | c5b75fb177 | - | Baseline mới (03/12) | tiện ích/dữ liệu BA (thay font/thuật ngữ, ID nhân vật) |
| [dungdinhmanh/blue-archive-data](https://github.com/dungdinhmanh/blue-archive-data) | Blue Archive Project | Reference | — | 5fc84cf3ca | - | Baseline mới (03/12) |  |
| [dungdinhmanh/Blue-Archive-Linux](https://github.com/dungdinhmanh/Blue-Archive-Linux) | Blue Archive Project | Integrated | f3eb4f6429 | f3eb4f6429 | v0.2.0 | Không đổi | Linux/Wine |
| [dungdinhmanh/BlueArchiveAPI](https://github.com/dungdinhmanh/BlueArchiveAPI) | Blue Archive Project | Reference | — | dd0cd9d073 | - | Baseline mới (03/12) |  |
| [lihaohong6/BlueArchiveModels](https://github.com/lihaohong6/BlueArchiveModels) | Blue Archive Project | Reference | — | 06bb8e91b0 | - | Baseline mới (03/12) |  |
| [SchaleDB/SchaleDB](https://github.com/SchaleDB/SchaleDB) | Blue Archive Project | Reference | — | 70a2c4b898 | 1.1.6 | Baseline mới (03/12) | tên nhân vật cho Skin Menu |
| [abrahamjuliot/creepjs](https://github.com/abrahamjuliot/creepjs) | Browser Fingerprint | NotIntegrated | — | 10aa6724cd | - | Baseline mới (03/12) | kiểm tra dấu vân tay — không dùng |
| [eisman/fingerprintjs2](https://github.com/eisman/fingerprintjs2) | Browser Fingerprint | NotIntegrated | — | a776bef9cc | 1.3.0 | Baseline mới (03/12) | nhận dạng dấu vân tay trình duyệt — không dùng |
| [fingerprintjs/fingerprintjs](https://github.com/fingerprintjs/fingerprintjs) | Browser Fingerprint | NotIntegrated | — | 7a738d0e99 | v5.3.0^{} | Baseline mới (03/12) | nhận dạng/giả dấu vân tay trình duyệt — không dùng |
| [niespodd/browser-fingerprinting](https://github.com/niespodd/browser-fingerprinting) | Browser Fingerprint | NotIntegrated | — | f058947de2 | - | Baseline mới (03/12) | tài liệu né phát hiện bot — không dùng |
| [zhaotoday/fingerprint-browser](https://github.com/zhaotoday/fingerprint-browser) | Browser Fingerprint | NotIntegrated | — | adeac709df | - | Baseline mới (03/12) | trình duyệt giả dấu vân tay — không dùng |
| [chromium/chromium](https://github.com/chromium/chromium) | Chromium | Reference | — | 7659150a16 | pre_blink_merge | Baseline mới (03/12) | trình duyệt trong app 0.1.0 dùng Microsoft Edge WebView2 (nền Chromium) của Windows, không đóng gói Chromium |
| [CloakHQ/CloakBrowser](https://github.com/CloakHQ/CloakBrowser) | CloakBrowser | NotIntegrated | — | cda621bdee | v0.7.3^{} | Baseline mới (03/12) | trình duyệt né phát hiện bot — không dùng (WebView2 thật) |
| [VeNoMouS/cloudscraper](https://github.com/VeNoMouS/cloudscraper) | CloudScraper | NotIntegrated | — | 9ea528a867 | 3.0.0 | Baseline mới (03/12) | vượt bảo vệ Cloudflare — không làm; 0.1.0 dùng WebView2 (trình duyệt thật), người dùng tự qua bước kiểm tra |
| [dartraiden/curseforge-launcher](https://github.com/dartraiden/curseforge-launcher) | CurseForge | Reference | — | 20006f76d4 | v3 | Baseline mới (03/12) |  |
| [superstormer/cf-search](https://github.com/superstormer/cf-search) | CurseForge | Integrated | 65e4a600af | 65e4a600af | - | Không đổi |  |
| [ata4/gifiddle](https://github.com/ata4/gifiddle) | GIF Viewer | Reference | — | f1a9f67955 | - | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [CaptainCodeman/gif-player](https://github.com/CaptainCodeman/gif-player) | GIF Viewer | Reference | — | 54234731e5 | v0.0.2^{} | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [Cutta/GifView](https://github.com/Cutta/GifView) | GIF Viewer | Reference | — | d4f85d3755 | 1.6^{} | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [egeDevelops/GifViewer-Modern](https://github.com/egeDevelops/GifViewer-Modern) | GIF Viewer | Reference | — | edd7c0b398 | Release | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [morrow/gif-viewer](https://github.com/morrow/gif-viewer) | GIF Viewer | Reference | — | f91c51d475 | - | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [valentinpi/gif-viewer](https://github.com/valentinpi/gif-viewer) | GIF Viewer | Reference | — | 3d3bc40f4e | - | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [voidtools/voidImageViewer](https://github.com/voidtools/voidImageViewer) | GIF Viewer | Reference | — | 02a8acbeae | 1.0.0.15 | Baseline mới (03/12) | tham khảo xem trước ảnh GIF động (Windows: GDI+, Android: coil-gif) |
| [banana-org/GB.Net](https://github.com/banana-org/GB.Net) | GameBanana | Integrated | 1602cfdf82 | 1602cfdf82 | - | Không đổi |  |
| [banana-org/gbapi_basic_wrapper](https://github.com/banana-org/gbapi_basic_wrapper) | GameBanana | Integrated | 24fd244ca6 | 24fd244ca6 | - | Không đổi |  |
| [banana-org/Modboy](https://github.com/banana-org/Modboy) | GameBanana | Integrated | de760611c1 | de760611c1 | - | Không đổi |  |
| [banana-org/phaser_tanks](https://github.com/banana-org/phaser_tanks) | GameBanana | NotIntegrated | — | 80571e268b | - | Baseline mới (03/12) | game demo |
| [banana-org/testapp](https://github.com/banana-org/testapp) | GameBanana | Reference | — | d45cde5030 | - | Baseline mới (03/12) |  |
| [34736384/genshin-fps-unlock](https://github.com/34736384/genshin-fps-unlock) | Genshin Impact Project | Reference | — | 2b85d61dd0 | v3.5.0 | Baseline mới (03/12) | bản gốc của FPS Unlocker native |
| [ACIIL/mihoyo-face-normal-mask](https://github.com/ACIIL/mihoyo-face-normal-mask) | Genshin Impact Project | Reference | — | 59446359e8 | - | Baseline mới (03/12) | công cụ Blender cho người làm mod |
| [CODER-T101/genshin-mod-manager](https://github.com/CODER-T101/genshin-mod-manager) | Genshin Impact Project | Reference | — | 7fda0d1d11 | v2.0.0 | Baseline mới (03/12) | tham khảo quản lý mod |
| [darkfury41/Genshin-Adult-Mod](https://github.com/darkfury41/Genshin-Adult-Mod) | Genshin Impact Project | NotIntegrated | — | 88335f9632 | - | Baseline mới (03/12) | nội dung 18+ của bên thứ ba; app chỉ có bộ lọc NSFW |
| [festivities/Blender-GenshinPBR](https://github.com/festivities/Blender-GenshinPBR) | Genshin Impact Project | Reference | — | 403a75367b | v2.1 | Baseline mới (03/12) | shader Blender cho người làm mod (liên kết trong Tài liệu MMT) |
| [Genshin-Impact-Skinchanger/.github](https://github.com/Genshin-Impact-Skinchanger/.github) | Genshin Impact Project | NotIntegrated | — | 801305bece | - | Baseline mới (03/12) | skin changer đóng (không mã nguồn), link tải ngoài |
| [Genshin-Stella-Mod/Genshin-Impact-ReShade](https://github.com/Genshin-Stella-Mod/Genshin-Impact-ReShade) | Genshin Impact Project | Reference | — | e650b9409a | v8.12.2.0 | Baseline mới (03/12) | tham khảo ReShade; EULA không cho phân phối lại |
| [James081105/genshin-impact-mod](https://github.com/James081105/genshin-impact-mod) | Genshin Impact Project | Reference | — | 2e71f0ec99 | - | Baseline mới (03/12) | kho tài nguyên mod mẫu (không có LICENSE, không đóng gói) |
| [justsaishiko/Genshindle-hard-mode](https://github.com/justsaishiko/Genshindle-hard-mode) | Genshin Impact Project | NotIntegrated | — | 7144f1c004 | - | Baseline mới (03/12) | trò chơi đoán chữ web, không liên quan mod |
| [leoburns5345/Genshin-Impact-Mod-Menu](https://github.com/leoburns5345/Genshin-Impact-Mod-Menu) | Genshin Impact Project | NotIntegrated | — | 20985078a3 | - | Baseline mới (03/12) | mod menu gian lận |
| [leotorrez/GI-Model-Importer](https://github.com/leotorrez/GI-Model-Importer) | Genshin Impact Project | Integrated | ca6628fc23 | ca6628fc23 | - | Không đổi |  |
| [leotorrez/GI-Model-Importer-Assets](https://github.com/leotorrez/GI-Model-Importer-Assets) | Genshin Impact Project | Reference | — | 3c2c149a96 | - | Baseline mới (03/12) |  |
| [MakiseKurisu/Genshin.Models](https://github.com/MakiseKurisu/Genshin.Models) | Genshin Impact Project | Reference | — | 0548d5e122 | - | Baseline mới (03/12) | tham khảo cấu trúc model |
| [Nevvy/genshin-unlock](https://github.com/Nevvy/genshin-unlock) | Genshin Impact Project | NotIntegrated | — | 1b8951d206 | - | Baseline mới (03/12) | can thiệp bộ nhớ (FPS/FOV); dùng FPS Unlocker native thay thế |
| [roth37sintematik/Impact-Sex-AddOn](https://github.com/roth37sintematik/Impact-Sex-AddOn) | Genshin Impact Project | NotIntegrated | — | 737796d4a3 | - | Baseline mới (03/12) | nội dung 18+ của bên thứ ba; app chỉ có bộ lọc NSFW |
| [SilentNightSound/GI-Model-Importer](https://github.com/SilentNightSound/GI-Model-Importer) | Genshin Impact Project | Integrated | 0a98c8b18e | 0a98c8b18e | v7.0 | Không đổi |  |
| [SilentNightSound/GIMI-Package](https://github.com/SilentNightSound/GIMI-Package) | Genshin Impact Project | Integrated | 5c5328968d | 5c5328968d | v8.9.4 | Không đổi |  |
| [SpectrumQT/GI-FPS-Unlocker-Package](https://github.com/SpectrumQT/GI-FPS-Unlocker-Package) | Genshin Impact Project | Integrated | 3514eac3cc | 3514eac3cc | v3.3.2 | Không đổi |  |
| [SpectrumQT/GIMI-TEST](https://github.com/SpectrumQT/GIMI-TEST) | Genshin Impact Project | Integrated | 2400667abb | 2400667abb | v8.1.1 | Không đổi |  |
| [tokafew420/genshin-impact-tools](https://github.com/tokafew420/genshin-impact-tools) | Genshin Impact Project | Bundled | 184561c198 | 184561c198 | - | Không đổi | dữ liệu Công cụ Genshin trên Yomi-Website |
| [traveling-lumine/genshin_mod_manager](https://github.com/traveling-lumine/genshin_mod_manager) | Genshin Impact Project | Integrated | b3d7078dc5 | b3d7078dc5 | v1.6.0^{} | Không đổi | bật/tắt, preview |
| [wututua/Create_Download_Genshin_Fabric](https://github.com/wututua/Create_Download_Genshin_Fabric) | Genshin Impact Project | NotIntegrated | — | e941a0603c | v1.1.0^{} | Baseline mới (03/12) | mod Minecraft, không thuộc game được hỗ trợ |
| [xiaonian233/genshin-fps-unlock](https://github.com/xiaonian233/genshin-fps-unlock) | Genshin Impact Project | Bundled | dbdd2a1959 | dbdd2a1959 | 7.2 | Không đổi | FPS Unlocker native cho Genshin |
| [YJX-01/genshin-artifact-up-model](https://github.com/YJX-01/genshin-artifact-up-model) | Genshin Impact Project | Integrated | c62dca74e4 | c62dca74e4 | - | Không đổi | ý tưởng tính xác suất nâng thánh di vật (viết lại C++) |
| [lanylow/genshin-utility](https://github.com/lanylow/genshin-utility) | Genshin Utility | NotIntegrated | — | a1e60868cb | v1.6.8 | Baseline mới (03/12) | tiêm DLL vào game (menu INSERT, FPS/FOV) |
| [Fontaine512/grand-theft-auto-v-legacy-pc-mod-menu](https://github.com/Fontaine512/grand-theft-auto-v-legacy-pc-mod-menu) | Grand Theft Auto V Project | Unavailable | — | — | - | Không truy cập được (git) | repo đã bị xoá (404); mod menu gian lận |
| [FranklinClintonDev/gta-v-source-code-guide](https://github.com/FranklinClintonDev/gta-v-source-code-guide) | Grand Theft Auto V Project | Reference | — | 9bfc51fec0 | - | Baseline mới (03/12) |  |
| [Guad/NativeUI](https://github.com/Guad/NativeUI) | Grand Theft Auto V Project | Reference | — | 1c6bfd48a6 | 1.9.1 | Baseline mới (03/12) |  |
| [LukeRoss00/gta5-real-mod](https://github.com/LukeRoss00/gta5-real-mod) | Grand Theft Auto V Project | Reference | — | 00749fc582 | r7 | Baseline mới (03/12) | mod hình ảnh, người dùng nhập |
| [NarutoUA/gta5_fsr](https://github.com/NarutoUA/gta5_fsr) | Grand Theft Auto V Project | Reference | — | a9c1804312 | 1.0.4 | Baseline mới (03/12) | ASI hình ảnh |
| [Pocakking/BigBaseV2](https://github.com/Pocakking/BigBaseV2) | Grand Theft Auto V Project | NotIntegrated | — | 87599327c5 | - | Baseline mới (03/12) | base menu online |
| [Simon4188/gta5-gta-v-grand-theft-auto-vice-city-pro-patcher-installe](https://github.com/Simon4188/gta5-gta-v-grand-theft-auto-vice-city-pro-patcher-installe) | Grand Theft Auto V Project | Unavailable | — | — | - | Không truy cập được (git) | repo đã bị xoá (404) |
| [BuIlDaLiBlE/BetterHI3Launcher](https://github.com/BuIlDaLiBlE/BetterHI3Launcher) | Honkai Impact Project | Reference | — | 8e2e78375d | 1.6.20250624.0 | Baseline mới (03/12) | dò cài đặt |
| [heqyoufree/HonkaiImpactSkinID](https://github.com/heqyoufree/HonkaiImpactSkinID) | Honkai Impact Project | Integrated | be9d17637a | be9d17637a | - | Không đổi | mã skin HI3 cho hashdb |
| [leotorrez/HIMI-Package](https://github.com/leotorrez/HIMI-Package) | Honkai Impact Project | Integrated | d7241e7856 | d7241e7856 | v1.0.2 | Không đổi |  |
| [SilentNightSound/HI-Model-Importer](https://github.com/SilentNightSound/HI-Model-Importer) | Honkai Impact Project | Integrated | 00a888503b | 00a888503b | - | Không đổi |  |
| [SilentNightSound/HI-Model-Importer-Assets](https://github.com/SilentNightSound/HI-Model-Importer-Assets) | Honkai Impact Project | Integrated | 91a4ce9063 | 91a4ce9063 | - | Không đổi | bảng hash nhân vật HI3 (hashdb) |
| [agungmubarak1453/honkai-star-rail-modding-utility](https://github.com/agungmubarak1453/honkai-star-rail-modding-utility) | Honkai Star Rail Project | Reference | — | 273d20693a | - | Baseline mới (03/12) | tham khảo tiện ích mod HSR |
| [ReZeroE/StarRail](https://github.com/ReZeroE/StarRail) | Honkai Star Rail Project | Reference | — | 59830ce637 | - | Baseline mới (03/12) |  |
| [SilentNightSound/SR-Model-Importer](https://github.com/SilentNightSound/SR-Model-Importer) | Honkai Star Rail Project | Integrated | ecb4a4708b | ecb4a4708b | 1.1 | Không đổi |  |
| [SilentNightSound/SR-Model-Importer-Assets](https://github.com/SilentNightSound/SR-Model-Importer-Assets) | Honkai Star Rail Project | Integrated | eff6cdf613 | eff6cdf613 | - | Không đổi | bảng hash nhân vật HSR (hashdb) |
| [SpectrumQT/SRMI-Package](https://github.com/SpectrumQT/SRMI-Package) | Honkai Star Rail Project | Integrated | 5ed58b01de | 5ed58b01de | v2.4.3 | Không đổi |  |
| [Sycamore0/SRStudio](https://github.com/Sycamore0/SRStudio) | Honkai Star Rail Project | Reference | — | 33d6292f2c | v0.16.53 | Baseline mới (03/12) |  |
| [yyIntsuki/IniAnchor](https://github.com/yyIntsuki/IniAnchor) | Honkai Star Rail Project | Reference | — | b24fc5e243 | v1.0.1 | Baseline mới (03/12) | tham khảo sửa INI mod HSR |
| [SilvVF/HoyoModManagerGo](https://github.com/SilvVF/HoyoModManagerGo) | HoyoModManagerGo | Integrated | 36130df31e | 36130df31e | v0.0.82 | Không đổi |  |
| [SilvVF/mod_dini](https://github.com/SilvVF/mod_dini) | HoyoModManagerGo | Reference | — | a35e78d3bf | wutdud | Baseline mới (03/12) | thư viện INI của HoyoModManagerGo |
| [jpbhatt21/integrated-mod-manager](https://github.com/jpbhatt21/integrated-mod-manager) | Integrated Mod Manager | Integrated | 6151048e54 | 6151048e54 | WWMMv2.0.4 | Không đổi |  |
| [uyujkk/Integrated_Mod_Manager](https://github.com/uyujkk/Integrated_Mod_Manager) | Integrated Mod Manager | Integrated | 97baef4698 | 27cc3f0fe8 | v4.8.9^{} | **CÓ CẬP NHẬT** | v4.8.9: sắp "Mới cập nhật" theo ngày sửa GameBanana, nút A–Z nhân vật, nhân vật Endfield Kay/Mimino, đọc nhóm nhân vật ZZZ → **0.1.0 tích hợp**: danh sách nhân vật sắp A–Z (Windows), sắp xếp/lọc kết quả (Android A5, Windows B6) |
| [Alban1911/LeagueSkins](https://github.com/Alban1911/LeagueSkins) | League Of Legend Project | NotIntegrated | — | f79597412b | - | Baseline mới (03/12) | công cụ tiêm skin vào client đang chạy; dự án chỉ cài mod qua cslol-manager |
| [arronf2e/Vue2.0LOL](https://github.com/arronf2e/Vue2.0LOL) | League Of Legend Project | NotIntegrated | — | 8cb6aa4451 | - | Baseline mới (03/12) | trang web demo, không liên quan |
| [claudiowilson/LeagueJS](https://github.com/claudiowilson/LeagueJS) | League Of Legend Project | Reference | — | 04e86cf0be | 0.4.19 | Baseline mới (03/12) | thư viện Riot API, không dùng cho mod |
| [darkseal-org/lol-skins](https://github.com/darkseal-org/lol-skins) | League Of Legend Project | Reference | — | a9326ee42f | - | Baseline mới (03/12) | kho skin tham khảo; không đóng gói (tài sản Riot) |
| [Dcatna/LoLModManager](https://github.com/Dcatna/LoLModManager) | League Of Legend Project | Reference | — | d7875dfbae | 0.1 | Baseline mới (03/12) | tham khảo trình quản lý mod LoL |
| [LeagueToolkit/cslol-manager](https://github.com/LeagueToolkit/cslol-manager) | League Of Legend Project | Integrated | — | 23f230858b | release26 | Baseline mới (03/12) | trình cài mod LoL mà extension lol dùng làm "tệp game"; mod .fantome/.zip vào installed\<mod>\META,WAD |
| [LeagueToolkit/league-mod](https://github.com/LeagueToolkit/league-mod) | League Of Legend Project | Reference | — | 69f6583480 | ltk_pki-v0.1.5^{} | Baseline mới (03/12) | tham khảo cấu trúc gói mod LoL |
| [LeagueToolkit/LeagueToolkit](https://github.com/LeagueToolkit/LeagueToolkit) | League Of Legend Project | Reference | — | 76bf57bf4f | v4.1.0-beta.53 | Baseline mới (03/12) | tham khảo định dạng WAD/.fantome |
| [LeagueToolkit/ltk-manager](https://github.com/LeagueToolkit/ltk-manager) | League Of Legend Project | Reference | — | 577036ba9e | v1.34.0-rc.1 | Baseline mới (03/12) | tham khảo định dạng mod và quản lý profile |
| [Pupix/rift-explorer](https://github.com/Pupix/rift-explorer) | League Of Legend Project | Reference | — | b241f43d0d | v6.1.0 | Baseline mới (03/12) | công cụ xem LCU API, không dùng |
| [SilvVF/LoLModManager](https://github.com/SilvVF/LoLModManager) | League Of Legend Project | Reference | — | 26cf1d37ba | 0.1 | Baseline mới (03/12) | tham khảo trình quản lý mod LoL |
| [Skinz3/Legends](https://github.com/Skinz3/Legends) | League Of Legend Project | NotIntegrated | — | 10f853c3b0 | - | Baseline mới (03/12) | máy chủ giả lập LoL (không liên quan mod skin) |
| [YomiHub-Project/League-Of-Legend-Mod-Tool-Yomi](https://github.com/YomiHub-Project/League-Of-Legend-Mod-Tool-Yomi) | League Of Legend Project | Integrated | — | 3195624962 | - | Baseline mới (03/12) | repo extension lol của dự án |
| [StarBobis/MIMIBlender](https://github.com/StarBobis/MIMIBlender) | MIMITools Project | Reference | — | 23195867bb | v1.0.110 | Baseline mới (03/12) |  |
| [StarBobis/MIMITools](https://github.com/StarBobis/MIMITools) | MIMITools Project | Integrated | 7ec38459ef | 7ec38459ef | - | Không đổi | Hunting/FrameAnalysis |
| [kodjodevf/M-Extension-Server](https://github.com/kodjodevf/M-Extension-Server) | Mangayomi Project | Reference | — | — | - | Không truy cập được (git) | mô hình máy chủ/kho extension (03/12/2026: git không truy cập được, trang web vẫn hiện — chưa xác minh) |
| [kodjodevf/mangayomi](https://github.com/kodjodevf/mangayomi) | Mangayomi Project | Integrated | 8101a76cc7 | — | - | Không truy cập được (git) | mô hình kho extension, Cài đặt ứng dụng, Giới thiệu (03/12/2026: git không truy cập được, trang web vẫn hiện — chưa xác minh) |
| [Schnitzel5/ApkBridge](https://github.com/Schnitzel5/ApkBridge) | Mangayomi Project | Reference | — | cda8d92053 | v1.8 | Baseline mới (03/12) | tham khảo cầu nối extension (Android) |
| [Schnitzel5/mangayomi-custom-buttons](https://github.com/Schnitzel5/mangayomi-custom-buttons) | Mangayomi Project | Reference | — | 90ea43d4a2 | - | Baseline mới (03/12) | tham khảo nút tuỳ biến |
| [Schnitzel5/mangayomi-server](https://github.com/Schnitzel5/mangayomi-server) | Mangayomi Project | Reference | — | 5e2e41e398 | v0.1.0 | Baseline mới (03/12) | tham khảo máy chủ đồng bộ |
| [ClementJ18/moddb](https://github.com/ClementJ18/moddb) | ModDB | Integrated | 388ca84ae2 | 388ca84ae2 | v0.16.1^{} | Không đổi |  |
| [EpicMorg/modDB_downloader](https://github.com/EpicMorg/modDB_downloader) | ModDB | Integrated | e4d0a57d98 | e4d0a57d98 | sss | Không đổi |  |
| [lutris/lutris](https://github.com/lutris/lutris) | ModDB | Reference | — | ee74eda40e | v0.5.23 | Baseline mới (03/12) | tham khảo chạy game qua Wine trên Linux |
| [moddbms/ModDBMS.Server](https://github.com/moddbms/ModDBMS.Server) | ModDB | Reference | — | b53e56e7a2 | - | Baseline mới (03/12) |  |
| [moddbms/specification](https://github.com/moddbms/specification) | ModDB | Reference | — | 39003bf37a | - | Baseline mới (03/12) |  |
| [Seguaz/Nekoyomi](https://github.com/Seguaz/Nekoyomi) | Nekoyomi | Integrated | 680e243e3d | 680e243e3d | v0.20.6^{} | Không đổi | mô hình extension/repo/cài đặt |
| [CrackerCat/Riru-PunishingGrayRaven-Il2CppDumper](https://github.com/CrackerCat/Riru-PunishingGrayRaven-Il2CppDumper) | Punishing Gray Raven Project | NotIntegrated | — | 5448ab2330 | 1.1 | Baseline mới (03/12) | dump bộ nhớ Android |
| [Kengxxiao/Punishing_GrayRaven_Tab](https://github.com/Kengxxiao/Punishing_GrayRaven_Tab) | Punishing Gray Raven Project | NotIntegrated | — | d36135613b | - | Baseline mới (03/12) | công cụ bảng dữ liệu/datamine |
| [Roflane/PGRTool](https://github.com/Roflane/PGRTool) | Punishing Gray Raven Project | NotIntegrated | — | f102d66f3c | PGRTool_v1.2.2 | Baseline mới (03/12) | can thiệp tiến trình |
| [UserIsntAvailable/PgrTools](https://github.com/UserIsntAvailable/PgrTools) | Punishing Gray Raven Project | Reference | — | 55f9bc4216 | - | Baseline mới (03/12) | định dạng tệp |
| [aonez/Keka](https://github.com/aonez/Keka) | Rar/Zip Unpack Project | Reference | — | e9b41969e9 | v1.6.8 | Baseline mới (03/12) |  |
| [bitcookies/winrar-keygen](https://github.com/bitcookies/winrar-keygen) | Rar/Zip Unpack Project | NotIntegrated | — | 4d4f4c2407 | v4.3.1 | Baseline mới (03/12) | bẻ khoá bản quyền |
| [ip7z/7zip](https://github.com/ip7z/7zip) | Rar/Zip Unpack Project | Bundled | d3296e39e1 | d3296e39e1 | 26.06 | Không đổi | giải nén 7z/rar/… (7z\7zz.exe, chương trình riêng) |
| [libarchive/libarchive](https://github.com/libarchive/libarchive) | Rar/Zip Unpack Project | Integrated | 0e45d681e2 | d8f47bcb67 | v3.8.11^{} | **CÓ CẬP NHẬT** | commit mới sau v3.8.11 (chưa có release) → app dùng tar.exe của Windows, không đổi |
| [mholt/archiver](https://github.com/mholt/archiver) | Rar/Zip Unpack Project | Reference | — | 3ce15a5ce0 | v4.0.0-alpha.9^{} | Baseline mới (03/12) | nhận dạng định dạng |
| [mxmlnkn/ratarmount](https://github.com/mxmlnkn/ratarmount) | Rar/Zip Unpack Project | Reference | — | c2bef537bb | v1.3.0^{} | Baseline mới (03/12) |  |
| [peazip/PeaZip](https://github.com/peazip/PeaZip) | Rar/Zip Unpack Project | Integrated | 1643d16e8f | 1643d16e8f | 11.4.0 | Không đổi | dò 7z.exe của PeaZip |
| [sarensw/MacPacker](https://github.com/sarensw/MacPacker) | Rar/Zip Unpack Project | Reference | — | befdfd5251 | v1.4.0-beta.3^{} | Baseline mới (03/12) |  |
| [WirelessAlien/ZipXtract](https://github.com/WirelessAlien/ZipXtract) | Rar/Zip Unpack Project | Reference | — | c137bc1e07 | v7.1.1 | Baseline mới (03/12) | giải nén lồng/chia phần |
| [xevrion/hatchzip](https://github.com/xevrion/hatchzip) | Rar/Zip Unpack Project | Reference | — | 128a73453d | v0.1.13 | Baseline mới (03/12) |  |
| [cixtor/sitecheck](https://github.com/cixtor/sitecheck) | SiteCheck | Reference | — | 1102d2f3d1 | - | Baseline mới (03/12) | quét website, không tích hợp |
| [KSP-SpaceDock/SpaceDock](https://github.com/KSP-SpaceDock/SpaceDock) | SpaceDock | Integrated | — | b07739ea16 | - | Baseline mới (03/12) | nguồn Tìm mod SpaceDock (API spacedock.info) |
| [Nexus-Mods/fomod-installer](https://github.com/Nexus-Mods/fomod-installer) | The Nexus Mods app | Integrated | af3c8355b2 | af3c8355b2 | 1.2.1 | Không đổi | 0.0.5 |
| [Nexus-Mods/nexus-build-image](https://github.com/Nexus-Mods/nexus-build-image) | The Nexus Mods app | Reference | — | 59b6c7e9d7 | - | Baseline mới (03/12) |  |
| [Nexus-Mods/Nexus-Mod-Manager](https://github.com/Nexus-Mods/Nexus-Mod-Manager) | The Nexus Mods app | Reference | — | afb790bba0 | AntlrChange3.4 | Baseline mới (03/12) |  |
| [Nexus-Mods/nexus-release-image](https://github.com/Nexus-Mods/nexus-release-image) | The Nexus Mods app | Reference | — | 0df356cb7d | - | Baseline mới (03/12) |  |
| [Nexus-Mods/NexusMods.App](https://github.com/Nexus-Mods/NexusMods.App) | The Nexus Mods app | Integrated | 48284f38c2 | 48284f38c2 | v0.21.1 | Không đổi | nguồn Nexus, profile/preset |
| [Nexus-Mods/node-7z](https://github.com/Nexus-Mods/node-7z) | The Nexus Mods app | Reference | — | b75def8d0d | v0.2.0 | Baseline mới (03/12) | gọi 7z.exe |
| [Nexus-Mods/node-nexus-api](https://github.com/Nexus-Mods/node-nexus-api) | The Nexus Mods app | Integrated | f3f9728b40 | f3f9728b40 | - | Không đổi |  |
| [drianopinheiro/The-Seven-Deadly-Sins](https://github.com/drianopinheiro/The-Seven-Deadly-Sins) | The Seven Deadly Sins Project | Reference | — | 2ba2590b4f | - | Baseline mới (03/12) |  |
| [freevps2021/The-Seven-Deadly-Sins-Datamining](https://github.com/freevps2021/The-Seven-Deadly-Sins-Datamining) | The Seven Deadly Sins Project | Reference | — | 4165213d08 | 1.0 | Baseline mới (03/12) | tham khảo cấu trúc tệp 7DS (đường dẫn mod asset) |
| [JeSuisJo/7DSGC_Semi-LegitBot](https://github.com/JeSuisJo/7DSGC_Semi-LegitBot) | The Seven Deadly Sins Project | NotIntegrated | — | 2ff3155f78 | - | Baseline mới (03/12) | bot |
| [teslabyte/GrandCrossTranslationApp](https://github.com/teslabyte/GrandCrossTranslationApp) | The Seven Deadly Sins Project | Reference | — | a22f265ef2 | - | Baseline mới (03/12) |  |
| [Aelto/tw3-modlist-manager](https://github.com/Aelto/tw3-modlist-manager) | The Witcher 3 Project | Reference | — | c68713bf16 | v1.9 | Baseline mới (03/12) | tham khảo thứ tự nạp mod (mods.settings) |
| [AnotherSymbiote/WitcherScriptMerger](https://github.com/AnotherSymbiote/WitcherScriptMerger) | The Witcher 3 Project | Integrated | — | 76a62bd733 | 0.6.2 | Baseline mới (03/12) | liên kết trong Công cụ (game tương ứng) của w3 (toolLinks) |
| [CDPR-Modding-Documentation/REDkit-bugtracker](https://github.com/CDPR-Modding-Documentation/REDkit-bugtracker) | The Witcher 3 Project | Reference | — | c8b8e17d6c | - | Baseline mới (03/12) | tài liệu REDkit |
| [diwashrestha/WitcherAPI](https://github.com/diwashrestha/WitcherAPI) | The Witcher 3 Project | NotIntegrated | — | 764f36c8b7 | - | Baseline mới (03/12) | API dữ liệu cốt truyện, không liên quan mod |
| [djkovrik/W3ModMerger](https://github.com/djkovrik/W3ModMerger) | The Witcher 3 Project | Reference | — | 013acaa7dd | v0.5.1 | Baseline mới (03/12) | tham khảo gộp script |
| [exscape/SmoothUIRemastered](https://github.com/exscape/SmoothUIRemastered) | The Witcher 3 Project | Reference | — | d6c38728c7 | tools-v1.0.0 | Baseline mới (03/12) | mod mẫu để thử cài đặt |
| [Ferroxius/Smooth-GUI-for-Witcher-3-Complete-Edition](https://github.com/Ferroxius/Smooth-GUI-for-Witcher-3-Complete-Edition) | The Witcher 3 Project | Reference | — | f1220c62b3 | SmoothUI1.04 | Baseline mới (03/12) | mod mẫu để thử cài đặt |
| [glaze81/the-witcher-3-wild-hunt-remastered-mod-menu](https://github.com/glaze81/the-witcher-3-wild-hunt-remastered-mod-menu) | The Witcher 3 Project | NotIntegrated | — | 40e8f1bc12 | - | Baseline mới (03/12) | mod menu can thiệp gameplay (quy tắc dự án: không cheat/mod menu) |
| [rejuvenate7/WitcherNativeBridge](https://github.com/rejuvenate7/WitcherNativeBridge) | The Witcher 3 Project | Reference | — | 1cd4c63f60 | v2.0.0-remastered | Baseline mới (03/12) | tham khảo |
| [slackhideo/w3-modding](https://github.com/slackhideo/w3-modding) | The Witcher 3 Project | Reference | — | 22eb3d665a | - | Baseline mới (03/12) | tài liệu mod W3 |
| [stefan3372/The-WItcher-3-Mod-manager](https://github.com/stefan3372/The-WItcher-3-Mod-manager) | The Witcher 3 Project | Reference | — | e919376501 | - | Baseline mới (03/12) | tham khảo trình quản lý mod W3 |
| [Systemcluster/The-Witcher-3-Mod-manager](https://github.com/Systemcluster/The-Witcher-3-Mod-manager) | The Witcher 3 Project | Reference | — | b479d0691f | snapshot | Baseline mới (03/12) | tham khảo trình quản lý mod W3 |
| [Systemcluster/w3modmanager](https://github.com/Systemcluster/w3modmanager) | The Witcher 3 Project | Reference | — | a435c4a43a | - | Baseline mới (03/12) | tham khảo bố cục mods\ / dlc\ (assetWrap của w3) |
| [TorrentFlamingo/The-Witcher-3-Mod-Manager](https://github.com/TorrentFlamingo/The-Witcher-3-Mod-Manager) | The Witcher 3 Project | Reference | — | 0cce9e9e34 | - | Baseline mới (03/12) | tham khảo trình quản lý mod W3 |
| [YomiHub-Project/The-Witcher-3-Mod-Tool-Yomi](https://github.com/YomiHub-Project/The-Witcher-3-Mod-Tool-Yomi) | The Witcher 3 Project | Integrated | — | d2769f38dd | - | Baseline mới (03/12) | repo extension w3 của dự án |
| [elkar5334/thunderstore-mod-manager](https://github.com/elkar5334/thunderstore-mod-manager) | Thunderstore Mod Manager Project | — | — | — | - | Không truy cập được (git) |  |
| [apache1123/tof-tools](https://github.com/apache1123/tof-tools) | Tower Of Fantasy Project | Reference | — | e8429b63d7 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [biellSilva/toweroffantasy.api](https://github.com/biellSilva/toweroffantasy.api) | Tower Of Fantasy Project | Reference | — | 2b8c5b3c77 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [ceribe/tower-of-fantasy-assistant](https://github.com/ceribe/tower-of-fantasy-assistant) | Tower Of Fantasy Project | Reference | — | 3023794530 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [faberuser/tof-autopak](https://github.com/faberuser/tof-autopak) | Tower Of Fantasy Project | Reference | — | d756ea0dbd | v0.5 | Baseline mới (03/12) | tham khảo đóng gói .pak |
| [Hollow288/hotta-data-builder](https://github.com/Hollow288/hotta-data-builder) | Tower Of Fantasy Project | Reference | — | 665168b4d9 | v0.0.1 | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [Julienraptor01/OLD-ToF-Input-Patcher](https://github.com/Julienraptor01/OLD-ToF-Input-Patcher) | Tower Of Fantasy Project | NotIntegrated | — | 664d0de849 | - | Baseline mới (03/12) | sửa input/gameplay |
| [Koko-boya/TowerOfFantasy](https://github.com/Koko-boya/TowerOfFantasy) | Tower Of Fantasy Project | Reference | — | 533c2fe653 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [Kramar1337/Tower-of-Fantasy-AHK-flex](https://github.com/Kramar1337/Tower-of-Fantasy-AHK-flex) | Tower Of Fantasy Project | NotIntegrated | — | 8b28d1fbda | - | Baseline mới (03/12) | macro AHK tự động hoá gameplay |
| [Leoquinity/TowerOfFantasy-BypassDebuggerDetection](https://github.com/Leoquinity/TowerOfFantasy-BypassDebuggerDetection) | Tower Of Fantasy Project | NotIntegrated | — | c4dcf9e435 | - | Baseline mới (03/12) | vượt chống gỡ lỗi/anti-cheat |
| [MrKkyle/React-Project](https://github.com/MrKkyle/React-Project) | Tower Of Fantasy Project | Reference | — | 85aeeba172 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [nandakho/tools-of-fantasy](https://github.com/nandakho/tools-of-fantasy) | Tower Of Fantasy Project | Reference | — | a473cdc1fa | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [Riunia/ToFData](https://github.com/Riunia/ToFData) | Tower Of Fantasy Project | Reference | — | 2ab2bd6fa5 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [smilekritik/tof-datamine-site](https://github.com/smilekritik/tof-datamine-site) | Tower Of Fantasy Project | Reference | — | d27b08f68c | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [smmeneze/tower-of-fantasy-adult-enhancements](https://github.com/smmeneze/tower-of-fantasy-adult-enhancements) | Tower Of Fantasy Project | Reference | — | f1ab2e3f4f | - | Baseline mới (03/12) | chỉ hiện khi NSFW |
| [tadeoabbruzzese/TowerOfFantasy-Project](https://github.com/tadeoabbruzzese/TowerOfFantasy-Project) | Tower Of Fantasy Project | Integrated | 9cc8fc1dde | 9cc8fc1dde | - | Không đổi | .pak |
| [Tower-of-Fantasy-Cheats/.github](https://github.com/Tower-of-Fantasy-Cheats/.github) | Tower Of Fantasy Project | NotIntegrated | — | de3f8616ae | - | Baseline mới (03/12) | cheat |
| [xDelph/tower-of-fantasy-app](https://github.com/xDelph/tower-of-fantasy-app) | Tower Of Fantasy Project | Reference | — | 2e5d3d7f55 | - | Baseline mới (03/12) | dữ liệu/công cụ ToF, không liên quan cài mod |
| [TwintailTeam/KeqingUnlock](https://github.com/TwintailTeam/KeqingUnlock) | Twintail Project | Integrated | 4b6b5df96f | 4b6b5df96f | 1.2.1 | Không đổi | FPS HSR/HI3 |
| [TwintailTeam/TwintailLauncher](https://github.com/TwintailTeam/TwintailLauncher) | Twintail Project | Integrated | 0a0ad0c103 | 0a0ad0c103 | ttl-v2.5.4 | Không đổi | game-manifests, Linux |
| [laneiguanacanopy/Universal-Gaming-Hub-MultiGame](https://github.com/laneiguanacanopy/Universal-Gaming-Hub-MultiGame) | Universal Gaming Hub | Reference | — | 915b2525f7 | - | Baseline mới (03/12) | chỉ có README (ý tưởng hub đa game) |
| [FateRiddle/wuwa-mod](https://github.com/FateRiddle/wuwa-mod) | Wuthering Waves Project | Integrated | 3db1f0840a | 3db1f0840a | - | Không đổi | .pak |
| [JiuYue-sky/dsh-ww-auto-model-extractor](https://github.com/JiuYue-sky/dsh-ww-auto-model-extractor) | Wuthering Waves Project | Reference | — | c4996d9108 | v0.2.0^{} | Baseline mới (03/12) |  |
| [SpectrumQT/WWMI-Package](https://github.com/SpectrumQT/WWMI-Package) | Wuthering Waves Project | Integrated | 8425abaaae | 8425abaaae | v1.2.2 | Không đổi |  |
| [SpectrumQT/XXMI-Installer](https://github.com/SpectrumQT/XXMI-Installer) | XXMI Installer | Integrated | 74401ffa69 | 74401ffa69 | v0.6.0 | Không đổi |  |
| [SpectrumQT/XXMI-Launcher](https://github.com/SpectrumQT/XXMI-Launcher) | XXMI Launcher | Integrated | 4f5ef31cc2 | 4f5ef31cc2 | v2.5.0 | Không đổi |  |
| [crosire/reshade-shaders](https://github.com/crosire/reshade-shaders) | Yomi-Game-Mod-Fix | Reference | — | fd00221706 | - | Baseline mới (03/12) | shader ReShade người dùng tự cài qua ReShade (không đóng gói) |
| [EndlesslyFlowering/ReShade_HDR_shaders](https://github.com/EndlesslyFlowering/ReShade_HDR_shaders) | Yomi-Game-Mod-Fix | Reference | — | b1ada21b27 | 2026.09.10 | Baseline mới (03/12) | shader ReShade HDR (không đóng gói) |
| [leotorrez/LeoTools](https://github.com/leotorrez/LeoTools) | Yomi-Game-Mod-Fix | Bundled | 6c793466b7 | 6c793466b7 | offsetchanger2.3 | Không đổi | thư viện ORFix cho mod 3Dmigoto |
| [loyal37/loyaltools](https://github.com/loyal37/loyaltools) | Yomi-Game-Mod-Fix | Reference | — | a63daed69e | v1.8.3^{} | Baseline mới (03/12) | tài liệu shader/render tham khảo |
| [prod80/prod80-ReShade-Repository](https://github.com/prod80/prod80-ReShade-Repository) | Yomi-Game-Mod-Fix | Reference | — | 1c2ed5b093 | - | Baseline mới (03/12) | shader ReShade (không đóng gói) |
| [QianMo/Unity-Shader-From-Scratch](https://github.com/QianMo/Unity-Shader-From-Scratch) | Yomi-Game-Mod-Fix | Reference | — | 75bf1db2a8 | - | Baseline mới (03/12) | tài liệu shader/render tham khảo |
| [taecg/ShaderReference](https://github.com/taecg/ShaderReference) | Yomi-Game-Mod-Fix | Reference | — | 9318f89131 | - | Baseline mới (03/12) | tài liệu shader/render tham khảo |
| [Xiexe/Xiexes-Unity-Shaders](https://github.com/Xiexe/Xiexes-Unity-Shaders) | Yomi-Game-Mod-Fix | Reference | — | 46d540c2ca | v3.5.1 | Baseline mới (03/12) | tài liệu shader/render tham khảo |
| [YomiHub-Project/Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix) | Yomi-Game-Mod-Fix | Integrated | 14ece28e68 | 701b159b69 | external-tools-2026.12.02 | **CÓ CẬP NHẬT** | repo của dự án (701b159 GamingFix được phép phân phối lại) → 0.1.0 cập nhật CREDITS |
| [zauonlok/renderer](https://github.com/zauonlok/renderer) | Yomi-Game-Mod-Fix | Reference | — | 9ed5082f0e | v1.5 | Baseline mới (03/12) | tài liệu shader/render tham khảo |
| [Alexxxik1/ZenlessZoneZero-Toolkit](https://github.com/Alexxxik1/ZenlessZoneZero-Toolkit) | Zenless Zone Zero Project | NotIntegrated | — | c50276bcf9 | - | Baseline mới (03/12) | bộ công cụ can thiệp gameplay |
| [Aloy-Lockness11/ZenlessZoneZeroCharactersaAPI](https://github.com/Aloy-Lockness11/ZenlessZoneZeroCharactersaAPI) | Zenless Zone Zero Project | Reference | — | 86b66f2d5e | - | Baseline mới (03/12) | dữ liệu nhân vật ZZZ |
| [Amer302/zenless-zone-zero-mod-suite](https://github.com/Amer302/zenless-zone-zero-mod-suite) | Zenless Zone Zero Project | NotIntegrated | — | ef56f58c0f | - | Baseline mới (03/12) | bộ công cụ can thiệp gameplay |
| [DrHaZe1888/Zenless-Zone-Zero-Hack](https://github.com/DrHaZe1888/Zenless-Zone-Zero-Hack) | Zenless Zone Zero Project | NotIntegrated | — | 36823a2218 | - | Baseline mới (03/12) | hack/cheat |
| [gabi358/zenless-zone-zero-nsfw-patchworks](https://github.com/gabi358/zenless-zone-zero-nsfw-patchworks) | Zenless Zone Zero Project | NotIntegrated | — | bf27dc97e5 | - | Baseline mới (03/12) | nội dung 18+ can thiệp game |
| [hamidbram81-maker/zenless-zone-zero-mod-menu](https://github.com/hamidbram81-maker/zenless-zone-zero-mod-menu) | Zenless Zone Zero Project | NotIntegrated | — | 4cd75add83 | - | Baseline mới (03/12) | mod menu can thiệp gameplay |
| [htoopuae-blip/zenless-zone-zero-mod-menu](https://github.com/htoopuae-blip/zenless-zone-zero-mod-menu) | Zenless Zone Zero Project | Unavailable | — | — | - | Không truy cập được (git) | repo đã bị xoá, 404 |
| [leotorrez/ZZ-Model-Importer](https://github.com/leotorrez/ZZ-Model-Importer) | Zenless Zone Zero Project | Integrated | 4fb37188b8 | 4fb37188b8 | ZZMI-v1.0 | Không đổi |  |
| [leotorrez/ZZ-Model-Importer-Assets](https://github.com/leotorrez/ZZ-Model-Importer-Assets) | Zenless Zone Zero Project | Reference | — | e1673e8993 | - | Baseline mới (03/12) |  |
| [natanarcosta/zzz-mm](https://github.com/natanarcosta/zzz-mm) | Zenless Zone Zero Project | Reference | — | 298341c7c5 | v0.2.4 | Baseline mới (03/12) | tham khảo trình quản lý mod ZZZ |
| [OneDragon-Anything/ZenlessZoneZero-OneDragon](https://github.com/OneDragon-Anything/ZenlessZoneZero-OneDragon) | Zenless Zone Zero Project | NotIntegrated | — | a83b02e96c | v2.6.1 | Baseline mới (03/12) | tự động hoá gameplay (bot) |
| [Robensp4b/ZenlessZoneZero-EnhanceMenu](https://github.com/Robensp4b/ZenlessZoneZero-EnhanceMenu) | Zenless Zone Zero Project | NotIntegrated | — | 9bfaf6d287 | - | Baseline mới (03/12) | menu can thiệp gameplay |
| [Saktumi/My-Unity-Project-ZenlessZeroZone](https://github.com/Saktumi/My-Unity-Project-ZenlessZeroZone) | Zenless Zone Zero Project | NotIntegrated | — | f73b8bb04c | - | Baseline mới (03/12) | dự án Unity cá nhân, không liên quan |
| [Tian-W001/PeakyModManager_v3](https://github.com/Tian-W001/PeakyModManager_v3) | Zenless Zone Zero Project | Integrated | 33368473e0 | 40f67ebea5 | v1.4.0 | **CÓ CẬP NHẬT** | v1.4.0: icon trang phục, tối ưu chuyển menu, sửa tên trang phục → không có gì cần tích hợp |
| [Vonksdesu/ZZZ-Mod-Fixer](https://github.com/Vonksdesu/ZZZ-Mod-Fixer) | Zenless Zone Zero Project | Reference | — | 0aa483d6ab | zzz-mod-fixer-v2.4.0 | Baseline mới (03/12) | tham khảo sửa hash mod ZZZ (dùng chung cơ chế Sửa skin sau cập nhật game) |
| [zemcius/zenless-zone-zero-nsfw-enhancer](https://github.com/zemcius/zenless-zone-zero-nsfw-enhancer) | Zenless Zone Zero Project | NotIntegrated | — | f5a13a3485 | - | Baseline mới (03/12) | nội dung 18+ can thiệp game |
