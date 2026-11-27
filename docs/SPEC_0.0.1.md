# Yomi-Game Mod Launcher 0.0.1 — Đặc tả & phân công (SPEC)

> Đọc toàn bộ thư mục `A.I Brain - Second Brain` (ở `..\A.I Brain - Second Brain`) trước khi làm.
> Ngày lập: 2026-11-27. Người điều phối và tích hợp: **Claude**. Người thực hiện phần lớn module: **Google Antigravity (swarm)**.

## 1. Mục tiêu
Một launcher **native C++17 / Win32 API thuần** (không dùng Qt/.NET/Electron) gộp tính năng cốt lõi của:
XXMI Launcher, XXMI Installer, 3Dmigoto (bo3b + bản Endfield), GIMI/HIMI/SRMI/WWMI/ZZMI/EFMI Package,
HoyoModManagerGo, Integrated Mod Manager (uyujkk + jpbhatt21), genshin_mod_manager, PeakyModManager, Nexus Mods App
và màn hình Cài đặt kiểu Aniyomi / Mangayomi / Nekoyomi.

- Hỗ trợ 7 game, **tách biệt hoàn toàn**: mỗi game có thư mục Importer, Mods, Presets và cấu hình riêng, cùng màu nhấn riêng.
- Chạy trên Windows 7 SP1 trở lên (x86/x64) và Windows 10+ ARM64.
- Phải biên dịch được bằng **mingw-w64 GCC 13**, **llvm-mingw clang** và **MSVC**.
  - Không dùng `#pragma comment(lib)`. Thư viện link được khai báo trong `build.sh`.
  - Không dùng API mới hơn Windows 7. Nếu cần API mới thì nạp động bằng `GetProcAddress`.
  - Không dùng exception làm luồng điều khiển chính. Không dùng `<filesystem>`, vì nó làm phình kích thước và có lỗi trên mingw/Win7.
- Mọi chuỗi giao diện đều đi qua `T("key")` (hai ngôn ngữ: Tiếng Việt và English).
- Mọi lỗi (tải mod thất bại, ini lỗi, cài importer thất bại, khởi chạy thất bại) phải ghi `LOGE(...)` vào Nhật ký ứng dụng.

## 2. Bảng game (games.cpp — Claude)
| id | Game | Importer | Gói GitHub | exe | process | Inject |
|---|---|---|---|---|---|---|
| gi | Genshin Impact | GIMI | SilentNightSound/GIMI-Package | GenshinImpact.exe, YuanShen.exe | GenshinImpact.exe | Hook |
| hi3 | Honkai Impact 3rd | HIMI | leotorrez/HIMI-Package | BH3.exe | BH3.exe | Hook |
| hsr | Honkai: Star Rail | SRMI | SpectrumQT/SRMI-Package | StarRail.exe | StarRail.exe | Hook |
| wuwa | Wuthering Waves | WWMI | SpectrumQT/WWMI-Package | Wuthering Waves.exe, Client-Win64-Shipping.exe | Client-Win64-Shipping.exe | Direct |
| zzz | Zenless Zone Zero | ZZMI | leotorrez/ZZMI-Package | ZenlessZoneZero.exe | ZenlessZoneZero.exe | Hook |
| ef | Arknights: Endfield | EFMI | SpectrumQT/EFMI-Package | Endfield.exe | Endfield.exe | Direct |
| tof | Tower of Fantasy | 3DMIGOTO | bo3b/3Dmigoto | QRSL.exe | QRSL.exe | CbtLoader |

XXMI libs: `SpectrumQT/XXMI-Libs-Package` (asset `XXMI-PACKAGE-v*.zip`) → `PackagesDir()\XXMI` (chứa `d3d11.dll`, `d3dcompiler_47.dll`, `3dmloader.dll`).
Khi cài importer thì copy `d3d11.dll` và `d3dcompiler_47.dll` vào `ImporterDir(g)`, rồi ghi vào `d3dx.ini` mục `[Loader] target=<processExe>` và `loader=YomiLoader64.exe`.

