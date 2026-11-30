// selftest_v7.cpp - 0.0.7 selftest (owner: Claude). main.cpp --selftest calls SelftestV7(lines).
// Runs on temporary folders; any user file it has to touch (hash db cache, GameState of gi) is backed up and restored.
#include "core.h"
#include <cmath>
#include <cstring>
#include <cstdint>

namespace yomi {

int SelftestV7(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const std::wstring& what) { lines.push_back(std::wstring(ok ? L"PASS " : L"FAIL ") + what); if (!ok) ++fails; };
    auto info = [&](const std::wstring& what) { lines.push_back(L"INFO " + what); };
    std::wstring base = JoinPath(TempDir(), L"selftest_v7_ỹ");
    DeleteDirRecursive(base);
    EnsureDir(base);
    std::wstring err;

    // ---- version / CurseForge direct link (gist FaustVX)
    check(CompareVersions(YOMI_VERSION, L"0.0.7") >= 0, L"v7 version >= 0.0.7");   // 0.0.8: was an exact match (broke on every release)
    check(CurseForgeDirectUrl(4567890, L"My Mod 1.2.zip") == L"https://mediafilez.forgecdn.net/files/4567/890/My%20Mod%201.2.zip",
          L"v7 CurseForgeDirectUrl (ForgeCDN /files/<id/1000>/<id%1000>/<name>)");
    check(CurseForgeDirectUrl(0, L"x.zip").empty(), L"v7 CurseForgeDirectUrl refuses id 0");

    // ---- suggested mods
    {
        const auto& s = SuggestedMods();
        int nsfw = 0; for (auto& m : s) if (m.nsfw) ++nsfw;
        check(s.size() == 3 && nsfw == 1, L"v7 SuggestedMods: 3 GameBanana mods, 1 NSFW-only");
    }

    // ---- artifact odds (pure math)
    {
        std::vector<std::wstring> subs4 = { L"CR", L"CD", L"ATK_P", L"HP" }, subs3 = { L"CR", L"CD", L"ATK_P" };
        std::vector<std::wstring> t = { L"CR", L"CD" };
        double p0 = GiArtifactChance(subs4, 0, L"ATK", t, 0.0, 0.0);
        double pAll = GiArtifactChance(subs4, 0, L"ATK", t, 0.0, 0.7);      // at least one CR/CD roll in 5: 1 - (1/2)^5
        double pDone = GiArtifactChance(subs4, 20, L"ATK", t, 2.0, 3.0);    // fully upgraded below threshold
        double pNone = GiArtifactChance({ L"HP", L"DEF", L"EM", L"ER" }, 0, L"ATK", t, 0.0, 0.7);
        double p3 = GiArtifactChance(subs3, 0, L"ATK", t, 2.0, 2.0);
        double mono1 = GiArtifactChance(subs4, 0, L"ATK", t, 0.0, 2.0), mono2 = GiArtifactChance(subs4, 0, L"ATK", t, 0.0, 3.0);
        check(std::fabs(p0 - 1.0) < 1e-9 && std::fabs(pAll - (1.0 - std::pow(0.5, 5))) < 1e-9 && pDone == 0.0 && pNone == 0.0 && p3 == 1.0 && mono1 >= mono2,
              L"v7 GiArtifactChance (bounds, 1-(1/2)^5, monotonic, 3-substat branch)");
    }

    // ---- SaveModPageExtras: source_url.txt (GB 23016), no images -> no network
    {
        std::wstring md = JoinPath(base, L"mod ỹ");
        EnsureDir(md);
        ModDetail d; d.url = L"https://gamebanana.com/mods/123";
        std::string u;
        check(SaveModPageExtras(md, d, true, err) && ReadFileBytes(JoinPath(md, L"source_url.txt"), u) && u.find("gamebanana.com/mods/123") != std::string::npos,
              L"v7 SaveModPageExtras writes source_url.txt");
    }

    const GameDef* gi = FindGame(L"gi");
    if (!gi) { check(false, L"v7 game gi for selftest"); DeleteDirRecursive(base); return fails; }

