# Yomi-Game Mod Launcher 0.0.3 — Đặc tả & phân công (SPEC)

> Bắt buộc đọc trước: `A.I Brain - Second Brain/` (13 tệp), `TECHNICAL_UPDATE_NOTES.md`, `docs/SPEC_0.0.2.md`, `src/core.h`, `src/ui.h`.
> Ngày lập: 2026-11-28 12:20 (UTC+7). Điều phối, hợp đồng, kiểm thử UI, phát hành: **Claude**. Viết module + build MSVC + đóng gói: **Google Antigravity (`/swarm`)**.
> Ràng buộc giữ nguyên: C++17, Win32 thuần, không `<filesystem>`, không `#pragma comment(lib)`, Win7 SP1+ (x86/x64), Win10+ (ARM64),
> biên dịch được bằng MSVC v143 `/utf-8 /MT` (bắt buộc) + mingw-w64/llvm-mingw (nếu có), tệp UTF-8 không BOM, mọi chuỗi UI qua `T("key")`
> (Tiếng Việt có dấu + English), mọi lỗi ghi `LOGE`, việc nặng chạy luồng phụ, không chặn luồng UI.

## 0. Quyết định của chủ dự án (28/11/2026 12:09)
- **Mod menu: giữ lại nhưng CHỈ các cài đặt liên quan tới mod skin**, bỏ toàn bộ cài đặt gameplay. Repo `zenless-zone-zero-mod-menu`
  trong sheet đã bị xoá khỏi GitHub (404) nên "Mod Menu" của Yomi được làm theo mô hình 3Dmigoto/XXMI: phím đổi skin/biến thể trong INI mod.
  Không đọc/ghi bộ nhớ game, không speed/damage/teleport/ESP, không vượt anti-cheat.
- Giao toàn bộ phần code module + build cho Antigravity.
- Glacier: giữ quyết định 0.0.2 (SPEC_0.0.2 §8) — tệp nhị phân bị pack, đặc điểm "cheat giả"/mã độc, **không chạy, không tích hợp**.

## 1. Phạm vi 0.0.3
| # | Hạng mục | Nguồn / lý do | Người làm |
|---|---|---|---|
| A | **Bật/tắt từng nguồn mod** (GameBanana, Nexus, ModDB, CurseForge) trong Cài đặt → Extension | Sheet Update dòng 16 — 0.0.2 **chưa làm** | Claude (config, xong) + Antigravity (UI + search) |
| B | **Bật/tắt nội dung NSFW (18+)** — mặc định TẮT, bật phải qua hộp thoại xác nhận đủ 18 tuổi | Sheet Update dòng 16 — 0.0.2 **chưa làm** | Antigravity (`search.cpp`, `ui_search.cpp`, `ui_settings.cpp`) |
| C | **Mod Menu (skin)**: liệt kê phím đổi skin trong INI của từng mod, đổi phím, chọn biến thể mặc định, khôi phục bản gốc | Quyết định chủ dự án + IMM/XXMI | Antigravity (mới `modmenu.cpp` + dialog trong `ui_game.cpp`) |
| D | **Nạp lại mod (F10)** tự động khi bật/tắt mod hoặc đổi phím lúc game đang chạy + nút "Nạp lại mod" | ROADMAP #5 (Integrated Mod Manager) | Antigravity (`modmenu.cpp`, `ui_game.cpp`) |
| E | **Phím nóng đổi preset toàn cục** Ctrl+Alt+PageDown/PageUp (tuỳ chọn, mặc định tắt) | ROADMAP #5 | Antigravity (`modmenu.cpp` `CyclePreset`, đăng ký `RegisterHotKey` trong `main.cpp` khối `// 0.0.3 hotkeys` — được phép sửa đúng khối này) |
| F | **Phát hiện xung đột mod** (2 mod đang bật cùng ghi đè 1 hash) + cảnh báo ở trang game | ROADMAP #8 (HoyoModManagerGo) | Antigravity |
| G | **Kiểm tra toàn vẹn importer** + nút "Sửa (cài lại)" | ROADMAP #4 (XXMI Launcher) | Antigravity |
| H | **Sửa ảnh thu nhỏ Nexus trống** (lỗi tồn 0.0.2) | TECHNICAL_UPDATE_NOTES 0.0.2 | Antigravity (`search.cpp`, `ui_search.cpp`) |
| I | **Việt hoá thông báo lỗi giải nén** (lỗi tồn 0.0.2) | TECHNICAL_UPDATE_NOTES 0.0.2 | Claude (xong: `archive.cpp`, `util.cpp`) + Antigravity (thêm key i18n §5) |
| J | **Giảm dung lượng YomiLoader64** (313 KB → mục tiêu < 80 KB): bỏ `std::wstring`/iostream, chỉ Win32 + mảng `wchar_t` | A.I Brain 07 | Antigravity (`loader/yomiloader.cpp`) |
| K | Nâng phiên bản 0.0.3 (rc, manifest, NSIS, MSIX, script build) | — | Claude (xong) |
| L | Rà lại 23 hạng mục sheet Update, tối ưu tốc độ/dung lượng, selftest mở rộng | Sheet Update | cả hai |