## 3. Cấu trúc mã nguồn
```
Game Mod Launcher/
  src/core.h, ui.h          (hợp đồng chung — Claude)
  src/main.cpp              (cửa sổ chính, sidebar game, chuyển trang — Claude)
  src/ui.cpp                (theme, Row control, VStack, InputBox — Claude)
  src/games.cpp, config.cpp, util.cpp, log.cpp, net.cpp (Claude)
  src/i18n.cpp              (Antigravity)
  src/mods.cpp              (Antigravity)
  src/packages.cpp          (Antigravity)
  src/ui_game.cpp           (Antigravity)
  src/ui_settings.cpp       (Antigravity)
  loader/yomiloader.cpp     (Antigravity) -> YomiLoader64.exe (x64, requireAdministrator)
  third_party/miniz/        (Claude)
  res/                      (icon, manifest, .rc — Claude)
  build.sh, installer/, appx/ (Claude)
```

## 4. Đặc tả module giao cho Antigravity

### 4.1 `src/i18n.cpp`
- Bảng `struct { const char* key; const wchar_t* vi; const wchar_t* en; }` được sắp xếp để tra cứu nhị phân (hoặc dùng map khởi tạo một lần).
- Hàm `T(key)` trả về chuỗi theo `Cfg().lang`. Nếu key không tồn tại thì trả về key đó dưới dạng widened, dùng buffer tĩnh. Hàm không bao giờ trả về null.
- Tiếng Việt phải có **dấu đầy đủ** (dùng `L"ế"`… hoặc lưu file UTF-8 kèm cờ `-finput-charset=UTF-8`; nên dùng cách lưu UTF-8 không BOM).
- Phải có đủ key cho mọi chuỗi trong ui_game, ui_settings, main (Claude sẽ dùng các key `nav.*`, `app.*`, `update.*`, `log.*`, `err.*` do i18n.cpp định nghĩa).

### 4.2 `src/mods.cpp` — Quản lý mod (gộp từ HoyoModManagerGo, IMM, genshin_mod_manager, Peaky)
- `ScanMods`: duyệt `ModsDir(g)`.
  - Một thư mục là "mod" nếu nó (hoặc thư mục con tối đa 3 cấp) chứa file `.ini`.
  - Thư mục cấp 1 không có ini nhưng có các thư mục con là mod được coi là **nhóm/nhân vật** (`category`).
  - Bỏ qua tên bắt đầu bằng `.`.
- Mod bị tắt khi tên bắt đầu bằng `DISABLED` (không phân biệt hoa thường, theo quy ước 3Dmigoto). `SetModEnabled` đổi tên thành `DISABLED <tên>` hoặc bỏ tiền tố. Nếu đã có thư mục trùng tên thì báo lỗi, không ghi đè.
- Ảnh preview: ưu tiên `preview.*` rồi đến `*.png|*.jpg|*.jpeg` đầu tiên ở gốc mod.
- Phím tắt: đọc các dòng `key = ...` trong mọi `.ini` của mod (bỏ comment `;`), lấy tối đa 8 phím không trùng. Chuẩn hoá `VK_F5` thành `F5` và `no_modifiers VK_UP` thành `UP`.
- `iniCount` là số file ini. Mod không có ini hoặc không đọc được ini thì đặt `iniError` và gọi `LOGW`.
- `ImportModArchive`: chỉ hỗ trợ `.zip` qua `ExtractZip`.
  - Giải nén vào `TempDir()\import_<tick>`.
  - Nếu bên trong chỉ có một thư mục gốc thì dùng thư mục đó, ngược lại dùng tên file zip.
  - Chuyển vào `ModsDir(g)`. Nếu trùng tên thì thêm hậu tố ` (2)`.
  - `.7z` và `.rar` thì trả lỗi "chưa hỗ trợ — lộ trình 0.0.2" và ghi `LOGE`.