    // ---- hashdb: write a cache table, detect the character of a fake mod
    {
        std::wstring cache = JoinPath(JoinPath(DataDir(), L"Cache"), L"hashdb_gi.tsv"), bak = cache + L".selftest";
        bool had = PathExists(cache);
        if (had) CopyFileW(cache.c_str(), bak.c_str(), FALSE);
        EnsureDir(JoinPath(DataDir(), L"Cache"));
        WriteFileBytes(cache, "# test\n0123abcd\tFurina\tchar\tBodyA\n89abcdef\tFurina\tchar\tHead\nfedcba98\tKlee\tchar\tBodyA\n11112222\tHilichurl\tenemy\tBody\n");
        ModInfo m; m.path = JoinPath(base, L"Furina skin ỹ"); m.folderName = L"Furina skin ỹ";
        EnsureDir(JoinPath(m.path, L"sub"));
        WriteFileBytes(JoinPath(m.path, L"mod.ini"), "[TextureOverrideFurinaBody]\r\nhash = 0123ABCD\r\n[TextureOverrideKlee]\r\nhash=fedcba98\r\n");
        WriteFileBytes(JoinPath(JoinPath(m.path, L"sub"), L"head.ini"), "[TextureOverrideHead]\nhash = 89abcdef\n; $hash = 11112222\n");
        std::wstring who = DetectModCharacter(*gi, m);
        auto names = HashDbNames(*gi, L"char");
        check(HashDbAvailable(*gi) && who == L"Furina" && names.size() == 2 && HashDbLookup(*gi, L"11112222", nullptr) == L"Hilichurl" &&
              HashDbLookup(*gi, L"11112222", L"char").empty(), L"v7 hashdb DetectModCharacter (votes, case, recursion) + names + lookup");
        DeleteFileW(cache.c_str());
        DeleteFileW(JoinPath(JoinPath(DataDir(), L"Cache"), L"modchar_gi.tsv").c_str());
        if (had) MoveFileExW(bak.c_str(), cache.c_str(), MOVEFILE_REPLACE_EXISTING);
    }

    // ---- GB 16433 "7.2 Fix All Character Mods" (Gi72): hash swap 7.2 + 4.4, VG remap of the blend buffer, idempotent, rollback
    {
        std::wstring md = JoinPath(base, L"Gi72 mod ỹ");
        EnsureDir(md);
        std::string ini = "[TextureOverrideAmber]\r\nhash = caddc4c6\r\n[TextureOverrideOdette]\r\nhash = 1EF5195E\r\n";
        WriteFileBytes(JoinPath(md, L"mod.ini"), ini);
        std::string blend(64, '\0');
        float w = 1.0f; uint32_t ix = 0; memcpy(&blend[0], &w, 4); memcpy(&blend[16], &ix, 4);   // vertex 0: weight 1 on VG 0
        WriteFileBytes(JoinPath(md, L"AmberBlend.buf"), blend);
        ModFixReport r1, r2, r3; std::wstring e;
        bool prev = RunModFix(*gi, md, ModFixKind::Gi72, true, r1, e) && r1.changes.size() == 3;
        bool ap = RunModFix(*gi, md, ModFixKind::Gi72, false, r2, e);
        std::string after, bAfter; ReadFileBytes(JoinPath(md, L"mod.ini"), after); ReadFileBytes(JoinPath(md, L"AmberBlend.buf"), bAfter);
        uint32_t nix = 0; if (bAfter.size() >= 20) memcpy(&nix, &bAfter[16], 4);
        bool content = after.find("a2ea4b2d") != std::string::npos && after.find("6e92bf69") != std::string::npos && after.find("\r\n") != std::string::npos && nix == 7;
        bool again = RunModFix(*gi, md, ModFixKind::Gi72, false, r3, e) && r3.changes.empty();
        bool rb = RollbackModFix(md, e);
        std::string back; ReadFileBytes(JoinPath(md, L"AmberBlend.buf"), back);
        std::string iniBack; ReadFileBytes(JoinPath(md, L"mod.ini"), iniBack);
        check(prev && ap && content && again && rb && back == blend && iniBack == ini,
              L"v7 Gi72 (GB 16433): preview 3, hashes 4.4/7.2 (case-insensitive, CRLF kept), Amber VG remap 0->7, idempotent, rollback");
    }

    // ---- ReShade on a fake game folder
    {
        GameState& st = StateOf(*gi);
        std::wstring prevExe = st.exePath;
        std::wstring gdir = JoinPath(base, L"Genshin Impact Game");
        EnsureDir(gdir);
        st.exePath = JoinPath(gdir, L"GenshinImpact.exe");
        WriteFileBytes(st.exePath, "MZ fake");
        WriteFileBytes(JoinPath(gdir, L"dxgi.dll"), std::string("MZ....ReShade....", 17));
        WriteFileBytes(JoinPath(gdir, L"ReShade.ini"), "[GENERAL]\r\nPresetPath=.\\ReShadePreset.ini\r\n");
        WriteFileBytes(JoinPath(gdir, L"ReShadePreset.ini"), "Techniques=SMAA@SMAA.fx\r\n");
        std::wstring ext = JoinPath(base, L"Preset Đẹp.ini");
        WriteFileBytes(ext, "Techniques=Clarity@Clarity.fx\r\n");
        ReShadeInfo r = DetectReShade(*gi);
        bool det = r.installed && r.enabled && r.dll == L"dxgi.dll" && r.presets.size() == 1;
        bool off = SetReShadeEnabled(*gi, false, err) && PathExists(JoinPath(gdir, L"dxgi.dll.yomi-off")) && !DetectReShade(*gi).enabled;
        bool on = SetReShadeEnabled(*gi, true, err) && PathExists(JoinPath(gdir, L"dxgi.dll"));
        bool imp = ImportReShadePreset(*gi, ext, err) && DetectReShade(*gi).presets.size() == 2;
        std::wstring np = JoinPath(JoinPath(gdir, L"reshade-presets"), L"Preset Đẹp.ini");
        bool sel = SetReShadePreset(*gi, np, err) && PathExists(JoinPath(gdir, L"ReShade.ini.yomi.bak"));
        std::string iniNow; ReadFileBytes(JoinPath(gdir, L"ReShade.ini"), iniNow);
        bool val = iniNow.find(WToUtf8(L"PresetPath=.\\reshade-presets\\Preset Đẹp.ini")) != std::string::npos && DetectReShade(*gi).activePreset == np;
        check(det && off && on && imp && sel && val,
              std::wstring(L"v7 ReShade detect / disable / enable / import / select preset (backup once) [") + (det ? L"d" : L"-") + (off ? L"o" : L"-") +
              (on ? L"n" : L"-") + (imp ? L"i" : L"-") + (sel ? L"s" : L"-") + (val ? L"v" : L"-") + L"]");
        st.exePath = prevExe;
    }