## 2. Phân công tệp (FILE OWNERSHIP)
**Claude (đã sửa, KHÔNG ghi đè):** `src/core.h`, `src/config.cpp`, `src/archive.cpp`, `src/util.cpp`, `res/*`, `installer/*`, `appx/*`,
`build.sh`, `package.sh`, `tools_src/build_win_impl.ps1`, `tools_src/package_win.ps1`, `tools_src/BUILD_WIN_0.0.3.bat`, tài liệu.

**Antigravity:** `src/i18n.cpp`, `src/mods.cpp`, `src/packages.cpp`, `src/search.cpp`, `src/ui_search.cpp`, `src/ui_game.cpp`,
`src/ui_settings.cpp`, `loader/yomiloader.cpp`, **mới** `src/modmenu.cpp`, khối `// 0.0.3 hotkeys` trong `src/main.cpp`
(và phần selftest 0.0.3 trong `main.cpp` nếu selftest nằm ở đó). Cần đổi hợp đồng → ghi vào `docs/HANDOFF_ANTIGRAVITY.md`, báo Claude.

## 3. Chi tiết kỹ thuật
### A. Nguồn bật/tắt (hợp đồng đã có trong `core.h`)
- `IsSourceEnabled((int)ModSource::X)`, `SetSourceEnabled(int, bool)` + `SaveConfig()`.
- `ui_settings.cpp`, mục **Cài đặt Extension**: 4 công tắc "Nguồn GameBanana / Nexus Mods / ModDB / CurseForge".
- `ui_search.cpp`: combobox nguồn chỉ hiện nguồn đang bật; nếu tắt hết → hiện thông báo `search.all_sources_off` + nút mở Cài đặt.
- `search.cpp`: `SearchMods` với nguồn đã tắt → trả `false`, err = `T("search.source_disabled")`.

### B. NSFW 18+
- GameBanana apiv11: dùng `_aContentRatings` (object khác rỗng) hoặc `_sInitialVisibility == "hide"`/`"warn"` → `nsfw = true`.
  Nếu gọi `Subfeed`/`Mod/Index` thì thêm trường `_aContentRatings` vào `_csvProperties` khi cần.
- Nexus GraphQL v2: thêm `adultContent` vào `nodes { ... }`; khi `!Cfg().showNsfw` thêm filter `adultContent: [{ value: false, op: EQUALS }]`.
- CurseForge/ModDB: không có cờ → coi là không NSFW.
- Lọc ở `search.cpp` sau khi phân tích: `if (item.nsfw && !Cfg().showNsfw) continue;`. Khi bật: hiện nhãn **18+** màu đỏ trên dòng kết quả.
- Công tắc "Hiện nội dung NSFW (18+)" trong Cài đặt Extension. Bật → `MessageBox` xác nhận (`settings.nsfw_confirm`, Có/Không). Tắt → không hỏi.

### C. Mod Menu (skin) — `src/modmenu.cpp`
- `ReadModKeyBinds(m)`: duyệt mọi `*.ini` trong `m.path` (đệ quy, bỏ `DISABLED*.ini`, bỏ `desktop.ini`). Đọc bằng `ReadTextFile`.
  Section `[Key...]` (không phân biệt hoa thường) có dòng `key =` **và** ít nhất một dòng `$tên = a,b,c` hoặc `$tên = x` → 1 `ModKeyBind`.
  `type =` nếu có. Giá trị mặc định lấy từ `[Constants]`: `global persist $tên = v` / `global $tên = v`.
  Section `[Key*]` không ghi biến `$` (ví dụ chỉ `run = CommandList...`) → **bỏ qua** (không phải skin variant).
