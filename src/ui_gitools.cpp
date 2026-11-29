
#include "ui.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <set>
#include <thread>

namespace yomi {
namespace {

constexpr wchar_t kClass[] = L"YomiGenshinTools";
constexpr UINT kLoaded = WM_APP + 60;
enum { Tabs = 100, Group, Query, Kind, Subject, From, To, FromAsc, ToAsc, Talent,
       Date, Tier, Member, Add, Remove, Subs, MainStat, Targets, Level, Score, Threshold, Run, Results };

struct Load {
    bool ok = false;
    std::wstring err;
    std::atomic<bool> done{false};
    std::atomic<HWND> target{nullptr};
};
struct Window {
    HWND hwnd, tabs, progress, status, credit;
    std::vector<HWND> fields;
    std::vector<const GiAchievement*> visible;
    std::map<std::wstring, std::vector<std::wstring>> tiers;
    std::shared_ptr<Load> load;
    bool ready = false;
    bool filling = false;
};
HWND instance = nullptr;
std::shared_ptr<Load> pendingLoad;

std::wstring Value(HWND h) {
    std::wstring s(GetWindowTextLengthW(h) + 1, L'\0');
    s.resize(GetWindowTextW(h, &s[0], static_cast<int>(s.size())));
    return s;
}
HWND Field(Window& w, HWND h, int x, int y, int width, int height) {
    w.fields.push_back(h);
    MoveWindow(h, S(x), S(y), S(width), S(height), TRUE);
    ShowWindow(h, SW_SHOW);
    return h;
}
HWND Edit(Window& w, int id, const wchar_t* value, int x, int y, int width) {
    return Field(w, CreateEdit(w.hwnd, id, value), x, y, width, 26);
}
void Label(Window& w, const wchar_t* label, int x, int y, int width) {
    Field(w, CreateLabel(w.hwnd, 0, label), x, y + 3, width, 24);
}
void AddChoice(HWND h, const std::wstring& value) {
    SendMessageW(h, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value.c_str()));
}
HWND Combo(Window& w, int id, int x, int y, int width) {
    HWND h = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
        0, 0, 0, 0, w.hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    SetFont(h, Th().font);
    MakeRoundedInput(h);
    return Field(w, h, x, y, width, 230);
}
void Button(Window& w, int id, const wchar_t* label, int x, int y, int width, RowKind kind = RowKind::Button) {
    Field(w, CreateRow(w.hwnd, id, kind, label), x, y, width, kind == RowKind::Toggle ? 38 : 29);
}
void Output(Window& w, int y) {
    Field(w, CreateEdit(w.hwnd, Results, L"", true, true), 24, y, 634, 402 - y);
}
void Print(Window& w, const std::wstring& s) {
    SetWindowTextW(GetDlgItem(w.hwnd, Results), s.c_str());
}
int Selected(Window& w, int id) {
    return static_cast<int>(SendDlgItemMessageW(w.hwnd, id, CB_GETCURSEL, 0, 0));
}
void Select(Window& w, int id, int i) {
    SendDlgItemMessageW(w.hwnd, id, CB_SETCURSEL, i, 0);
}
int Tab(Window& w) { return TabCtrl_GetCurSel(w.tabs); }

void Achievements(Window& w) {
    const auto group = Value(GetDlgItem(w.hwnd, Group));
    auto query = Value(GetDlgItem(w.hwnd, Query));
    for (auto& c : query) c = static_cast<wchar_t>(towlower(c));
    auto lv = GetDlgItem(w.hwnd, Results);
    w.filling = true;
    ListView_DeleteAllItems(lv);
    w.visible.clear();
    int done = 0, primos = 0, total = 0;
    for (const auto& a : GiAchievements()) {
        if (Selected(w, Group) > 0 && a.category != group) continue;
        auto hay = a.name + L" " + a.desc;
        for (auto& c : hay) c = static_cast<wchar_t>(towlower(c));
        if (hay.find(query) == std::wstring::npos) continue;
        ++total;
        bool checked = GiAchievementDone(a.id);
        if (checked) { ++done; primos += a.primos; }
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(w.visible.size());
        item.pszText = const_cast<wchar_t*>(a.name.c_str());
        const int row = ListView_InsertItem(lv, &item);
        if (row < 0) continue;
        w.visible.push_back(&a);
        ListView_SetItemText(lv, row, 1, const_cast<wchar_t*>(a.desc.c_str()));
        ListView_SetCheckState(lv, row, checked);
    }
    w.filling = false;
    auto status = std::to_wstring(done) + L"/" + std::to_wstring(total) + L" · " +
        std::to_wstring(primos) + L" " + TT("gi.primos", L"Nguyên thạch", L"Primogems");
    SetWindowTextW(w.status, status.c_str());
}

void Subjects(Window& w) {
    HWND h = GetDlgItem(w.hwnd, Subject);
    SendMessageW(h, CB_RESETCONTENT, 0, 0);
    bool weapon = Selected(w, Kind) == 1;
    if (weapon) for (const auto& v : GiWeapons()) AddChoice(h, v.name);
    else for (const auto& v : GiCharacters()) AddChoice(h, v.name);
    Select(w, Subject, 0);
    EnableWindow(GetDlgItem(w.hwnd, Talent), !weapon);
}

void TierMembers(Window& w) {
    static const wchar_t* keys[] = {L"S",L"A",L"B",L"C",L"D"};
    std::wstring output;
    for (const auto* key : keys) {
        output += std::wstring(key) + L"   ";
        for (const auto& id : w.tiers[key]) {
            for (const auto& c : GiCharacters()) {
                if (c.id == id) { output += c.name + L"   "; break; }
            }
        }
        output += L"\r\n\r\n";
    }
    Print(w, output);
}
void ChangeTier(Window& w, bool add) {
    int row = Selected(w, Tier), member = Selected(w, Member);
    if (row < 0 || row >= 5 || member < 0 || member >= static_cast<int>(GiCharacters().size())) return;
    const auto& id = GiCharacters()[member].id;
    auto next = w.tiers;
    const std::wstring key(1, L"SABCD"[row]);
    for (auto& pair : next) {
        if (add || pair.first == key) {
            auto& members = pair.second;
            members.erase(std::remove(members.begin(), members.end(), id), members.end());
        }
    }
    if (add) next[key].push_back(id);
    std::wstring err;
    if (!GiSaveTierList(next, err)) { Msg(w.hwnd, err, MB_OK | MB_ICONERROR); return; }
    w.tiers = std::move(next);
    TierMembers(w);
}

bool Number(Window& w, int id, double& value) {
    const auto text = Value(GetDlgItem(w.hwnd, id));
    wchar_t* end = nullptr;
    value = std::wcstod(text.c_str(), &end);
    return end != text.c_str() && !*end && std::isfinite(value);
}
void Calculate(Window& w) {
    auto invalid = [&] { Print(w, TT("gi.invalid", L"Giá trị nhập không hợp lệ.", L"Invalid input.")); };
    if (Tab(w) == 1) {
        double from, to;
        if (!Number(w, From, from) || !Number(w, To, to) || from < 1 || to > 90 ||
            from > to || std::floor(from) != from || std::floor(to) != to) { invalid(); return; }
        int i = Selected(w, Subject);
        if (i < 0) return;
        bool f = GetRowToggle(GetDlgItem(w.hwnd, FromAsc)), t = GetRowToggle(GetDlgItem(w.hwnd, ToAsc));
        std::vector<GiItemCount> cost;
        if (Selected(w, Kind) == 1) {
            cost = GiWeaponCost(GiWeapons()[i].id, static_cast<int>(from), f, static_cast<int>(to), t);
        } else {
            int a[3], b[3], n = 0;
            auto value = Value(GetDlgItem(w.hwnd, Talent));
            if (swscanf_s(value.c_str(), L"%d-%d %d-%d %d-%d%n", &a[0], &b[0], &a[1], &b[1], &a[2], &b[2], &n) != 6 ||
                n != static_cast<int>(value.size())) { invalid(); return; }
            for (int j = 0; j < 3; ++j) {
                if (a[j] < 1 || b[j] > 10 || a[j] > b[j]) { invalid(); return; }
            }
            cost = GiCharacterCost(GiCharacters()[i].id, static_cast<int>(from), f, static_cast<int>(to), t, a, b);
        }
        std::wstring out;
        for (const auto& c : cost) out += c.item + L"\t" + std::to_wstring(c.count) + L"\r\n";
        Print(w, out.empty() ? TT("gi.no_cost", L"Không cần thêm nguyên liệu.", L"No additional materials required.") : out);
    } else if (Tab(w) == 2) {
        SYSTEMTIME date{};
        if (DateTime_GetSystemtime(GetDlgItem(w.hwnd, Date), &date) != GDT_VALID) return;
        // Interpret a calendar selection at noon on the chosen server's clock.
        date.wHour = 12;
        date.wMinute = date.wSecond = date.wMilliseconds = 0;
        static const int serverOffsets[] = {8, -5, 1};
        const int server = (std::max)(0, (std::min)(2, Cfg().giServer));
        FILETIME time{};
        if (!SystemTimeToFileTime(&date, &time)) return;
        ULARGE_INTEGER ticks{};
        ticks.LowPart = time.dwLowDateTime;
        ticks.HighPart = time.dwHighDateTime;
        const auto utcTicks = static_cast<LONGLONG>(ticks.QuadPart) - serverOffsets[server] * 36000000000LL;
        if (utcTicks < 0) return;
        ticks.QuadPart = static_cast<ULONGLONG>(utcTicks);
        time = {ticks.LowPart, ticks.HighPart};
        SYSTEMTIME utc{};
        if (!FileTimeToSystemTime(&time, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &date)) return;
        std::wstring out;
        for (const auto& d : GiDomainsToday(date)) {
            out += d.domain + L" · " + d.material + L"\r\n";
            for (const auto& user : d.users) out += user + L"   ";
            out += L"\r\n\r\n";
        }
        Print(w, out.empty() ? TT("gi.no_domains", L"Không có dữ liệu bí cảnh.", L"No domain data.") : out);
    } else if (Tab(w) == 4) {
        auto split = [&](int id) {
            std::vector<std::wstring> values;
            auto s = Value(GetDlgItem(w.hwnd, id));
            for (size_t start = s.find_first_not_of(L" ,"); start != std::wstring::npos;) {
                auto end = s.find_first_of(L" ,", start);
                values.push_back(s.substr(start, end - start));
                start = s.find_first_not_of(L" ,", end);
            }
            return values;
        };
        auto subs = split(Subs), targets = split(Targets);
        double level, score, threshold;
        if (subs.size() < 3 || subs.size() > 4 || targets.empty() ||
            std::set<std::wstring>(subs.begin(), subs.end()).size() != subs.size() ||
            !Number(w, Level, level) || level < 0 || level > 20 || std::floor(level) != level ||
            !Number(w, Score, score) || score < 0 || !Number(w, Threshold, threshold) || threshold < 0) {
            invalid(); return;
        }
        double p = GiArtifactChance(subs, static_cast<int>(level), Value(GetDlgItem(w.hwnd, MainStat)), targets, score, threshold);
        wchar_t text[64];
        swprintf_s(text, L"%.2f%%", p * 100.0);
        Print(w, text);
    }
}

void BuildTab(Window& w) {
    w.filling = true;
    for (HWND h : w.fields) DestroyWindow(h);
    w.fields.clear();
    w.filling = false;
    SetWindowTextW(w.status, L"");
    switch (Tab(w)) {
    case 0: {
        auto group = Combo(w, Group, 24, 83, 220);
        AddChoice(group, TT("gi.all_groups", L"Tất cả nhóm", L"All groups"));
        std::set<std::wstring> categories;
        for (const auto& a : GiAchievements()) categories.insert(a.category);
        for (const auto& c : categories) AddChoice(group, c);
        Select(w, Group, 0);
        auto query = Edit(w, Query, L"", 254, 83, 404);
        SendMessageW(query, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(TT("gi.query", L"Tìm thành tựu", L"Find achievements")));
        auto lv = Field(w, CreateListView(w.hwnd, Results, true), 24, 119, 634, 283);
        const wchar_t* labels[] = {TT("gi.achievement_name", L"Thành tựu", L"Achievement"), TT("gi.description", L"Mô tả", L"Description")};
        for (int i = 0; i < 2; ++i) {
            LVCOLUMNW c{};
            c.mask = LVCF_TEXT | LVCF_WIDTH;
            c.pszText = const_cast<wchar_t*>(labels[i]);
            c.cx = S(i ? 380 : 245);
            ListView_InsertColumn(lv, i, &c);
        }
        Achievements(w);
        break;
    }
    case 1: {
        auto kind = Combo(w, Kind, 24, 83, 140);
        AddChoice(kind, TT("gi.character", L"Nhân vật", L"Character"));
        AddChoice(kind, TT("gi.weapon", L"Vũ khí", L"Weapon"));
        Select(w, Kind, 0);
        Combo(w, Subject, 175, 83, 483);
        Label(w, TT("gi.levels", L"Cấp từ / đến", L"Level from / to"), 24, 123, 120);
        Edit(w, From, L"1", 150, 123, 55); Edit(w, To, L"90", 214, 123, 55);
        Button(w, FromAsc, TT("gi.from_asc", L"Đã đột phá (từ)", L"Ascended (from)"), 281, 117, 170, RowKind::Toggle);
        Button(w, ToAsc, TT("gi.to_asc", L"Đã đột phá (đến)", L"Ascended (to)"), 460, 117, 198, RowKind::Toggle);
        Label(w, TT("gi.talents", L"Ba thiên phú (từ-đến)", L"Three talents (from-to)"), 24, 167, 180);
        Edit(w, Talent, L"1-1 1-1 1-1", 205, 167, 230);
        Button(w, Run, TT("gi.calculate", L"Tính", L"Calculate"), 449, 166, 209);
        Output(w, 205);
        Subjects(w);
        break;
    }
    case 2: {
        Field(w, CreateWindowExW(0, DATETIMEPICK_CLASSW, L"", WS_CHILD | WS_TABSTOP | DTS_SHORTDATEFORMAT,
            0, 0, 0, 0, w.hwnd, reinterpret_cast<HMENU>(Date), GetModuleHandleW(nullptr), nullptr), 24, 83, 200, 28);
        const wchar_t* servers[] = {L"Asia", L"America", L"Europe"};
        const int server = (std::max)(0, (std::min)(2, Cfg().giServer));
        Label(w, servers[server], 242, 83, 110);
        Button(w, Run, TT("gi.show_day", L"Xem lịch", L"Show schedule"), 372, 83, 286);
        Output(w, 123);
        Calculate(w);
        break;
    }
    case 3: {
        auto tier = Combo(w, Tier, 24, 83, 75);
        for (const wchar_t* key : {L"S",L"A",L"B",L"C",L"D"}) AddChoice(tier, key);
        Select(w, Tier, 0);
        auto member = Combo(w, Member, 109, 83, 283);
        for (const auto& c : GiCharacters()) AddChoice(member, c.name);
        Select(w, Member, 0);
        Button(w, Add, TT("gi.add", L"Thêm / chuyển", L"Add / move"), 403, 83, 128);
        Button(w, Remove, TT("gi.remove", L"Bỏ", L"Remove"), 541, 83, 117);
        Output(w, 123);
        TierMembers(w);
        break;
    }
    case 4:
        Label(w, TT("gi.subs", L"Dòng phụ (3–4 mã)", L"Substats (3–4 keys)"), 24, 83, 180);
        Edit(w, Subs, L"CR CD ATK_P", 205, 83, 453);
        Label(w, TT("gi.main_stat", L"Dòng chính", L"Main stat"), 24, 117, 180);
        Edit(w, MainStat, L"HP", 205, 117, 453);
        Label(w, TT("gi.target_stats", L"Dòng mục tiêu", L"Target stats"), 24, 151, 180);
        Edit(w, Targets, L"CR CD", 205, 151, 453);
        Label(w, TT("gi.score", L"Cấp / điểm / ngưỡng", L"Level / score / threshold"), 24, 185, 180);
        Edit(w, Level, L"0", 205, 185, 65); Edit(w, Score, L"2", 279, 185, 65); Edit(w, Threshold, L"5", 353, 185, 65);
        Button(w, Run, TT("gi.art_calc", L"Tính xác suất", L"Calculate chance"), 435, 184, 223);
        Output(w, 225);
        break;
    }
}

LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* w = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        w = new Window{};
        w->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(w));
        w->tabs = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            S(16), S(12), S(655), S(48), hwnd, reinterpret_cast<HMENU>(Tabs), GetModuleHandleW(nullptr), nullptr);
        SetFont(w->tabs, Th().font);
        const wchar_t* labels[] = {TT("gi.ach", L"Thành tựu", L"Achievements"), TT("gi.materials", L"Nguyên liệu", L"Materials"),
            TT("gi.domains", L"Lịch bí cảnh", L"Domains"), TT("gi.tiers", L"Xếp hạng", L"Tier list"),
            TT("gi.artifacts", L"Thánh di vật", L"Artifacts")};
        for (int i = 0; i < 5; ++i) {
            TCITEMW item{};
            item.mask = TCIF_TEXT;
            item.pszText = const_cast<wchar_t*>(labels[i]);
            TabCtrl_InsertItem(w->tabs, i, &item);
        }
        EnableWindow(w->tabs, FALSE);
        w->progress = CreateWindowExW(0, RoundProgressClass(), L"", WS_CHILD | WS_VISIBLE | PBS_MARQUEE,
            S(24), S(100), S(634), S(14), hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
        SendMessageW(w->progress, PBM_SETMARQUEE, TRUE, 30);
        w->status = CreateLabel(hwnd, 0, TT("gi.loading", L"Đang tải dữ liệu…", L"Loading data…"));
        MoveWindow(w->status, S(24), S(413), S(634), S(22), TRUE);
        w->credit = CreateLabel(hwnd, 0, TT("gi.credit", L"Dữ liệu: tokafew420/genshin-impact-tools (MIT)", L"Data: tokafew420/genshin-impact-tools (MIT)"));
        MoveWindow(w->credit, S(24), S(440), S(634), S(22), TRUE);
        ShowWindow(w->status, SW_SHOW);
        ShowWindow(w->credit, SW_SHOW);
        if (!pendingLoad || (pendingLoad->done && !pendingLoad->ok)) {
            pendingLoad = std::make_shared<Load>();
            pendingLoad->target = hwnd;
            std::thread([load = pendingLoad] {
                load->ok = GiToolsRefresh(false, load->err);
                load->done = true;
                if (HWND target = load->target) PostMessageW(target, kLoaded, 0, 0);
            }).detach();
        }
        w->load = pendingLoad;
        w->load->target = hwnd;
        if (w->load->done) PostMessageW(hwnd, kLoaded, 0, 0);
        return 0;
    }
    case kLoaded:
        if (w && w->load && w->load->done && !w->ready) {
            SendMessageW(w->progress, PBM_SETMARQUEE, FALSE, 0);
            ShowWindow(w->progress, SW_HIDE);
            if (w->load->ok) {
                w->ready = true;
                w->tiers = GiLoadTierList();
                EnableWindow(w->tabs, TRUE);
                BuildTab(*w);
            } else SetWindowTextW(w->status, w->load->err.empty() ?
                TT("gi.load_fail", L"Không tải được dữ liệu.", L"Unable to load data.") : w->load->err.c_str());
        }
        return 0;
    case WM_NOTIFY:
        if (w && !w->filling && w->ready) {
            const auto* n = reinterpret_cast<NMHDR*>(lp);
            if (n->idFrom == Tabs && n->code == TCN_SELCHANGE) BuildTab(*w);
            if (Tab(*w) == 2 && n->idFrom == Date && n->code == DTN_DATETIMECHANGE) Calculate(*w);
            if (Tab(*w) == 0 && n->idFrom == Results && n->code == LVN_ITEMCHANGED) {
                const auto* diff = reinterpret_cast<NMLISTVIEW*>(lp);
                const auto state = (diff->uNewState & LVIS_STATEIMAGEMASK) >> 12;
                if (diff->iItem >= 0 && diff->iItem < static_cast<int>(w->visible.size()) &&
                    state && ((diff->uOldState ^ diff->uNewState) & LVIS_STATEIMAGEMASK)) {
                    GiSetAchievementDone(w->visible[diff->iItem]->id, state == 2);
                    PostMessageW(hwnd, WM_COMMAND, MAKEWPARAM(Query, EN_CHANGE), 0);
                }
            }
        }
        return 0;
    case WM_COMMAND:
        if (w && !w->filling && w->ready) {
            switch (LOWORD(wp)) {
            case Query: if (Tab(*w) == 0 && HIWORD(wp) == EN_CHANGE && GetDlgItem(hwnd, Results)) Achievements(*w); break;
            case Group: if (HIWORD(wp) == CBN_SELCHANGE) Achievements(*w); break;
            case Kind: if (HIWORD(wp) == CBN_SELCHANGE) Subjects(*w); break;
            case Run: Calculate(*w); break;
            case Add: case Remove: ChangeTier(*w, LOWORD(wp) == Add); break;
            }
        }
        return 0;
    case WM_YOMI_THEME:
        if (w) {
            SetFont(w->tabs, Th().font);
            SetFont(w->status, Th().font);
            SetFont(w->credit, Th().font);
            for (HWND field : w->fields) SetFont(field, Th().font);
            if (w->ready && Tab(*w) == 0) ThemeListView(GetDlgItem(hwnd, Results));
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        }
        return 0;
    case WM_ERASEBKGND: {
        RECT r{}; GetClientRect(hwnd, &r);
        FillRect(reinterpret_cast<HDC>(wp), &r, Th().panelBrush);
        return TRUE;
    }
    case WM_DRAWITEM: if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lp))) return TRUE; break;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_NCDESTROY:
        if (w && w->load) w->load->target = nullptr;
        if (instance == hwnd) instance = nullptr;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        delete w;
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace

void ShowGenshinTools(HWND owner) {
    if (instance) { ShowWindow(instance, SW_RESTORE); SetForegroundWindow(instance); return; }
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_DATE_CLASSES | ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&controls);
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = Proc;
    wc.lpszClassName = kClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    RECT size{0, 0, S(686), S(477)};
    AdjustWindowRectEx(&size, style, FALSE, WS_EX_CONTROLPARENT);
    instance = CreateWindowExW(WS_EX_CONTROLPARENT, kClass, TT("gi.tools", L"Công cụ Genshin", L"Genshin tools"),
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        size.right - size.left, size.bottom - size.top, owner, nullptr, wc.hInstance, nullptr);
}
} // namespace yomi
