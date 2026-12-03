package com.yomiproject.gamemodlauncher.ui

import com.yomiproject.gamemodlauncher.core.AppLang

data class MenuSlotDef(
    val id: String,
    val groupIndex: Int,
    val titleVi: String,
    val titleEn: String,
    val androidSupported: Boolean
) {
    fun title(lang: AppLang): String = if (lang == AppLang.VI) titleVi else titleEn
}

data class MenuGroupDef(
    val index: Int,
    val titleVi: String,
    val titleEn: String,
    val items: List<MenuSlotDef>
) {
    fun title(lang: AppLang): String = if (lang == AppLang.VI) titleVi else titleEn
}

/**
 * Exact 51-item / 7-group Menu Mods catalog matching Windows `src/ui_game.cpp` and sheet `Menu Mods`.
 * Group sizes: 7 + 7 + 8 + 5 + 11 + 9 + 4 = 51.
 * Android supported items: 35 / 51 (16 strictly Windows-only).
 */
object MenuModsCatalog {
    val groups: List<MenuGroupDef> = listOf(
        MenuGroupDef(
            index = 0,
            titleVi = "Khởi chạy",
            titleEn = "Launch",
            items = listOf(
                MenuSlotDef("launch_mods", 0, "Khởi chạy + Mod", "Launch + Mods", false),
                MenuSlotDef("launch_vanilla", 0, "Chạy không mod", "Launch without mods", false),
                MenuSlotDef("install_importer", 0, "Cài/Cập nhật Model Importer", "Install/Update Model Importer", true),
                MenuSlotDef("check_integrity", 0, "Kiểm tra toàn vẹn", "Check integrity", false),
                MenuSlotDef("reload_f10", 0, "Nạp lại mod (F10)", "Reload mods (F10)", false),
                MenuSlotDef("pick_exe", 0, "Chọn file game", "Select game executable", false),
                MenuSlotDef("auto_detect", 0, "Tự dò game", "Auto-detect game", false)
            )
        ),
        MenuGroupDef(
            index = 1,
            titleVi = "Thư mục & tiện ích",
            titleEn = "Folders & utilities",
            items = listOf(
                MenuSlotDef("open_mods_dir", 1, "Mở thư mục Mods", "Open Mods folder", true),
                MenuSlotDef("open_importer_dir", 1, "Mở thư mục Importer", "Open Importer folder", false),
                MenuSlotDef("search_mods", 1, "Tìm mod", "Search mods", true),
                MenuSlotDef("companions", 1, "Ứng dụng chạy kèm", "Companion apps", false),
                MenuSlotDef("shortcut", 1, "Tạo shortcut", "Create shortcut", true),
                MenuSlotDef("change_icon", 1, "Đổi icon", "Change icon", true),
                MenuSlotDef("reset_icon", 1, "Icon mặc định", "Default icon", true)
            )
        ),
        MenuGroupDef(
            index = 2,
            titleVi = "Công cụ",
            titleEn = "Tools",
            items = listOf(
                MenuSlotDef("script_hook_v", 2, "Script Hook V", "Script Hook V", false),
                MenuSlotDef("reshade", 2, "ReShade", "ReShade", false),
                MenuSlotDef("game_tools", 2, "Công cụ (game tương ứng)", "Game tools", true),
                MenuSlotDef("launch_profile", 2, "Mẫu khởi chạy", "Launch template", false),
                MenuSlotDef("update_hashdb", 2, "Cập nhật bảng nhân vật", "Update character table", true),
                MenuSlotDef("mimitools", 2, "Công cụ tạo mod (MIMITools)", "Mod creator tools (MIMITools)", false),
                MenuSlotDef("open_fa", 2, "Mở FrameAnalysis", "Open FrameAnalysis", false),
                MenuSlotDef("mimi_docs", 2, "Tài liệu MMT/MIMITools", "MMT/MIMITools docs", true)
            )
        ),
        MenuGroupDef(
            index = 3,
            titleVi = "Loại mod",
            titleEn = "Mod types",
            items = listOf(
                MenuSlotDef("tab_3dmigoto", 3, "3Dmigoto Mods", "3Dmigoto Mods", true),
                MenuSlotDef("tab_pak", 3, ".pak Mods", ".pak Mods", true),
                MenuSlotDef("tab_asset", 3, "Mod Asset", "Asset Mods", true),
                MenuSlotDef("tab_skin", 3, "Skin Menu", "Skin Menu", true),
                MenuSlotDef("launch_args", 3, "Tham số khởi chạy", "Launch arguments", false)
            )
        ),
        MenuGroupDef(
            index = 4,
            titleVi = "Danh sách mod",
            titleEn = "Mod list",
            items = listOf(
                MenuSlotDef("filter_mods", 4, "Tìm mod theo tên, nhóm, phím,...", "Filter by name, group, keys...", true),
                MenuSlotDef("import_mod", 4, "Nhập mod", "Import mod", true),
                MenuSlotDef("reapply_all", 4, "Áp dụng lại tất cả", "Re-apply all", true),
                MenuSlotDef("import_folder", 4, "Nhập thư mục", "Import folder", true),
                MenuSlotDef("refresh_local", 4, "Làm mới cục bộ", "Local refresh", true),
                MenuSlotDef("playlist", 4, "Playlist", "Playlist", true),
                MenuSlotDef("refresh", 4, "Làm mới", "Refresh", true),
                MenuSlotDef("toggle_all", 4, "Bật/Tắt tất cả", "Enable/Disable all", true),
                MenuSlotDef("enable_selected", 4, "Bật đã chọn", "Enable selected", true),
                MenuSlotDef("disable_selected", 4, "Tắt đã chọn", "Disable selected", true),
                MenuSlotDef("delete_selected", 4, "Xoá đã chọn", "Delete selected", true)
            )
        ),
        MenuGroupDef(
            index = 5,
            titleVi = "Sửa & bảo trì",
            titleEn = "Repair & maintenance",
            items = listOf(
                MenuSlotDef("mod_menu_skin", 5, "Mod Menu (Skin)", "Mod Menu (Skin)", true),
                MenuSlotDef("hash_fix", 5, "Sửa skin sau cập nhật game", "Fix skin after game update", true),
                MenuSlotDef("mod_fix_tools", 5, "Công cụ sửa mod", "Mod fix tools", true),
                MenuSlotDef("cleanup_mods", 5, "Dọn & kiểm tra mod", "Clean & check mods", true),
                MenuSlotDef("check_mod_updates", 5, "Kiểm tra cập nhật mod", "Check mod updates", true),
                MenuSlotDef("update_all_mods", 5, "Cập nhật tất cả", "Update all", true),
                MenuSlotDef("restore_vanilla", 5, "Khôi phục game gốc", "Restore vanilla game", false),
                MenuSlotDef("delete_mod", 5, "Xoá mod", "Delete mod", true),
                MenuSlotDef("gta_added_peds", 5, "Danh sách skin cho Simple Trainer", "Simple Trainer skin list", false)
            )
        ),
        MenuGroupDef(
            index = 6,
            titleVi = "Preset",
            titleEn = "Presets",
            items = listOf(
                MenuSlotDef("preset_select", 6, "Preset", "Preset", true),
                MenuSlotDef("preset_save", 6, "Lưu preset", "Save preset", true),
                MenuSlotDef("preset_apply", 6, "Áp dụng", "Apply", true),
                MenuSlotDef("preset_delete", 6, "Xoá", "Delete", true)
            )
        )
    )

    fun allSlots(): List<MenuSlotDef> = groups.flatMap { it.items }

    fun supportedCount(): Int = allSlots().count { it.androidSupported }
}