- `WriteModKeyBind`: chỉ thay giá trị sau `key =` trong đúng section và giá trị khởi tạo `$tên` trong `[Constants]`. Giữ nguyên BOM,
  CRLF/LF, chú thích, thứ tự dòng. Backup `<ini>.yomi.bak` lần đầu. Không ghi file nếu nội dung không đổi.
- Khi đã ghi và game đang chạy + `Cfg().modAutoReload` → `SendReloadKey(g)`.
- Kiểm tra phím hợp lệ: `VK_*`, chữ/số, `NO_MODIFIERS`, `ctrl`/`alt`/`shift` + phím. Không hợp lệ → err `modmenu.bad_key`.
- UI (`ui_game.cpp`): menu chuột phải / nút **"Mod Menu (skin)"** trên mod → dialog danh sách: Section | Phím | Kiểu | Biến thể (giá trị) | Mặc định.
  Nút: "Đổi phím…" (ô nhập + nút "Nhấn phím để gán" bắt `WM_KEYDOWN` → tên `VK_*`), "Đặt mặc định" (combobox các giá trị), "Khôi phục bản gốc", "Đóng".
  Tiêu đề dialog ghi rõ "Chỉ cài đặt skin — không can thiệp gameplay".

### D. F10 reload
- `IsGameRunning(g)`: Toolhelp32 so tên `g.processExe` (không phân biệt hoa thường).
- `SendReloadKey(g)`: tìm cửa sổ top-level hiển thị của PID đó (`EnumWindows`), `AllowSetForegroundWindow` + `SetForegroundWindow`
  (kèm thủ thuật `AttachThreadInput` nếu cần), chờ 150 ms, `SendInput` F10 down/up (scan code `MapVirtualKey`), ghi `LOGI`.
  Không có cửa sổ → `false`. Win7-safe.
- Nút **"Nạp lại mod (F10)"** trên thanh công cụ trang game; mờ khi game không chạy (kiểm 2 s/lần bằng `SetTimer`, chỉ khi trang hiển thị).
- `SetModEnabled`, `ApplyPreset`, `WriteModKeyBind` thành công + game chạy + `modAutoReload` → gọi `SendReloadKey`.
- Cài đặt ứng dụng → mục **Mod Menu**: công tắc "Tự nạp lại mod (F10) khi thay đổi" (`modAutoReload`) và "Phím nóng đổi preset" (`presetHotkeys`).

### E. Phím nóng preset
- `main.cpp` khối `// 0.0.3 hotkeys`: khi `Cfg().presetHotkeys` → `RegisterHotKey(main, 0x5901, MOD_CONTROL|MOD_ALT|MOD_NOREPEAT, VK_NEXT)` và
  `0x5902 … VK_PRIOR` (MOD_NOREPEAT có từ Win7). Đổi công tắc → đăng ký/huỷ lại. `WM_HOTKEY` → tìm game đang chạy trong `Games()` →
  `CyclePreset` trên **luồng phụ**; thông báo kết quả bằng balloon/tooltip hoặc `FlashWindow` + ghi log. Đăng ký thất bại (phím bị app khác giữ) → `LOGW` + thông báo trong Cài đặt.

### F. Xung đột mod
- `FindModConflicts(g)`: với mod **đang bật**, đọc ini, mỗi section `[TextureOverride*]`/`[ShaderOverride*]` lấy `hash = xxxxxxxx` (chuẩn hoá chữ thường).
  Hash xuất hiện ở ≥ 2 mod khác nhau → 1 `ModConflict`. Chạy trên luồng phụ khi trang game quét mod xong.
- UI: dải cảnh báo vàng "⚠ N xung đột" trên danh sách mod; bấm → dialog liệt kê hash + tên mod, gợi ý tắt bớt.

