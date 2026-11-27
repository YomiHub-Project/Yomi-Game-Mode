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
    {"err.archive_unsupported", L"Định dạng lưu trữ chưa được hỗ trợ (lộ trình 0.0.2). Chỉ hỗ trợ .zip.", L"Archive format not supported yet (0.0.2 roadmap). Only .zip is supported."},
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