    // ---- FPS: native exe + runtime probe (information only: depends on the machine)
    info(std::wstring(L"v7 NativeFpsUnlockerAvailable=") + (NativeFpsUnlockerAvailable() ? L"1" : L"0") +
         L" NetDesktopRuntimeInstalled=" + (NetDesktopRuntimeInstalled() ? L"1" : L"0"));
    check(IsNativeFpsExe(L"C:\\x\\GI-FPS-Native\\UnlockFPS.exe") && !IsNativeFpsExe(L"C:\\x\\unlockfps_nc.exe"), L"v7 IsNativeFpsExe");

    // ---- Genshin tools data (network; skipped offline)
    if (GiToolsRefresh(false, err)) {
        const auto& ch = GiCharacters();
        const GiCharacter* furina = nullptr; for (auto& c : ch) if (c.id == L"Furina") furina = &c;
        int tf[3] = { 1, 1, 1 }, tt[3] = { 10, 10, 10 };
        auto cost = furina ? GiCharacterCost(furina->id, 1, false, 90, false, tf, tt) : std::vector<GiItemCount>{};
        long long mora = 0, crowns = 0, wit = 0;
        for (auto& c : cost) { if (c.item == L"Mora") mora = c.count; if (c.item == L"Crown of Insight") crowns = c.count; if (c.item == L"Hero's Wit") wit = c.count; }
        // 1->90 + 3x talents 1->10: ~7.1M Mora (levels ~1.67M + ascension 420k + talents 3x1.65M), 3 crowns, ~419 Hero's Wit
        check(GiAchievements().size() > 400 && ch.size() > 80 && furina && crowns == 3 && mora > 6000000 && mora < 8000000 && wit > 400 && wit < 430,
              L"v7 Genshin tools: data + character cost 1->90, talents 10/10/10 (Mora " + std::to_wstring(mora) + L", Wit " + std::to_wstring(wit) + L")");
        SYSTEMTIME mon{}; mon.wYear = 2026; mon.wMonth = 11; mon.wDay = 30; mon.wHour = 12;   // Monday noon local
        int prevSrv = Cfg().giServer; Cfg().giServer = 0;
        auto dom = GiDomainsToday(mon);
        bool freedom = false; for (auto& d : dom) if (d.material == L"Freedom Book") freedom = true;
        SYSTEMTIME sun = mon; sun.wDay = 29;
        auto domSun = GiDomainsToday(sun);
        Cfg().giServer = prevSrv;
        check(freedom && domSun.size() > dom.size(), L"v7 GiDomainsToday (Monday has Freedom books, Sunday has every domain)");
        auto w = GiWeapons();
        const GiWeapon* ww = nullptr; for (auto& x : w) if (x.rarity == 5) { ww = &x; break; }
        auto wc = ww ? GiWeaponCost(ww->id, 1, false, 90, false) : std::vector<GiItemCount>{};
        check(ww && wc.size() >= 5, L"v7 GiWeaponCost 5-star 1->90");
    } else {
        info(L"v7 Genshin tools data: offline, skipped (" + err + L")");
    }
    // tier list + achievements on the real files: save, read back, restore
    {
        auto prev = GiLoadTierList();
        std::map<std::wstring, std::vector<std::wstring>> t = { { L"S", { L"Furina", L"Nahida" } }, { L"A", { L"Klee \"\\ test" } } };
        bool ok = GiSaveTierList(t, err);
        auto back = GiLoadTierList();
        check(ok && back == t, L"v7 tier list save/load (JSON escaping)");
        GiSaveTierList(prev, err);
        std::wstring id = L"Selftest/ỹ achievement";
        GiSetAchievementDone(id, true);
        bool d1 = GiAchievementDone(id);
        GiSetAchievementDone(id, false);
        check(d1 && !GiAchievementDone(id), L"v7 achievement done flag save/clear");
    }

    DeleteDirRecursive(base);
    return fails;
}

} // namespace yomi