- `ImportModFolder`: copy thư mục vào `ModsDir(g)`.
- `DeleteMod`: `MoveToRecycleBin`.
- Preset: lưu file UTF-8 `PresetsDir(g)\<tên>.txt`, mỗi dòng là `displayName` của mod đang bật. `ApplyPreset` bật đúng các mod có trong danh sách và tắt phần còn lại, ghi log từng mod lỗi. Không đổi trạng thái mod không tìm thấy.

### 4.3 `src/packages.cpp` — Model Importer và khởi chạy (gộp từ XXMI Launcher / Installer / 3Dmigoto)
- `GetImporterStatus`:
  - Đọc phiên bản từ `ImporterDir(g)\Core\<IMPORTER>\main.ini` (dòng `global $version = 0.81`, XXMI dùng regex `^global \$version = (\d+)\.*(\d)(\d*)`).
  - WWMI đọc `Core\WWMI\WuWa-Model-Importer.ini` (dòng `global $wwmi_version`).
  - ToF thì kiểm tra có `d3d11.dll` và `d3dx.ini` hay không.
  - Libs: `PackagesDir()\XXMI\3dmloader.dll`, phiên bản lưu trong `PackagesDir()\XXMI\yomi_version.txt` (ghi sau khi cài).
- `InstallOrUpdateImporter` (chạy trên luồng phụ, báo `progress(pct, text)`):
  1. Nếu `g.usesXxmiLibs`: gọi `GetLatestRelease(L"SpectrumQT", L"XXMI-Libs-Package")`, lấy asset có chứa `XXMI-PACKAGE`, tải về `TempDir()`, giải nén vào `PackagesDir()\XXMI`, ghi `yomi_version.txt`.
  2. Gọi `GetLatestRelease(g.pkgOwner, g.pkgRepo)` và lấy asset có tên chứa `g.assetMatch` và kết thúc bằng `.zip`. Với 3Dmigoto thì lấy asset `3Dmigoto-*.zip` và chỉ dùng thư mục con `x64` bên trong.
  3. Sao lưu `d3dx.ini` hiện có (`d3dx.ini.yomi-backup`), giải nén vào thư mục tạm rồi copy đè vào `ImporterDir(g)`. **Không xoá `Mods\` và `ShaderFixes\` của người dùng.**
  4. Copy `d3d11.dll` và `d3dcompiler_47.dll` từ libs vào importer, rồi gọi `UpdateD3dxLoaderSection(ini, g.processExe, L"YomiLoader64.exe")`.
  5. Tạo `Mods\` nếu chưa có. Ghi log từng bước, khi lỗi thì trả `err` có thông điệp rõ ràng.
- `UpdateD3dxLoaderSection`: sửa từng dòng trong `[Loader]` (thay hoặc thêm `target =` và `loader =`), giữ nguyên mọi dòng khác, encoding và kiểu xuống dòng.
- `AutoDetectGameExe`:
  - Quét `HKLM/HKCU\...\Uninstall\*` (cả WOW6432Node) theo `InstallLocation`/`DisplayIcon`.
  - Quét các ổ `C:`..`Z:` với các đường dẫn phổ biến: `\Program Files\<hint>`, `\Games\<hint>`, `\HoYoPlay\games\<hint>`, `\Program Files\HoYoPlay\games\<hint>`, `\Program Files\Epic Games\...`, `\SteamLibrary\steamapps\common\...` (tối đa 2 cấp con tìm exeNames).
  - Kết quả là danh sách đường dẫn exe duy nhất, phải chạy dưới 3 giây.
- `LaunchGame`:
  - `withMods == false`: dùng `ShellExecuteEx` với exe + `launchArgs`, `lpVerb = NULL` (để manifest của game tự xin quyền admin).
  - `withMods == true`: kiểm tra importer đã cài, rồi chạy `ExeDir()\YomiLoader64.exe` bằng `ShellExecuteEx` (`runas`) với tham số:
    `--mode hook|direct|cbt --exe "<gameExe>" --process <processExe> --dll "<ImporterDir>\d3d11.dll" --loader "<PackagesDir>\XXMI\3dmloader.dll" --args "<launchArgs>" --log "<LogsDir>\loader.log"`
  - Chờ tối đa 2 phút lấy exit code (chạy trong luồng phụ do caller tạo). Exit code khác 0 thì đọc `loader.log`, ghi `LOGE`, trả `err`.

### 4.4 `loader/yomiloader.cpp` → `YomiLoader64.exe`
Ứng dụng GUI subsystem x64, không có cửa sổ, chỉ ghi log ra `--log`.
- `--mode hook`:
  - `LoadLibraryW(loader)`, lấy `HookLibrary(LPCWSTR dll, HHOOK*, HANDLE*)`, `WaitForInjection(LPCWSTR dll, LPCWSTR process, int timeoutSec)`, `UnhookLibrary(HHOOK*, HANDLE*)`. Mã lỗi 100/200/300/400 theo XXMI.
  - Hook xong thì khởi chạy game (`ShellExecuteExW`, thư mục làm việc là thư mục của exe), rồi `WaitForInjection(dll, process, 60)`, cuối cùng Unhook.
  - Exit code: 0 là OK, 2 là lỗi hook, 3 là không khởi chạy được game, 4 là hết thời gian chờ inject.
- `--mode direct`: khởi chạy game, dò process theo tên (Toolhelp32) mỗi 100 ms trong tối đa 60 giây, rồi gọi `Inject(DWORD pid, LPCWSTR dll, int timeoutSec)` từ `3dmloader.dll`.
- `--mode cbt` (3Dmigoto gốc của bo3b): `LoadLibraryW(dll)`, lấy `CBTProc`, `SetWindowsHookExW(WH_CBT, CBTProc, hmod, 0)`. Khởi chạy game, chờ process xuất hiện và tồn tại tối thiểu 15 giây (tối đa 60 giây), sau đó `UnhookWindowsHookEx`.
- Manifest `requireAdministrator` (Claude lo phần resource). Chỉ dùng kernel32/user32/shell32. Khởi chạy phải chạy đúng khi đường dẫn có dấu tiếng Việt và khoảng trắng.

### 4.5 `src/ui_game.cpp` — Trang game (class `YomiGamePage`)
Bố cục từ trên xuống, theo màu nhấn của game:
1. **Header**: tên game (`fontTitle`, chấm màu accent), dòng phụ: Importer + trạng thái (`Đã cài vX` / `Chưa cài`), libs XXMI, đường dẫn game.
2. **Hàng nút** (`RowKind::Button`):
   - `Khởi chạy + Mod` (primary): disable nếu chưa cài importer hoặc chưa có exe.
   - `Chạy không mod`
   - `Cài/Cập nhật Model Importer`
   - `Chọn file game…`
   - `Tự dò game`
   - `Mở thư mục Mods`
   - `Mở thư mục Importer`
3. **Thanh mod**:
   - Ô tìm kiếm (lọc theo tên, nhóm, phím).
   - Nút `Nhập mod (.zip)`, `Nhập thư mục`, `Làm mới`, `Bật tất cả`, `Tắt tất cả`.
   - Combobox Preset kèm nút `Lưu preset`, `Áp dụng`, `Xoá`.
4. **ListView có checkbox** (bật/tắt mod ngay khi tick). Các cột: Tên mod, Nhóm/Nhân vật, Phím tắt, INI, Dung lượng, Trạng thái.
   - Double-click mở thư mục mod. Phím Delete để xoá (có xác nhận).
   - Kéo-thả file `.zip` hoặc thư mục vào trang để nhập mod (`DragAcceptFiles`).
5. **Khung preview** bên phải ListView (rộng khoảng 260 px): vẽ ảnh preview của mod đang chọn bằng **GDI+** (khởi tạo và giải phóng `GdiplusStartup` trong main, Claude lo), bên dưới là tên và các phím.
6. **Thanh trạng thái/tiến trình** ở đáy: dùng `PROGRESS_CLASS` cùng một dòng chữ.
   - Cài importer, quét mod và khởi chạy đều chạy trên luồng phụ, báo về bằng `WM_YOMI_PROGRESS`/`WM_YOMI_DONE`.
   - **Không bao giờ chặn luồng UI.**
- `GamePage_SetGame(page, idx)` nạp lại toàn bộ theo game đó, lưu `Cfg().lastGame`.

### 4.6 `src/ui_settings.cpp` — Cài đặt (kiểu Aniyomi/Mangayomi/Nekoyomi), class `YomiSettingsPage`
Dùng `VStack` cùng các `Row`:
- **Chung**:
  - Ngôn ngữ (Value: Tiếng Việt/English, click để đổi rồi `BroadcastTheme()`).
  - Giao diện (Value: Theo hệ thống/Sáng/Tối).
  - Xác nhận trước khi xoá mod (Toggle).
  - Thư mục dữ liệu (Action → mở). Chế độ (Value: Portable/Đã cài đặt).
- **Giới thiệu ứng dụng** (bắt buộc đủ 8 mục):
  1. Phiên bản ứng dụng (Value `0.0.1`, kèm kiến trúc x86/x64/ARM64 và hệ điều hành).
  2. Kiểm tra cập nhật ứng dụng khi khởi động (Toggle `Cfg().checkUpdateOnStart`).
  3. Kiểm tra cập nhật (Action → `CheckAppUpdateAsync(MainWindow(), false)`). Dòng phụ hiển thị repo `YomiHub-Project/Yomi-Game-Mode` và trang `/releases`.
  4. Dự án GitHub đã sử dụng (Action → `ShowProjectsDialog`). Danh sách lấy từ mục XXV của file Project GitHub, cộng thêm Aniyomi, Mangayomi, Nekoyomi và miniz.
  5. Báo cáo lỗi (Action → `OpenUrl(YOMI_ISSUES_URL + "?title=...&body=...")`). Body chỉ chứa phiên bản, OS và kiến trúc, không chứa dữ liệu cá nhân. Đồng thời gợi ý đính kèm nhật ký.
  6. Bật ghi nhật ký ứng dụng (Toggle `Cfg().loggingEnabled`).
  7. Nhật ký ứng dụng (Action → `ShowLogViewer`).
  8. Chia sẻ nhật ký ứng dụng (Action → menu: Sao chép vào clipboard / Lưu ra file (`ExportLogs`) / Mở thư mục Logs).
  - Thêm: Trang dự án GitHub (Action → `OpenUrl(YOMI_REPO_URL)`), Giấy phép GPL-3.0.
- `ShowLogViewer`: cửa sổ modeless, Edit multiline readonly (font Consolas), các nút Làm mới / Sao chép / Xoá nhật ký / Xuất file / Mở thư mục.
- `ShowProjectsDialog`: cửa sổ có ListView 3 cột (Nhóm, Dự án, Link). Double-click hoặc nút "Mở" sẽ `OpenUrl`.

## 5. Quy tắc chung cho Antigravity
- **Chỉ sửa các file được giao.** Cần đổi hợp đồng trong `core.h`/`ui.h` thì ghi đề xuất vào `docs/HANDOFF_ANTIGRAVITY.md`, không tự sửa.
- Không cần tự biên dịch. Claude biên dịch bằng mingw và báo lỗi lại qua `docs/HANDOFF_ANTIGRAVITY.md`. Nếu máy có MSVC thì có thể thử build.
- Sau mỗi module xong, ghi một dòng vào `PROGRESS_TIEN_DO.md` (giờ, module, trạng thái).
- Tính năng chưa làm kịp ghi vào `docs/ROADMAP.md` (để phát triển ở bản 0.0.2 trở lên).
- Không đưa vào các mod menu, cheat hoặc can thiệp gameplay. Chỉ làm mod hình ảnh/model theo kiểu 3Dmigoto.
