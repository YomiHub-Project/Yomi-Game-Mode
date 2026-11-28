// Yomi-Game Mod Launcher - internationalization table (owner: Antigravity).
#include "core.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace yomi {
namespace {

struct I18nEntry {
    const char* key;
    const wchar_t* vi;
    const wchar_t* en;
};

constexpr I18nEntry kEntries[] = {
    // app.*
    {"app.title",     L"Yomi-Game Mod Launcher",                  L"Yomi-Game Mod Launcher"},
    {"app.subtitle",  L"Trình khởi chạy & quản lý mod đa game",   L"Multi-game Mod Launcher & Manager"},
    {"app.version",   L"Phiên bản",                               L"Version"},
    {"app.ready",     L"Sẵn sàng",                                L"Ready"},
    {"app.portable",  L"Di động (Portable)",                      L"Portable"},
    {"app.installed", L"Đã cài đặt",                              L"Installed"},
    {"app.ok",        L"OK",                                      L"OK"},
    {"app.cancel",    L"Huỷ",                                     L"Cancel"},
    {"app.close",     L"Đóng",                                    L"Close"},
    {"app.yes",       L"Có",                                      L"Yes"},
    {"app.no",        L"Không",                                   L"No"},
    {"app.open",      L"Mở",                                      L"Open"},
    {"app.refresh",   L"Làm mới",                                 L"Refresh"},
    {"app.copy",      L"Sao chép",                                L"Copy"},
    {"app.copied",    L"Đã sao chép",                             L"Copied"},
    {"app.delete",    L"Xoá",                                     L"Delete"},
    {"app.save",      L"Lưu",                                     L"Save"},
    {"app.apply",     L"Áp dụng",                                 L"Apply"},
    {"app.browse",    L"Chọn…",                                   L"Browse…"},
    {"app.working",   L"Đang xử lý…",                             L"Working…"},

    // nav.*
    {"nav.games",        L"Trò chơi",          L"Games"},
    {"nav.search",       L"Tìm mod",           L"Find Mods"},
    {"nav.settings",     L"Cài đặt",           L"Settings"},
    {"nav.about",        L"Giới thiệu",        L"About"},
    {"nav.logs",         L"Nhật ký",           L"Logs"},
    {"nav.check_update", L"Kiểm tra cập nhật", L"Check for updates"},

    // update.*
    {"update.checking",      L"Đang kiểm tra cập nhật…",            L"Checking for updates…"},
    {"update.available",     L"Đã có bản cập nhật mới",             L"Update available"},
    {"update.latest",        L"Bạn đang dùng phiên bản mới nhất",   L"You are using the latest version"},
    {"update.failed",        L"Kiểm tra cập nhật thất bại",         L"Update check failed"},
    {"update.open_releases", L"Mở trang Releases",                  L"Open Releases page"},
    {"update.current",       L"Phiên bản hiện tại",                 L"Current version"},
    {"update.new_version",   L"Phiên bản mới",                      L"New version"},
    {"update.download",      L"Tải xuống",                          L"Download"},
    {"update.up_to_date",    L"Đã cập nhật mới nhất",               L"Up to date"},

    // log.*
    {"log.title",         L"Nhật ký ứng dụng",                                  L"Application Logs"},
    {"log.empty",         L"Chưa có nhật ký nào.",                              L"No logs yet."},
    {"log.refresh",       L"Làm mới",                                           L"Refresh"},
    {"log.copy",          L"Sao chép",                                          L"Copy"},
    {"log.clear",         L"Xoá nhật ký",                                       L"Clear logs"},
    {"log.clear_confirm", L"Bạn có chắc muốn xoá toàn bộ nhật ký ứng dụng?",    L"Are you sure you want to clear all application logs?"},
    {"log.cleared",       L"Đã xoá nhật ký.",                                   L"Logs cleared."},
    {"log.export",        L"Xuất file…",                                        L"Export…"},
    {"log.exported",      L"Đã xuất nhật ký.",                                  L"Logs exported."},
    {"log.open_folder",   L"Mở thư mục",                                        L"Open folder"},
    {"log.share_copy",    L"Sao chép vào bảng tạm",                             L"Copy to clipboard"},
    {"log.share_export",  L"Lưu ra file…",                                      L"Save to file…"},
    {"log.share_folder",  L"Mở thư mục Logs",                                   L"Open Logs folder"},

    // err.*
    {"err.title",               L"Lỗi",                                                              L"Error"},
    {"err.unknown",             L"Đã xảy ra lỗi không xác định.",                                    L"An unknown error occurred."},
    {"err.network",             L"Lỗi kết nối mạng.",                                                L"Network connection error."},
    {"err.not_found",           L"Không tìm thấy tệp hoặc thư mục.",                                 L"File or folder not found."},
    {"err.access_denied",       L"Không có quyền truy cập.",                                         L"Access denied."},
    {"err.invalid_name",        L"Tên không hợp lệ.",                                                L"Invalid name."},
    {"err.already_exists",      L"Tệp hoặc thư mục đã tồn tại.",                                     L"File or folder already exists."},
    {"err.archive_unsupported", L"Định dạng lưu trữ không được hỗ trợ (hỗ trợ .zip, .7z, .rar).", L"Unsupported archive format (supported: .zip, .7z, .rar)."},
    {"archive.no_rar_tool",     L"Cần 7-Zip, WinRAR hoặc Windows 10 (tar.exe) để giải nén tệp .rar.", L"7-Zip, WinRAR, or Windows 10 (tar.exe) is required to extract .rar archives."},
    {"err.extract_failed",      L"Giải nén thất bại.",                                               L"Failed to extract archive."},
    {"err.mod_load",            L"Không tìm thấy file .ini hoặc không đọc được cấu hình mod.",       L"No .ini file found or failed to read mod configuration."},
    {"err.mod_toggle",          L"Không thể bật/tắt mod.",                                           L"Failed to toggle mod."},
    {"err.mod_delete",          L"Không thể xoá mod.",                                               L"Failed to delete mod."},
    {"err.importer_missing",    L"Chưa cài đặt Model Importer cho game này.",                        L"Model Importer is not installed for this game."},
    {"err.game_exe_missing",    L"Chưa chọn hoặc không tìm thấy file thực thi của game.",            L"Game executable is not set or could not be found."},
    {"err.loader_missing",      L"Không tìm thấy YomiLoader64.exe trong thư mục ứng dụng.",          L"YomiLoader64.exe was not found in the application directory."},
    {"err.launch_failed",       L"Khởi chạy game thất bại.",                                         L"Failed to launch game."},
    {"err.busy",                L"Đang có tác vụ khác đang chạy, vui lòng chờ.",                     L"Another operation is in progress, please wait."},

    // game.*
    {"game.importer_installed",  L"Đã cài",                                                 L"Installed"},
    {"game.importer_missing",    L"Chưa cài",                                               L"Not installed"},
    {"game.xxmi_libs",           L"Thư viện XXMI",                                          L"XXMI Libs"},
    {"game.exe_not_set",         L"Chưa chọn file game (.exe)",                             L"Game executable not set"},
    {"game.btn_launch_mods",     L"Khởi chạy + Mod",                                        L"Launch + Mods"},
    {"game.btn_launch_vanilla",  L"Chạy không mod",                                         L"Launch Vanilla"},
    {"game.btn_install_importer",L"Cài/Cập nhật Model Importer",                            L"Install/Update Importer"},
    {"game.btn_pick_exe",        L"Chọn file game…",                                        L"Select Game Exe…"},
    {"game.btn_autodetect",      L"Tự dò game",                                             L"Auto-detect"},
    {"game.btn_open_mods",       L"Mở thư mục Mods",                                        L"Open Mods Folder"},
    {"game.btn_open_importer",   L"Mở thư mục Importer",                                    L"Open Importer Folder"},
    {"game.search_placeholder",  L"Tìm mod theo tên, nhóm, phím…",                          L"Filter mods by name, group, key…"},
    {"game.btn_import_zip",      L"Nhập mod (.zip)",                                        L"Import Mod (.zip)"},
    {"game.btn_import_folder",   L"Nhập thư mục",                                           L"Import Folder"},
    {"game.btn_refresh",         L"Làm mới",                                                L"Refresh"},
    {"game.btn_enable_all",      L"Bật tất cả",                                             L"Enable All"},
    {"game.btn_disable_all",     L"Tắt tất cả",                                             L"Disable All"},
    {"game.preset_label",        L"Preset:",                                                L"Preset:"},
    {"game.preset_none",         L"(Chưa chọn preset)",                                     L"(No preset)"},
    {"game.preset_save",         L"Lưu preset",                                             L"Save Preset"},
    {"game.preset_apply",        L"Áp dụng",                                                L"Apply"},
    {"game.preset_delete",       L"Xoá",                                                    L"Delete"},
    {"game.preset_prompt_title", L"Lưu preset mod",                                         L"Save Mod Preset"},
    {"game.preset_prompt_msg",   L"Nhập tên preset mới:",                                   L"Enter preset name:"},
    {"game.preset_saved",        L"Đã lưu preset.",                                         L"Preset saved."},
    {"game.preset_applied",      L"Đã áp dụng preset.",                                     L"Preset applied."},
    {"game.preset_deleted",      L"Đã xoá preset.",                                         L"Preset deleted."},
    {"game.preset_delete_confirm",L"Bạn có chắc muốn xoá preset đã chọn?",                  L"Are you sure you want to delete the selected preset?"},
    {"game.col_name",            L"Tên mod",                                                L"Mod Name"},
    {"game.col_category",        L"Nhóm/Nhân vật",                                          L"Group/Character"},
    {"game.col_keys",            L"Phím tắt",                                               L"Hotkeys"},
    {"game.col_ini",             L"INI",                                                    L"INI"},
    {"game.col_size",            L"Dung lượng",                                             L"Size"},
    {"game.col_status",          L"Trạng thái",                                             L"Status"},
    {"game.status_on",           L"Đang bật",                                               L"Enabled"},
    {"game.status_off",          L"Đã tắt",                                                 L"Disabled"},
    {"game.status_ini_err",      L"Lỗi INI",                                                L"INI Error"},
    {"game.preview_none",        L"Không có ảnh xem trước",                                 L"No preview image"},
    {"game.preview_select",      L"Chọn một mod để xem trước",                              L"Select a mod to preview"},
    {"game.preview_keys",        L"Phím tắt:",                                              L"Hotkeys:"},
    {"game.preview_no_keys",     L"Không có phím tắt",                                      L"No hotkeys"},
    {"game.delete_confirm",      L"Chuyển mod đã chọn vào Thùng rác?",                      L"Move selected mod to Recycle Bin?"},
    {"game.scanning",            L"Đang quét danh sách mod…",                               L"Scanning mods…"},
    {"game.scan_done",           L"Đã quét xong danh sách mod.",                            L"Mod scan complete."},
    {"game.importing",           L"Đang nhập mod…",                                         L"Importing mod…"},
    {"game.import_done",         L"Nhập mod hoàn tất.",                                     L"Mod import complete."},
    {"game.detecting",           L"Đang tự dò thư mục game…",                               L"Auto-detecting game executable…"},
    {"game.detect_found",        L"Đã tìm thấy file thực thi của game.",                    L"Game executable detected."},
    {"game.detect_none",         L"Không tìm thấy game tự động. Hãy chọn file game thủ công.", L"Could not auto-detect game. Please select the executable manually."},
    {"game.launching",           L"Đang khởi chạy game…",                                   L"Launching game…"},
    {"game.launch_ok",           L"Đã khởi chạy game.",                                     L"Game launched."},
    {"game.installing_importer", L"Đang cài đặt / cập nhật Model Importer…",                L"Installing / updating Model Importer…"},
    {"game.install_ok",          L"Cài đặt Model Importer thành công.",                     L"Model Importer installed successfully."},
    {"game.mods_summary",        L"Tổng quan mod",                                          L"Mods summary"},
    {"game.pick_folder_title",   L"Chọn thư mục mod để nhập",                               L"Select mod folder to import"},
    {"game.drop_hint",           L"Kéo-thả file .zip hoặc thư mục mod vào đây để nhập",     L"Drag & drop .zip files or mod folders here to import"},
    {"game.launch_args",         L"Tham số khởi chạy",                                      L"Launch Arguments"},
    {"game.launch_args_prompt",  L"Nhập tham số dòng lệnh bổ sung cho game:",               L"Enter extra command-line arguments for the game:"},

    // pkg.*
    {"pkg.fetch_xxmi",        L"Đang kiểm tra phiên bản XXMI Libs…",              L"Fetching latest XXMI Libs release…"},
    {"pkg.download_xxmi",     L"Đang tải xuống XXMI Libs…",                       L"Downloading XXMI Libs…"},
    {"pkg.extract_xxmi",      L"Đang giải nén XXMI Libs…",                        L"Extracting XXMI Libs…"},
    {"pkg.fetch_importer",    L"Đang kiểm tra phiên bản Model Importer…",         L"Fetching latest Model Importer release…"},
    {"pkg.download_importer", L"Đang tải xuống Model Importer…",                  L"Downloading Model Importer…"},
    {"pkg.extract_importer",  L"Đang giải nén Model Importer…",                   L"Extracting Model Importer…"},
    {"pkg.deploy_files",      L"Đang triển khai tệp và cấu hình d3dx.ini…",       L"Deploying files and configuring d3dx.ini…"},
    {"pkg.done",              L"Hoàn tất cài đặt Model Importer.",                L"Model Importer setup complete."},

    // settings.*
    {"settings.general",            L"Chung",                                                  L"General"},
    {"settings.language",           L"Ngôn ngữ",                                               L"Language"},
    {"settings.language_sub",       L"Chọn ngôn ngữ hiển thị cho giao diện",                   L"Choose display language for the interface"},
    {"settings.lang_vi",            L"Tiếng Việt",                                             L"Tiếng Việt"},
    {"settings.lang_en",            L"English",                                                L"English"},
    {"settings.theme",              L"Giao diện",                                              L"Theme"},
    {"settings.theme_sub",          L"Theo hệ thống, Sáng hoặc Tối",                           L"Follow system, Light, or Dark"},
    {"settings.theme_system",       L"Theo hệ thống",                                          L"System"},
    {"settings.theme_light",        L"Sáng",                                                   L"Light"},
    {"settings.theme_dark",         L"Tối",                                                    L"Dark"},
    {"settings.confirm_delete",     L"Xác nhận trước khi xoá mod",                             L"Confirm before deleting mods"},
    {"settings.confirm_delete_sub", L"Hỏi xác nhận trước khi chuyển mod vào Thùng rác",        L"Ask for confirmation before moving a mod to Recycle Bin"},
    {"settings.data_dir",           L"Thư mục dữ liệu",                                        L"Data directory"},
    {"settings.mode",               L"Chế độ",                                                 L"Mode"},
    {"settings.mode_sub",           L"Đặt portable.txt cạnh file chạy để dùng chế độ Portable", L"Place portable.txt next to the executable to use Portable mode"},

    // about.*
    {"about.header",         L"Giới thiệu ứng dụng",                                       L"About"},
    {"about.version",        L"Phiên bản ứng dụng",                                        L"App version"},
    {"about.check_start",    L"Kiểm tra cập nhật ứng dụng khi khởi động",                  L"Check for app updates on startup"},
    {"about.check_start_sub",L"Tự động kiểm tra bản phát hành mới từ GitHub khi mở launcher", L"Automatically check GitHub releases when starting the launcher"},
    {"about.check_now",      L"Kiểm tra cập nhật",                                         L"Check for updates"},
    {"about.check_now_sub",  L"YomiHub-Project/Yomi-Game-Mode (/releases)",                L"YomiHub-Project/Yomi-Game-Mode (/releases)"},
    {"about.projects",       L"Dự án GitHub đã sử dụng",                                   L"Open-source GitHub projects"},
    {"about.projects_sub",   L"Danh sách các dự án nguồn mở và thư viện đã sử dụng",       L"List of open-source projects and libraries used"},
    {"about.report_bug",     L"Báo cáo lỗi",                                               L"Report an issue"},
    {"about.report_bug_sub", L"Mở GitHub Issues (chỉ kèm phiên bản, OS; vui lòng đính kèm log)", L"Open GitHub Issues (includes version & OS only; please attach logs)"},
    {"about.enable_log",     L"Bật ghi nhật ký ứng dụng",                                  L"Enable application logging"},
    {"about.enable_log_sub", L"Ghi lại thao tác, cảnh báo và lỗi để hỗ trợ chẩn đoán",     L"Record actions, warnings, and errors for troubleshooting"},
    {"about.view_log",       L"Nhật ký ứng dụng",                                          L"Application logs"},
    {"about.view_log_sub",   L"Xem, sao chép, xoá hoặc xuất nhật ký hoạt động",            L"View, copy, clear, or export activity logs"},
    {"about.share_log",      L"Chia sẻ nhật ký ứng dụng",                                  L"Share application logs"},
    {"about.share_log_sub",  L"Sao chép vào bảng tạm, lưu ra file hoặc mở thư mục Logs",   L"Copy to clipboard, export to file, or open Logs folder"},
    {"about.repo",           L"Trang dự án GitHub",                                        L"GitHub repository"},
    {"about.license",        L"Giấy phép",                                                 L"License"},
    {"about.license_val",    L"GPL-3.0",                                                   L"GPL-3.0"},

    // projects.*
    {"projects.title",     L"Dự án GitHub đã sử dụng", L"Open-Source GitHub Projects"},
    {"projects.col_group", L"Nhóm",                    L"Group"},
    {"projects.col_name",  L"Dự án",                   L"Project"},
    {"projects.col_url",   L"Liên kết",                L"URL"},
    {"projects.open_btn",  L"Mở liên kết",             L"Open URL"},

    // selfupdate.* & shortcut.*
    {"selfupdate.title",       L"Cập nhật ứng dụng",                                              L"Application Update"},
    {"selfupdate.now",         L"Cập nhật ngay",                                                  L"Update now"},
    {"selfupdate.downloading", L"Đang tải bản cập nhật…",                                         L"Downloading update…"},
    {"selfupdate.restart",     L"Đang cài đặt bản cập nhật và khởi động lại…",                    L"Installing update and restarting…"},
    {"selfupdate.msix",        L"Phiên bản MSIX được cập nhật qua Microsoft Store hoặc trang Releases.", L"MSIX builds are updated via Microsoft Store or the Releases page."},
    {"shortcut.done",          L"Đã tạo shortcut trên Desktop.",                                  L"Desktop shortcut created."},

    // game.* additions (0.0.2)
    {"game.btn_search_mods",    L"Tìm mod",                                                              L"Find Mods"},
    {"game.btn_shortcut",       L"Tạo shortcut",                                                         L"Create Shortcut"},
    {"game.btn_open_pak",       L"Mở thư mục ~mods",                                                     L"Open ~mods Folder"},
    {"game.tab_3dmigoto",       L"3Dmigoto Mods",                                                        L"3Dmigoto Mods"},
    {"game.tab_pak",            L".pak Mods",                                                            L".pak Mods"},
    {"game.btn_import_archive", L"Nhập mod (.zip/.7z/.rar)",                                             L"Import Mod (.zip/.7z/.rar)"},
    {"game.drop_hint_002",      L"Kéo-thả tệp .zip, .7z, .rar, .pak hoặc thư mục mod vào đây để nhập",   L"Drag & drop .zip, .7z, .rar, .pak files or mod folders here to import"},

    // settings.* additions (0.0.2)
    {"settings.auto_update",     L"Tự động cài bản cập nhật",                                     L"Automatically install updates"},
    {"settings.auto_update_sub", L"Tự tải và cài bản cập nhật mới khi phát hiện lúc khởi động",   L"Automatically download and install new updates when found at startup"},

    // search.* (0.0.2)
    {"search.title",                L"Tìm kiếm mod trực tuyến",                                              L"Online Mod Search"},
    {"search.source",               L"Nguồn:",                                                               L"Source:"},
    {"search.src_gamebanana",       L"GameBanana",                                                           L"GameBanana"},
    {"search.src_nexus",            L"Nexus Mods",                                                           L"Nexus Mods"},
    {"search.src_moddb",            L"ModDB",                                                                L"ModDB"},
    {"search.src_curseforge",       L"CurseForge",                                                           L"CurseForge"},
    {"search.query_placeholder",    L"Nhập tên mod cần tìm… (để trống để xem mới nhất)",                     L"Search mods… (leave empty for newest)"},
    {"search.btn_search",           L"Tìm",                                                                  L"Search"},
    {"search.btn_open_web",         L"Mở trên web",                                                          L"Open on Web"},
    {"search.btn_back",             L"Quay lại",                                                             L"Back"},
    {"search.btn_install",          L"Tải & cài",                                                            L"Download & Install"},
    {"search.btn_open_page",        L"Mở trang mod",                                                         L"Open Mod Page"},
    {"search.col_name",             L"Tên mod",                                                              L"Mod Name"},
    {"search.col_author",           L"Tác giả",                                                              L"Author"},
    {"search.col_likes",            L"Lượt thích",                                                           L"Likes"},
    {"search.col_downloads",        L"Lượt tải/xem",                                                         L"Downloads/views"},
    {"search.col_category",         L"Danh mục",                                                             L"Category"},
    {"search.prev",                 L"Trang trước",                                                          L"Previous"},
    {"search.next",                 L"Trang sau",                                                            L"Next"},
    {"search.page",                 L"Trang",                                                                L"Page"},
    {"search.searching",            L"Đang tìm kiếm mod…",                                                   L"Searching mods…"},
    {"search.results_count",        L"Kết quả",                                                              L"Results"},
    {"search.no_results",           L"Không tìm thấy mod phù hợp.",                                          L"No matching mods found."},
    {"search.select_prompt",        L"Chọn một mod để xem chi tiết.",                                        L"Select a mod to view details."},
    {"search.loading_files",        L"Đang lấy danh sách tệp tải về…",                                       L"Fetching download files…"},
    {"search.downloading",          L"Đang tải xuống mod…",                                                  L"Downloading mod…"},
    {"search.installing",           L"Đang cài đặt mod…",                                                    L"Installing mod…"},
    {"search.install_ok",           L"Đã tải và cài đặt mod thành công.",                                    L"Mod downloaded and installed successfully."},
    {"search.install_fail",         L"Tải hoặc cài đặt mod thất bại.",                                       L"Failed to download or install mod."},
    {"search.choose_file",          L"Chọn tệp để tải xuống:",                                               L"Choose a file to download:"},
    {"search.nexus_key_needed",     L"Cần nhập Nexus Mods API key trong Cài đặt để tải tệp từ Nexus.",       L"A Nexus Mods API key is required in Settings to download files from Nexus."},
    {"search.nexus_premium_needed", L"Tài khoản Nexus miễn phí không hỗ trợ tải trực tiếp qua API. Vui lòng mở trang web mod để tải.", L"Free Nexus accounts do not support direct API downloads. Please open the mod page in your browser."},
    {"search.cf_key_needed",        L"Cần nhập CurseForge API key trong Cài đặt để dùng CurseForge API.",    L"A CurseForge API key is required in Settings to use the CurseForge API."},
    {"search.moddb_web_only",       L"ModDB không hỗ trợ API công khai; hãy mở trang ModDB trên trình duyệt.", L"ModDB does not provide a public API; please open ModDB in your browser."},
    {"search.open_web_confirm",     L"Không thể thực hiện qua API. Bạn có muốn mở trang web trên trình duyệt không?", L"Cannot complete via API. Would you like to open the web page in your browser?"},
    {"search.no_thumb",             L"Không có ảnh thu nhỏ",                                                 L"No thumbnail"},
    {"search.settings_header",      L"Tìm kiếm mod",                                                         L"Mod Search"},
    {"search.nexus_key",            L"Nexus Mods API Key",                                                   L"Nexus Mods API Key"},
    {"search.nexus_key_sub",        L"Dùng để tải mod trực tiếp từ Nexus Mods (tài khoản Premium)",          L"Used to download mods directly from Nexus Mods (Premium account)"},
    {"search.cf_key",               L"CurseForge API Key",                                                   L"CurseForge API Key"},
    {"search.cf_key_sub",           L"Dùng để tìm kiếm và tải mod qua CurseForge API",                       L"Used to search and download mods via CurseForge API"},
    {"search.key_unset",            L"Chưa đặt",                                                             L"Not set"},
    {"search.key_prompt",           L"Nhập API key cá nhân (để trống để xoá):",                              L"Enter your personal API key (leave empty to clear):"},
    {"search.key_guide",            L"Hướng dẫn lấy API key",                                                L"How to get an API key"},
    {"search.key_guide_sub",        L"Mở trang tạo API key của Nexus Mods hoặc CurseForge",                  L"Open the API key page for Nexus Mods or CurseForge"},

    // pak.* (0.0.2)
    {"pak.warning",          L"Game có thể kiểm tra chữ ký .pak; mod .pak có thể không được nạp hoặc gây rủi ro khoá tài khoản.", L"The game may verify .pak signatures; .pak mods may fail to load or carry account ban risks."},
    {"pak.col_name",         L"Tên mod (.pak)",                                                              L"Mod Name (.pak)"},
    {"pak.col_size",         L"Dung lượng",                                                                  L"Size"},
    {"pak.col_status",       L"Trạng thái",                                                                  L"Status"},
    {"pak.dir_unknown",      L"Chưa xác định được thư mục ~mods (hãy chọn file game trước).",                L"Cannot determine the ~mods folder (please select the game executable first)."},
    {"pak.scanning",         L"Đang quét danh sách mod .pak…",                                               L"Scanning .pak mods…"},
    {"pak.summary",          L"Tổng quan mod .pak",                                                          L".pak mods summary"},
    {"pak.importing",        L"Đang nhập mod .pak…",                                                         L"Importing .pak mod…"},
    {"pak.import_ok",        L"Nhập mod .pak hoàn tất.",                                                     L".pak mod import complete."},
    {"pak.delete_confirm",   L"Chuyển mod .pak đã chọn vào Thùng rác?",                                      L"Move selected .pak mod to Recycle Bin?"},
    {"pak.btn_import",       L"Nhập .pak / Lưu trữ",                                                         L"Import .pak / Archive"},
    {"pak.btn_delete",       L"Xoá .pak",                                                                    L"Delete .pak"},
    {"pak.btn_open_dir",     L"Mở thư mục ~mods",                                                            L"Open ~mods Folder"},
    {"pak.pick_file_filter", L"Mod .pak / Lưu trữ (*.pak;*.zip;*.7z;*.rar)\0*.pak;*.zip;*.7z;*.rar\0Tất cả tệp (*.*)\0*.*\0", L".pak Mod / Archive (*.pak;*.zip;*.7z;*.rar)\0*.pak;*.zip;*.7z;*.rar\0All Files (*.*)\0*.*\0"},

    // fps.* (0.0.2)
    {"fps.toggle",        L"Mở khoá FPS (GI FPS Unlocker)",                                                  L"Unlock FPS (GI FPS Unlocker)"},
    {"fps.target",        L"FPS mục tiêu:",                                                                  L"Target FPS:"},
    {"fps.installed",     L"Đã cài",                                                                         L"Installed"},
    {"fps.missing",       L"Chưa cài",                                                                       L"Not installed"},
    {"fps.install_btn",   L"Cài FPS Unlocker",                                                               L"Install FPS Unlocker"},
    {"fps.installing",    L"Đang cài đặt GI FPS Unlocker…",                                                  L"Installing GI FPS Unlocker…"},
    {"fps.install_ok",    L"Cài đặt GI FPS Unlocker thành công.",                                            L"GI FPS Unlocker installed successfully."},
    {"fps.note",          L"Dùng công cụ bên thứ ba 34736384/genshin-fps-unlock qua gói SpectrumQT, chỉ mở khoá FPS.", L"Uses third-party tool 34736384/genshin-fps-unlock via SpectrumQT package; FPS unlock only."},
    {"fps.invalid_range", L"FPS mục tiêu phải nằm trong khoảng 30–360.",                                     L"Target FPS must be between 30 and 360."},

    // ext.* (0.0.2)
    {"ext.header",               L"Extension",                                                               L"Extensions"},
    {"ext.manage",               L"Quản lý extension",                                                       L"Manage Extensions"},
    {"ext.manage_sub",           L"Cài đặt, cập nhật, bật/tắt hoặc gỡ bỏ extension trò chơi",                L"Install, update, enable/disable, or uninstall game extensions"},
    {"ext.add_repo",             L"Thêm repo extension",                                                     L"Add Extension Repo"},
    {"ext.add_repo_sub",         L"Thêm kho lưu trữ GitHub (owner/name hoặc URL) chứa extension.json",       L"Add a GitHub repository (owner/name or URL) containing extension.json"},
    {"ext.add_repo_prompt",      L"Nhập tên repo GitHub (ví dụ: owner/repo) hoặc URL GitHub:",               L"Enter GitHub repo (e.g. owner/repo) or GitHub URL:"},
    {"ext.check_updates",        L"Kiểm tra cập nhật extension",                                             L"Check Extension Updates"},
    {"ext.check_updates_sub",    L"Kiểm tra phiên bản mới cho tất cả extension đã biết",                     L"Check for newer versions across all known extensions"},
    {"ext.checking",             L"Đang kiểm tra cập nhật extension…",                                       L"Checking for extension updates…"},
    {"ext.check_done",           L"Đã hoàn tất kiểm tra cập nhật extension.",                                L"Extension update check complete."},
    {"ext.title",                L"Quản lý Extension",                                                       L"Extension Manager"},
    {"ext.col_name",             L"Tên extension",                                                           L"Extension"},
    {"ext.col_ver",              L"Phiên bản",                                                               L"Installed"},
    {"ext.col_latest",           L"Mới nhất",                                                                L"Latest"},
    {"ext.col_repo",             L"Kho lưu trữ",                                                             L"Repository"},
    {"ext.col_status",           L"Trạng thái",                                                              L"Status"},
    {"ext.btn_install",          L"Cài / Cập nhật",                                                          L"Install / Update"},
    {"ext.btn_toggle",           L"Bật / Tắt",                                                               L"Enable / Disable"},
    {"ext.btn_uninstall",        L"Gỡ cài đặt",                                                              L"Uninstall"},
    {"ext.btn_add",              L"Thêm repo…",                                                              L"Add Repo…"},
    {"ext.btn_check",            L"Kiểm tra cập nhật",                                                       L"Check Updates"},
    {"ext.status_enabled",       L"Đang bật",                                                                L"Enabled"},
    {"ext.status_disabled",      L"Đã tắt",                                                                  L"Disabled"},
    {"ext.status_not_installed", L"Chưa cài",                                                                L"Not installed"},
    {"ext.status_update",        L"Có bản cập nhật",                                                         L"Update available"},
    {"ext.builtin",              L"Tích hợp sẵn",                                                            L"Built-in"},
    {"ext.uninstall_confirm",    L"Gỡ extension đã chọn? (Tệp mod và Model Importer đã tải vẫn được giữ lại)", L"Uninstall selected extension? (Existing mods and Model Importer files will be kept)"},
    {"ext.installing",           L"Đang cài đặt extension…",                                                 L"Installing extension…"},
    {"ext.install_ok",           L"Đã cài đặt / cập nhật extension thành công.",                             L"Extension installed / updated successfully."},
    {"ext.added",                L"Đã thêm repo extension.",                                                 L"Extension repository added."},
    {"ext.reloaded",             L"Đã tải lại danh sách trò chơi.",                                          L"Reloaded games list."},

    // storage.* (0.0.2)
    {"storage.header",        L"Lưu trữ",                                                                    L"Storage"},
    {"storage.dir",           L"Thư mục lưu mod & gói",                                                      L"Mod & Package Storage Folder"},
    {"storage.dir_sub",       L"Vị trí lưu Importers, Mods, Presets và Packages",                            L"Location for Importers, Mods, Presets, and Packages"},
    {"storage.change",        L"Đổi thư mục lưu trữ…",                                                       L"Change Storage Folder…"},
    {"storage.change_sub",    L"Chọn thư mục mới và di chuyển dữ liệu mod sang đó",                          L"Choose a new folder and move existing mod data there"},
    {"storage.reset",         L"Khôi phục thư mục mặc định",                                                 L"Reset to Default Folder"},
    {"storage.reset_sub",     L"Di chuyển dữ liệu về lại thư mục dữ liệu mặc định của ứng dụng",             L"Move data back to the default application data directory"},
    {"storage.pick_title",    L"Chọn thư mục lưu trữ mod mới",                                               L"Select New Mod Storage Folder"},
    {"storage.move_confirm",  L"Di chuyển toàn bộ Importers, Mods, Presets và Packages sang thư mục mới?",   L"Move all Importers, Mods, Presets, and Packages to the new folder?"},
    {"storage.reset_confirm", L"Di chuyển dữ liệu mod về lại thư mục mặc định?",                             L"Move mod data back to the default data directory?"},
    {"storage.moving",        L"Đang di chuyển dữ liệu lưu trữ…",                                            L"Moving storage data…"},
    {"storage.move_ok",       L"Đã di chuyển thư mục lưu trữ thành công.",                                   L"Storage folder moved successfully."},
    {"storage.same_dir",      L"Thư mục được chọn trùng với thư mục lưu trữ hiện tại.",                      L"The selected folder is already the current storage directory."},
    {"storage.inside",        L"Thư mục mới không được nằm trong thư mục cũ.",                               L"The new folder cannot be inside the current one."},
    {"storage.cannot_create", L"Không tạo được thư mục:",                                                    L"Cannot create folder:"},
    {"storage.not_writable",  L"Không ghi được vào thư mục:",                                                L"Folder is not writable:"},
    {"storage.exists",        L"Thư mục đích đã có dữ liệu:",                                                L"Destination already has data:"},
    {"storage.copy_failed",   L"Sao chép thất bại:",                                                         L"Copy failed:"},

    // settings.* additions (0.0.3)
    {"settings.sources",        L"Nguồn mod",                                                                L"Mod sources"},
    {"settings.src_gamebanana", L"Nguồn GameBanana",                                                         L"GameBanana source"},
    {"settings.src_nexus",      L"Nguồn Nexus Mods",                                                         L"Nexus Mods source"},
    {"settings.src_moddb",      L"Nguồn ModDB",                                                              L"ModDB source"},
    {"settings.src_curseforge", L"Nguồn CurseForge",                                                         L"CurseForge source"},
    {"settings.show_nsfw",      L"Hiện nội dung NSFW (18+)",                                                 L"Show NSFW (18+) content"},
    {"settings.show_nsfw_sub",  L"Mặc định tắt. Chỉ dành cho người đủ 18 tuổi.",                             L"Off by default. Adults (18+) only."},
    {"settings.nsfw_confirm",   L"Nội dung NSFW chỉ dành cho người từ 18 tuổi trở lên. Bạn xác nhận mình đủ 18 tuổi và muốn hiện nội dung này?", L"NSFW content is for adults (18+) only. Confirm you are 18 or older and want to show it?"},
    {"settings.modmenu",        L"Mod Menu (skin)",                                                          L"Mod Menu (skin)"},
    {"settings.mod_autoreload", L"Tự nạp lại mod (F10) khi thay đổi",                                        L"Auto reload mods (F10) on change"},
    {"settings.preset_hotkeys", L"Phím nóng đổi preset (Ctrl+Alt+PageDown / PageUp)",                        L"Preset hotkeys (Ctrl+Alt+PageDown / PageUp)"},
    {"settings.hotkey_failed",  L"Không đăng ký được phím nóng (ứng dụng khác đang dùng).",                  L"Cannot register the hotkey (used by another app)."},

    // search.* additions (0.0.3)
    {"search.source_disabled",  L"Nguồn này đang tắt trong Cài đặt Extension.",                              L"This source is disabled in Extension settings."},
    {"search.all_sources_off",  L"Tất cả nguồn mod đang tắt. Hãy bật ít nhất 1 nguồn trong Cài đặt.",        L"All mod sources are off. Enable at least one in Settings."},
    {"search.nsfw_badge",       L"18+",                                                                      L"18+"},
    {"search.no_image",         L"Không có ảnh",                                                             L"No image"},

    // modmenu.* (0.0.3)
    {"modmenu.title",       L"Mod Menu (skin) — chỉ cài đặt skin, không can thiệp gameplay",                 L"Mod Menu (skin) — skin settings only, no gameplay changes"},
    {"modmenu.col_section", L"Mục",                                                                          L"Section"},
    {"modmenu.col_key",     L"Phím",                                                                         L"Key"},
    {"modmenu.col_type",    L"Kiểu",                                                                         L"Type"},
    {"modmenu.col_values",  L"Biến thể",                                                                     L"Variants"},
    {"modmenu.col_default", L"Mặc định",                                                                     L"Default"},
    {"modmenu.change_key",  L"Đổi phím…",                                                                    L"Change key…"},
    {"modmenu.press_key",   L"Nhấn phím muốn gán…",                                                          L"Press the key to assign…"},
    {"modmenu.set_default", L"Đặt mặc định",                                                                 L"Set default"},
    {"modmenu.restore",     L"Khôi phục bản gốc",                                                            L"Restore original"},
    {"modmenu.none",        L"Mod này không có phím đổi skin.",                                              L"This mod has no skin keys."},
    {"modmenu.bad_key",     L"Phím không hợp lệ.",                                                           L"Invalid key."},
    {"modmenu.saved",       L"Đã lưu. Nhấn F10 trong game để nạp lại (hoặc bật tự nạp lại).",                L"Saved. Press F10 in game to reload (or enable auto reload)."},
    {"modmenu.restored",    L"Đã khôi phục bản gốc.",                                                        L"Original restored."},

    // game.* additions (0.0.3)
    {"game.reload_mods",        L"Nạp lại mod (F10)",                                                        L"Reload mods (F10)"},
    {"game.reload_not_running", L"Game chưa chạy.",                                                          L"The game is not running."},
    {"game.conflicts",          L"⚠ %d xung đột giữa các mod đang bật",                                      L"⚠ %d conflicts between enabled mods"},
    {"game.conflict_detail",    L"Các mod sau cùng ghi đè hash %s:",                                         L"These mods override the same hash %s:"},
    {"game.integrity",          L"Kiểm tra toàn vẹn",                                                        L"Check integrity"},
    {"game.integrity_ok",       L"Importer đầy đủ, không thiếu tệp.",                                        L"Importer is complete."},
    {"game.integrity_missing",  L"Thiếu tệp:",                                                               L"Missing files:"},
    {"game.integrity_fix",      L"Sửa (cài lại)",                                                            L"Repair (reinstall)"},

    // preset.* (0.0.3)
    {"preset.applied_hotkey",   L"Đã áp dụng preset: %s",                                                    L"Preset applied: %s"},

    // archive.* & shortcut.* (0.0.3, aligned with archive.cpp & util.cpp TT() fallbacks)
    {"archive.7z_unsupported",    L"Tệp .7z dùng mật khẩu hoặc kiểu nén chưa hỗ trợ. Hãy giải nén bằng 7-Zip rồi nhập thư mục.", L"The .7z is password-protected or uses an unsupported method. Extract it with 7-Zip and import the folder."},
    {"archive.7z_mem",            L"Không đủ bộ nhớ để giải nén tệp .7z.",                                   L"Not enough memory to extract the .7z."},
    {"archive.damaged",           L"Tệp nén bị hỏng hoặc tải về chưa đủ. Hãy tải lại.",                      L"The archive is damaged or incomplete. Please download it again."},
    {"archive.not_archive",       L"Tệp không phải là tệp nén hợp lệ.",                                      L"The file is not a valid archive."},
    {"archive.read_error",        L"Không đọc được tệp nén (ổ đĩa lỗi hoặc tệp đang bị chiếm).",             L"Cannot read the archive (disk error or file in use)."},
    {"archive.unknown",           L"Giải nén thất bại vì lỗi không xác định.",                               L"Extraction failed with an unknown error."},
    {"archive.cannot_open",       L"Không mở được tệp: ",                                                    L"Cannot open file: "},
    {"archive.cannot_create",     L"Không tạo được tệp (thiếu quyền ghi?): ",                                L"Cannot create file (no write permission?): "},
    {"archive.cannot_create_dir", L"Không tạo được thư mục: ",                                               L"Cannot create folder: "},
    {"archive.write_failed",      L"Ghi tệp thất bại (ổ đĩa đầy?): ",                                        L"Write failed (disk full?): "},
    {"archive.cannot_start",      L"Không chạy được công cụ giải nén: ",                                     L"Cannot start the extractor: "},
    {"archive.timeout",           L"Giải nén quá 10 phút nên đã bị dừng.",                                   L"Extraction took more than 10 minutes and was stopped."},
    {"archive.rar_failed",        L"Tệp .rar hỏng, có mật khẩu hoặc không được hỗ trợ.",                     L"The .rar is damaged, password-protected or unsupported."},
    {"archive.unsupported",       L"Định dạng không hỗ trợ (chỉ .zip, .7z, .rar).",                          L"Unsupported format (only .zip, .7z, .rar)."},
    {"shortcut.no_desktop",       L"Không tìm thấy thư mục Desktop.",                                        L"Desktop folder not found."},
    {"shortcut.failed",           L"Không tạo được shortcut.",                                               L"Cannot create the shortcut."},
    {"shortcut.cannot_save",      L"Không lưu được shortcut: ",                                              L"Cannot save shortcut: "},

    // 0.0.4 additions (AyakaMods, Extension Guide, Wine/Linux, Asset Mods)
    {"settings.src_ayakamods",     L"Nguồn AyakaMods (18+)",                                                 L"AyakaMods source (18+)"},
    {"settings.src_ayakamods_sub", L"Cần bật 'Hiện nội dung NSFW (18+)' ở dưới. Chỉ mở tìm kiếm trên web.", L"Requires 'Show NSFW (18+) content' below. Web search only."},
    {"search.src_ayakamods",       L"AyakaMods (18+)",                                                       L"AyakaMods (18+)"},
    {"search.ayakamods_web_only",  L"AyakaMods không có API công khai. Mở trang tìm kiếm AyakaMods trong trình duyệt?", L"AyakaMods has no public API. Open AyakaMods search in your browser?"},
    {"ext.guide",                  L"Hướng dẫn tạo Extension",                                               L"Extension Creation Guide"},
    {"ext.guide_sub",              L"Mở tài liệu hướng dẫn cấu trúc extension.json trên GitHub",             L"Open extension.json guide on GitHub"},
    {"about.os_wine",              L"Đang chạy qua Wine/Linux — khuyến nghị dùng bản Portable.",             L"Running via Wine/Linux — Portable build recommended."},
    {"game.shortcut_wine_note",    L"Đang chạy trên Wine/Linux: hãy dùng file .desktop từ install.sh thay cho shortcut Windows.", L"Running on Wine/Linux: use the .desktop file from install.sh instead of Windows shortcuts."},
    {"game.btn_launch_game",       L"Chạy game",                                                             L"Launch game"},

    // asset.* (0.0.4)
    {"asset.info",              L"Mod asset thay tệp của game (có sao lưu). Chỉ mod hình ảnh. Mod có thể vi phạm điều khoản game — dùng tài khoản của bạn với rủi ro tự chịu.", L"Asset mods replace game files (with backup). Visual mods only. Mods may violate game terms — use your account at your own risk."},
    {"asset.col_name",          L"Tên mod",                                                                  L"Mod Name"},
    {"asset.col_size",          L"Dung lượng",                                                               L"Size"},
    {"asset.col_files",         L"Số tệp",                                                                   L"Files"},
    {"asset.col_status",        L"Trạng thái",                                                               L"Status"},
    {"asset.status_on",         L"Đã áp dụng",                                                               L"Applied"},
    {"asset.status_off",        L"Chưa bật",                                                                 L"Disabled"},
    {"asset.status_outdated",   L"Cần áp dụng lại",                                                          L"Needs re-apply"},
    {"asset.btn_import",        L"Nhập mod",                                                                 L"Import Mod"},
    {"asset.btn_reapply",       L"Áp dụng lại tất cả",                                                       L"Re-apply All"},
    {"asset.btn_restore",       L"Khôi phục game gốc",                                                       L"Restore Original"},
    {"asset.btn_open_dir",      L"Mở thư mục mod",                                                           L"Open Mod Folder"},
    {"asset.btn_delete",        L"Xoá mod",                                                                  L"Delete Mod"},
    {"asset.target_unknown",    L"Chưa chọn file thực thi của game (.exe) nên không xác định được thư mục đích.", L"Game executable (.exe) is not set, so the target folder is unknown."},
    {"asset.game_running_warn", L"Game đang chạy! Thay đổi tệp khi game đang mở có thể gây lỗi. Bạn vẫn muốn tiếp tục?", L"The game is currently running! Modifying files while running may cause errors. Continue anyway?"},
    {"asset.conflict_enable",   L"Không thể bật: trùng tệp với mod đang bật.",                               L"Cannot enable: file conflict with an enabled mod."},
    {"asset.bad_path",          L"Đường dẫn tệp trong mod không an toàn (chứa '..' hoặc đường dẫn tuyệt đối).", L"Unsafe file path inside mod (contains '..' or absolute path)."},
    {"asset.no_files",          L"Không tìm thấy tệp asset hợp lệ nào trong mod.",                           L"No valid asset files found in the mod."},
    {"asset.import_ok",         L"Đã nhập mod asset thành công.",                                            L"Asset mod imported successfully."},
    {"asset.reapply_ok",        L"Đã áp dụng lại toàn bộ mod asset đang bật.",                               L"Re-applied all enabled asset mods."},
    {"asset.restore_confirm",   L"Tắt tất cả mod asset và khôi phục toàn bộ tệp gốc của game?",              L"Disable all asset mods and restore all original game files?"},
    {"asset.restore_ok",        L"Đã khôi phục tệp gốc của game.",                                           L"Restored original game files."},
    {"asset.delete_confirm",    L"Chuyển mod asset đã chọn vào Thùng rác?",                                  L"Move selected asset mod to Recycle Bin?"},
    {"asset.conflicts_banner",  L"⚠ %d xung đột tệp giữa các mod asset",                                     L"⚠ %d file conflicts between asset mods"},
    {"asset.conflict_detail",   L"Các mod sau cùng cung cấp tệp %s:",                                        L"These mods provide the same file %s:"},
    {"asset.applying",          L"Đang áp dụng mod asset…",                                                  L"Applying asset mod…"},

    // 0.0.4 Wave 2 additions (Game Icons, MIMITools / Hunting, Registry FPS Unlocker)
    {"game.btn_change_icon",    L"Đổi icon…",                                                                L"Change Icon…"},
    {"game.btn_reset_icon",     L"Icon mặc định",                                                            L"Default Icon"},
    {"icon.bad_type",           L"Chỉ hỗ trợ ảnh .ico, .png, .jpg, .bmp.",                                   L"Only .ico, .png, .jpg and .bmp images are supported."},
    {"icon.too_big",            L"Không đọc được ảnh hoặc ảnh lớn hơn 5 MB.",                                L"The image cannot be read or is larger than 5 MB."},
    {"icon.invalid",            L"Tệp ảnh không hợp lệ.",                                                    L"The image file is not valid."},
    {"icon.copy_failed",        L"Không sao chép được ảnh vào thư mục dữ liệu.",                             L"Could not copy the image into the data folder."},

    {"mimitools.header",          L"Công cụ tạo mod (MIMITools)",                                            L"Mod Creator Tools (MIMITools)"},
    {"mimitools.hunting_label",   L"Chế độ Hunting:",                                                        L"Hunting mode:"},
    {"mimitools.hunting_off",     L"Tắt (0)",                                                                L"Off (0)"},
    {"mimitools.hunting_on",      L"Bật (1)",                                                                L"On (1)"},
    {"mimitools.hunting_hidden",  L"Bật-ẩn (2)",                                                             L"On-hidden (2)"},
    {"mimitools.hunting_0",       L"Hunting: Tắt (0)",                                                       L"Hunting: Off (0)"},
    {"mimitools.hunting_1",       L"Hunting: Bật (1)",                                                       L"Hunting: On (1)"},
    {"mimitools.hunting_2",       L"Hunting: Bật-ẩn (2)",                                                    L"Hunting: On-hidden (2)"},
    {"mimitools.hunting_saved",   L"Đã cập nhật chế độ Hunting.",                                            L"Hunting mode updated."},
    {"mimitools.hunting_missing", L"Chưa có d3dx.ini",                                                       L"No d3dx.ini"},
    {"mimitools.open_fa",         L"Mở FrameAnalysis",                                                       L"Open FrameAnalysis"},
    {"mimitools.docs",            L"Tài liệu MMT/MIMIBlender",                                               L"MMT/MIMIBlender Docs"},
    {"mimitools.note",            L"Dành cho người tạo mod: F8 trích khung hình để MMT/MIMIBlender xuất model. Tắt khi chơi bình thường.", L"For mod creators: F8 dumps frames for MMT/MIMIBlender model export. Turn off for normal play."},

    {"hunting.no_ini",          L"Chưa có d3dx.ini — hãy cài Model Importer trước.",                         L"d3dx.ini not found - install the Model Importer first."},
    {"hunting.no_section",      L"d3dx.ini không có mục [Hunting].",                                         L"d3dx.ini has no [Hunting] section."},
    {"hunting.write_failed",    L"Không ghi được d3dx.ini.",                                                 L"Could not write d3dx.ini."},
    {"hunting.no_line",         L"Không tìm thấy dòng hunting = trong [Hunting].",                           L"No \"hunting =\" line in [Hunting]."},

    {"fpsreg.header",           L"FPS Unlocker (HSR / HI3)",                                                 L"FPS Unlocker (HSR / HI3)"},
    {"fpsreg.source",           L"Nguồn: TwintailTeam/KeqingUnlock — chỉnh mục FPS trong Registry đồ hoạ của game, không can thiệp bộ nhớ.", L"Source: TwintailTeam/KeqingUnlock — edits the game's Registry graphics FPS setting, no memory access."},
    {"fpsreg.current_fmt",      L"Hiện tại: %d FPS",                                                         L"Current: %d FPS"},
    {"fpsreg.current_unknown",  L"Hiện tại: chưa đọc được (mở game 1 lần và chọn đồ hoạ Tuỳ chỉnh)",        L"Current: unknown (start the game once and choose Custom graphics)"},
    {"fpsreg.auto_apply",       L"Tự áp dụng khi khởi chạy",                                                 L"Apply on launch"},
    {"fpsreg.auto_apply_sub",   L"Tự ghi mức FPS đã chọn trước khi mở game",                                 L"Automatically apply selected FPS before launching the game"},
    {"fpsreg.apply_ok",         L"Đã áp dụng mức %d FPS cho %s.",                                            L"Applied %d FPS for %s."},
    {"fpsreg.no_key",           L"Chưa có cài đặt đồ hoạ của game. Hãy mở game 1 lần và chọn chất lượng đồ hoạ Tuỳ chỉnh.", L"No graphics settings found. Start the game once and choose the Custom graphics preset."},
    {"fpsreg.no_value",         L"Không tìm thấy mục cài đặt FPS. Hãy chọn đồ hoạ Tuỳ chỉnh trong game rồi thử lại.", L"FPS setting not found. Choose the Custom graphics preset in the game and try again."},
    {"fpsreg.no_field",         L"Cài đặt đồ hoạ không có trường FPS.",                                      L"The graphics settings have no FPS field."},
    {"fpsreg.write_failed",     L"Không ghi được cài đặt FPS vào Registry.",                                 L"Could not write the FPS setting to the registry."},
};

const std::vector<I18nEntry>& SortedEntries() {
    static const std::vector<I18nEntry> sorted = []() {
        std::vector<I18nEntry> v(std::begin(kEntries), std::end(kEntries));
        std::sort(v.begin(), v.end(), [](const I18nEntry& a, const I18nEntry& b) {
            return std::strcmp(a.key, b.key) < 0;
        });
        return v;
    }();
    return sorted;
}

} // namespace

const wchar_t* T(const char* key) {
    if (!key || key[0] == '\0') {
        return L"";
    }

    const auto& entries = SortedEntries();
    const auto it = std::lower_bound(
        entries.begin(), entries.end(), key,
        [](const I18nEntry& entry, const char* target) {
            return std::strcmp(entry.key, target) < 0;
        });

    if (it != entries.end() && std::strcmp(it->key, key) == 0) {
        return (Cfg().lang == 0) ? it->vi : it->en;
    }

    static std::mutex fallbackMtx;
    static std::map<std::string, std::wstring> fallbackCache;
    std::lock_guard<std::mutex> lock(fallbackMtx);

    const auto cached = fallbackCache.find(key);
    if (cached != fallbackCache.end()) {
        return cached->second.c_str();
    }

    std::wstring widened = Utf8ToW(key);
    if (widened.empty()) {
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(key); *p != '\0'; ++p) {
            widened.push_back(static_cast<wchar_t>(*p));
        }
    }

    const auto inserted = fallbackCache.emplace(std::string(key), std::move(widened));
    return inserted.first->second.c_str();
}

} // namespace yomi