### G. Toàn vẹn importer
- `CheckImporterIntegrity(g)`: kiểm tra trong `ImporterDir(g)`: `d3dx.ini`, `Core\<importer>\main.ini` (nếu package có thư mục Core),
  `ShaderFixes\`, `Mods\`; với `usesXxmiLibs`: `d3d11.dll`, `d3dcompiler_47.dll` (trong importer hoặc `PackagesDir()\XXMI`); không XXMI: `d3d11.dll`, `nvapi64.dll` nếu package có.
  Thiếu → `missing`. Nút **"Kiểm tra toàn vẹn"** ở trang game → kết quả; thiếu → nút "Sửa (cài lại)" gọi `InstallOrUpdateImporter`.
  `LaunchGame(withMods)` gọi kiểm tra trước; thiếu → hỏi cài lại thay vì báo lỗi khó hiểu.

### H. Ảnh Nexus trống
- Nguyên nhân khả dĩ: (1) `pictureUrl` rỗng hoặc ảnh **WebP** (GDI+ không giải mã WebP); (2) CDN trả 403 khi thiếu `User-Agent`/`Referer`.
- Sửa: lấy thêm `thumbnailUrl` trong GraphQL (ưu tiên `thumbnailUrl`, fallback `pictureUrl`); khi GDI+ thất bại → thử **WIC**
  (`CoCreateInstance(CLSID_WICImagingFactory)` — có WebP trên Win10 1809+), vẫn thất bại → thử URL còn lại → cuối cùng hiện ô "Không có ảnh"
  + `LOGW` kèm URL + HTTP status. Thêm `Referer: https://www.nexusmods.com/` khi tải ảnh Nexus. Không tải lại ảnh lỗi trong cùng phiên.

### I. i18n
Thêm toàn bộ key ở §5 (vi + en). Key `archive.*` / `shortcut.*` dùng ở `archive.cpp`/`util.cpp` qua `TT()` (đã có fallback) — vẫn thêm vào bảng để đồng nhất.

### J. YomiLoader64
- Bỏ `std::wstring`, `std::vector`, mọi header STL; dùng `wchar_t buf[MAX_PATH*2]`, `lstrcpynW`, `wnsprintfW`/`StringCchPrintfW`.
- MSVC: `/O1 /Os /GS- /Gy /GL` + link `/OPT:REF /OPT:ICF`. Giữ nguyên hành vi & tham số dòng lệnh (`--exe`, `--target`, `--dll`, …). Mục tiêu < 80 KB.

## 4. Build & đóng gói (Antigravity, trên máy chủ dự án)
1. `tools_src\BUILD_WIN_0.0.3.bat all` (đã thêm `modmenu` vào `build_win_impl.ps1`). Build x86, x64, ARM64 + `YomiLoader64.exe`.
2. Quét import: không `api-ms-win-*`/`ucrtbase` trong x86/x64, subsystem 6.01, không API sau Win7.
3. `--selftest --exit` x86 + x64 phải **ALL PASSED**. Thêm selftest 0.0.3:
   `ReadModKeyBinds`/`WriteModKeyBind` trên ini mẫu tạo trong Temp (2 section Key, 1 Constants, 1 section Key không có `$` → phải bị bỏ),
   `FindModConflicts` (2 mod giả trùng hash), `CheckImporterIntegrity` trên thư mục giả, `IsSourceEnabled` bật/tắt, lọc NSFW trên item giả,
   `ExtractArchive` tệp hỏng → err tiếng Việt.
4. Đóng gói: `Output\YomiGameModLauncher-0.0.3-Setup.exe`, `-0.0.3.appxbundle` (ký bằng `appx\BUILD_APPXBUNDLE.bat`), `YomiHub-Project-Test.cer`,
   `-0.0.3-Portable-x86.zip`, `-x64.zip`, `-arm64.zip`. Tệp 0.0.2 chuyển vào `Output\old_0.0.2\` (script tự làm).
5. Ghi SHA-256 + dung lượng byte vào `docs/HANDOFF_ANTIGRAVITY.md`.

## 5. Key i18n mới (vi | en)
| key | vi | en |
|---|---|---|
| settings.sources | Nguồn mod | Mod sources |
| settings.src_gamebanana / _nexus / _moddb / _curseforge | Nguồn GameBanana / Nexus Mods / ModDB / CurseForge | GameBanana / Nexus Mods / ModDB / CurseForge source |
| settings.show_nsfw | Hiện nội dung NSFW (18+) | Show NSFW (18+) content |
| settings.show_nsfw_sub | Mặc định tắt. Chỉ dành cho người đủ 18 tuổi. | Off by default. Adults (18+) only. |
| settings.nsfw_confirm | Nội dung NSFW chỉ dành cho người từ 18 tuổi trở lên. Bạn xác nhận mình đủ 18 tuổi và muốn hiện nội dung này? | NSFW content is for adults (18+) only. Confirm you are 18 or older and want to show it? |
| settings.modmenu | Mod Menu (skin) | Mod Menu (skin) |
| settings.mod_autoreload | Tự nạp lại mod (F10) khi thay đổi | Auto reload mods (F10) on change |
| settings.preset_hotkeys | Phím nóng đổi preset (Ctrl+Alt+PageDown / PageUp) | Preset hotkeys (Ctrl+Alt+PageDown / PageUp) |
| settings.hotkey_failed | Không đăng ký được phím nóng (ứng dụng khác đang dùng). | Cannot register the hotkey (used by another app). |
| search.source_disabled | Nguồn này đang tắt trong Cài đặt Extension. | This source is disabled in Extension settings. |
| search.all_sources_off | Tất cả nguồn mod đang tắt. Hãy bật ít nhất 1 nguồn trong Cài đặt. | All mod sources are off. Enable at least one in Settings. |
| search.nsfw_badge | 18+ | 18+ |
| search.no_image | Không có ảnh | No image |
| modmenu.title | Mod Menu (skin) — chỉ cài đặt skin, không can thiệp gameplay | Mod Menu (skin) — skin settings only, no gameplay changes |
| modmenu.col_section / col_key / col_type / col_values / col_default | Mục / Phím / Kiểu / Biến thể / Mặc định | Section / Key / Type / Variants / Default |
| modmenu.change_key | Đổi phím… | Change key… |
| modmenu.press_key | Nhấn phím muốn gán… | Press the key to assign… |
| modmenu.set_default | Đặt mặc định | Set default |
| modmenu.restore | Khôi phục bản gốc | Restore original |
| modmenu.none | Mod này không có phím đổi skin. | This mod has no skin keys. |
| modmenu.bad_key | Phím không hợp lệ. | Invalid key. |
| modmenu.saved | Đã lưu. Nhấn F10 trong game để nạp lại (hoặc bật tự nạp lại). | Saved. Press F10 in game to reload (or enable auto reload). |
| game.reload_mods | Nạp lại mod (F10) | Reload mods (F10) |
| game.reload_not_running | Game chưa chạy. | The game is not running. |
| game.conflicts | ⚠ %d xung đột giữa các mod đang bật | ⚠ %d conflicts between enabled mods |
| game.conflict_detail | Các mod sau cùng ghi đè hash %s: | These mods override the same hash %s: |
| game.integrity | Kiểm tra toàn vẹn | Check integrity |
| game.integrity_ok | Importer đầy đủ, không thiếu tệp. | Importer is complete. |
| game.integrity_missing | Thiếu tệp: | Missing files: |
| game.integrity_fix | Sửa (cài lại) | Repair (reinstall) |
| preset.applied_hotkey | Đã áp dụng preset: %s | Preset applied: %s |
| archive.7z_unsupported, archive.7z_mem, archive.damaged, archive.not_archive, archive.read_error, archive.unknown, archive.cannot_open, archive.cannot_create, archive.cannot_create_dir, archive.write_failed, archive.cannot_start, archive.timeout, shortcut.no_desktop, shortcut.failed, shortcut.cannot_save | (lấy đúng chuỗi vi trong `TT()` ở `archive.cpp`/`util.cpp`) | (chuỗi en tương ứng) |

## 6. Quy trình phối hợp
1. Antigravity append 1 dòng `PROGRESS_TIEN_DO.md` mỗi ≤ 5 phút (chỉ append).
2. Xong code + build + đóng gói: ghi `ANTIGRAVITY 0.0.3 DONE` cuối `docs/HANDOFF_ANTIGRAVITY.md` kèm: danh sách tệp, key i18n mới, kết quả selftest,
   dung lượng exe, SHA-256 6 tệp Output.
3. Không commit/push git (Claude đồng bộ GitHub). Không chạm tệp của Claude.
4. Claude kiểm thử UI bằng computer use (có quay video), báo lỗi → Antigravity sửa + build lại.

## 7. Tiêu chí hoàn thành
- Build sạch 0 lỗi MSVC x86/x64/ARM64. Import x86/x64 sạch Win7.
- exe < 1,2 MB mỗi kiến trúc; YomiLoader64 < 80 KB; Setup < 2 MB.
- selftest ALL PASSED (cũ + mới).
- Kiểm thử tay mọi tính năng (A.I Brain 05 + mục A–L).
