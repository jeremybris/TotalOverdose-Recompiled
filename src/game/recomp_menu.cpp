// RECOMP and CHEATS in the game's own Options menu: a third and a fourth row behind SETTINGS and SOUND, and a page each
// with the settings of the F10 panel. The page is the game's Settings page (its rows, value column, arrows, title and buttons) with other texts: the
// rows show one section of the settings at a time, the first row, PAGE, goes through the sections. The main menu and the
// pause menu are the same script, HUD_menues, so one page serves both.
#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "app/panel.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "app/app.h"
#include "xdk/hle.h"

void CheatsOff();  // game_info.cpp
extern bool g_cheat_loco, g_cheat_weapons, g_cheat_rewinds, g_cheat_health;  // cheats.cpp

namespace {

using kernel::CallGuest;
using kernel::G;
using kernel::R32;
using kernel::W32;

// ---- The game's scripts ----------------------------------------------------------------------------------------------
constexpr uint32_t kCurrentNode = 0x55BD74;  // the script node that runs
constexpr uint32_t kHud = 0x55BBA8, kGlobal = 0x55BBA4;
constexpr uint32_t kListOps = 0x55BEC0;  // the operations on lists of nodes
constexpr uint32_t kData = 0x18;         // of a node: its script's variables
constexpr uint32_t kThreadLeaving = 0x3C;  // of a script's thread: it changes state, and its functions return at once

// variables of HUD_menues
constexpr uint32_t kSettingsMenu = 0x7C;  // the script with the frame and the title
constexpr uint32_t kArrows = 0x8C;        // left, its shadow, right, its shadow
constexpr uint32_t kRowLabels = 0xAC, kRowOptions = 0xB0, kRowValues = 0xB8;  // lists of nodes
constexpr uint32_t kRowCount = 0xC0, kRowsShown = 0xC4, kSelected = 0xC8, kScroll = 0xCC, kScrolls = 0xD4;
constexpr uint32_t kList = 0x174, kListSelected = 0x178, kListCount = 0x244, kListY = 0x30C;  // the menu of plain rows
constexpr uint32_t kDirection = 0x17C, kInOptions = 0x278, kInPage = 0x27C, kQuestion = 0x28C;
constexpr uint32_t kTitle = 0x9C, kTitleShadow = 0xA0;  // variables of the settings menu's script

// a row of the plain menu: option name, text field, its background, action
constexpr uint32_t kRecordText = 4, kRecordAction = 12;
constexpr uint32_t kActionSettings = 7, kActionRecomp = 0x5243, kActionCheats = 0x4348;  // the game's go up to 0x0F

uint32_t Items(uint32_t list) { return R32(R32(list + 4) + 4); }
uint32_t Item(uint32_t list, uint32_t i) { return R32(Items(list) + i * 4); }
uint32_t Count(uint32_t list) { return R32(list + 8); }

uint32_t Scratch() {
    static const uint32_t at = mem::AllocSystem(64);
    return at;
}

uint32_t CallThis(X86Context& ctx, uint32_t fn, uint32_t self, std::initializer_list<uint32_t> args) {
    ctx.ecx = self;
    return CallGuest(ctx, fn, args);
}

// 0x1E4CF0 and 0x1E4D20, functions of the HUD's script: show or hide a node
void Show(X86Context& ctx, uint32_t thread, uint32_t node, bool shown) {
    if (!node || R32(thread + kThreadLeaving)) return;
    const uint32_t before = R32(kCurrentNode);
    W32(kCurrentNode, R32(kHud));
    W32(Scratch(), node);
    CallGuest(ctx, shown ? 0x1E4CF0 : 0x1E4D20, {thread, Scratch()});
    W32(kCurrentNode, before);
}

struct Point {
    float x, y, z;
};

Point Position(X86Context& ctx, uint32_t node) {
    const uint32_t at = CallThis(ctx, 0x63810, node, {Scratch() + 32});
    return {G<float>(at), G<float>(at + 4), G<float>(at + 8)};
}

void Place(X86Context& ctx, uint32_t node, const Point& p) {
    const uint32_t at = Scratch() + 32;
    G<float>(at) = p.x;
    G<float>(at + 4) = p.y;
    G<float>(at + 8) = p.z;
    G<float>(at + 12) = 0;
    CallThis(ctx, 0x409FF0, node, {at});
}

// A text field shows a string of its own, when it has one, before the one its number stands for. 0x2427E0, which sets the
// number, frees it
void SetText(X86Context& ctx, uint32_t field, const std::string& text) {
    constexpr uint32_t kOwn = 0xB4, kFlags = 0x14, kParent = 0x30;
    std::string s;
    for (char c : text)
        if (c != '%') s += c;  // the game's sign for a part to fill in, and not in its font
    const uint32_t old = R32(field + kOwn);
    if (old) {
        const char16_t* at = static_cast<const char16_t*>(kernel::HostPtr(old));
        size_t n = 0;
        while (n < s.size() && at[n] == uint8_t(s[n])) n++;
        if (n == s.size() && !at[n]) return;
        W32(field + kOwn, 0);
        CallGuest(ctx, 0x5A420, {old});
    }
    const uint32_t own = CallGuest(ctx, 0x5A7C0, {0, uint32_t(s.size() + 1) * 2});
    if (!own) return;
    for (size_t i = 0; i < s.size(); i++) kernel::W16(own + uint32_t(i) * 2, uint8_t(s[i]));
    kernel::W16(own + uint32_t(s.size()) * 2, 0);
    W32(field + kOwn, own);
    G<uint8_t>(field + kFlags) |= 8;  // drawn again
    if (const uint32_t parent = R32(field + kParent)) CallThis(ctx, 0x41E1C0, parent, {});
}

// ---- The page --------------------------------------------------------------------------------------------------------
// a value longer than its column would go on in the row below
std::string Fitted(const app::panel::MenuRow& row) {
    std::string v = row.value;
    if (row.label == "RENDER RESOLUTION") {  // "100% (1280x720)"
        const size_t from = v.find('('), to = v.find(')');
        if (from != std::string::npos && to != std::string::npos) return v.substr(from + 1, to - from - 1);
    }
    if (const size_t at = v.find(" (PRIMARY)"); at != std::string::npos) v.erase(at);
    if (const size_t at = v.find("CONTROLLER"); at != std::string::npos) v.replace(at, 10, "PAD");
    return v;
}

struct Page {
    bool open = false;
    bool cheats = false;  // the page of the cheats: that one section, without the row PAGE
    std::vector<app::panel::MenuRow> rows;  // of the section shown
    std::vector<std::string> sections;
    uint32_t section = 0;
    uint32_t age = 0;

    uint32_t First() const { return cheats ? 0 : 1; }  // the row of rows[0]
    uint32_t Count() const { return uint32_t(rows.size()) + First(); }

    void Read(uint32_t most) {
        age = 0;
        const auto all = app::panel::SettingsRows();
        sections.clear();
        // a section with more rows than fit goes on on a page of its own
        std::vector<std::vector<app::panel::MenuRow>> pages;
        for (const auto& r : all) {
            // PLAYER 1 to 4 stay on F10, which listens to every controller. The game listens to one player: a step here
            // could take the controller it is made with out of the menu
            if (r.section == "INPUT DEVICES" || (r.section == "CHEATS") != cheats) continue;
            if (sections.empty() || sections.back() != r.section || pages.back().size() + First() >= most) {
                sections.push_back(r.section);
                pages.emplace_back();
            }
            pages.back().push_back(r);
        }
        if (section >= pages.size()) section = 0;
        rows = pages.empty() ? std::vector<app::panel::MenuRow>{} : pages[section];
    }

    std::string Label(uint32_t row) const {
        if (row < First()) return "PAGE";
        return rows[row - First()].label;
    }

    std::string Value(uint32_t row) const {
        if (row >= First()) return Fitted(rows[row - First()]);
        return sections.empty() ? "" : sections[section] + " " + std::to_string(section + 1) + "/" + std::to_string(sections.size());
    }

    bool Steps(uint32_t row) const { return row < First() || (row < Count() && !rows[row - First()].fixed); }

    void Step(uint32_t row, int step, uint32_t most) {
        if (row < First()) section = uint32_t(app::panel::Wrap(int(section), step, int(std::max<size_t>(sections.size(), 1))));
        else app::panel::StepSettingsRow(rows[row - First()].label, step);
        Read(most);
    }
} g_page;

bool PageShown(uint32_t data) { return g_page.open && R32(data + kInOptions) && R32(data + kInPage); }

uint32_t MostRows(uint32_t data) { return std::min({R32(data + kRowsShown), Count(R32(data + kRowLabels)), Count(R32(data + kRowValues))}); }

// the game goes by the number of its own options: as many as the page has rows, and no scrolling
void SetCount(X86Context& ctx, uint32_t data) {
    const uint32_t options = R32(data + kRowOptions), n = g_page.Count();
    while (Count(options) && Count(options) < n) {
        const uint32_t before = Count(options), ops = R32(kListOps), at = Scratch() + 16;
        W32(at, Item(options, 0));
        W32(at + 4, options);
        CallThis(ctx, R32(R32(ops) + 0x44), ops, {9, at});  // append
        if (Count(options) == before) break;
    }
    W32(data + kRowCount, n);
    W32(data + kScroll, 0);
    W32(data + kScrolls, 0);
    if (R32(data + kSelected) >= n) W32(data + kSelected, n - 1);
}

void Fill(X86Context& ctx, uint32_t thread, uint32_t data) {
    const uint32_t labels = R32(data + kRowLabels), values = R32(data + kRowValues), n = g_page.Count();
    for (uint32_t i = 0; i < Count(labels); i++) {
        if (i < n) SetText(ctx, Item(labels, i), g_page.Label(i));
        Show(ctx, thread, Item(labels, i), i < n);
    }
    for (uint32_t i = 0; i < Count(values); i++) SetText(ctx, Item(values, i), i < n ? g_page.Value(i) : "");
    // the game hides an arrow at the end of an option's values; these go around. It put the right one behind its own value
    const uint32_t selected = R32(data + kSelected), arrows = data + kArrows;
    if (selected < Count(values)) {
        const uint32_t value = Item(values, selected);
        const float x = Position(ctx, value).x + float(int32_t(CallThis(ctx, 0x46D710, value, {})));
        const float y = Position(ctx, R32(arrows)).y;
        Place(ctx, R32(arrows + 8), {x, y, 0});
        Place(ctx, R32(arrows + 12), {x + 2, y + 2, 1});
    }
    for (uint32_t i = 0; i < 4; i++) Show(ctx, thread, R32(arrows + i * 4), g_page.Steps(selected));
    const uint32_t menu = R32(R32(data + kSettingsMenu) + kData);
    for (uint32_t title : {kTitle, kTitleShadow})
        if (const uint32_t field = R32(menu + title)) SetText(ctx, field, g_page.cheats ? "CHEATS" : "RECOMP");
}

// 0x271610 colours the rows, places the cursor and goes on to the values
void Refresh(X86Context& ctx, uint32_t thread, uint32_t node) {
    W32(kCurrentNode, node);
    CallGuest(ctx, 0x271610, {thread, 0});
}

void PlayMove(X86Context& ctx) {
    const uint32_t sounds = R32(R32(R32(R32(R32(kGlobal) + kData) + 0x250) + kData) + 0x3C), at = Scratch() + 32;
    W32(at, 0x5A);
    G<float>(at + 4) = 1.0f;
    CallThis(ctx, 0x3E9CF0, sounds, {uint32_t(-0x13), at});
}

void AddListRow(X86Context& ctx, uint32_t thread, uint32_t data, uint32_t row, const char* text, uint32_t action) {
    const uint32_t list = R32(data + kList), ys = R32(data + kListY);
    if (Count(list) <= row || Count(ys) <= row || R32(data + kListCount) != row) return;
    const uint32_t record = Item(list, row), field = R32(record + kRecordText);
    // below the row above, as the game places its own
    Point p = Position(ctx, R32(Item(list, row - 1) + kRecordText));
    p.y = G<float>(Items(ys) + row * 4);
    Place(ctx, field, p);
    CallThis(ctx, 0x2427E0, field, {0});
    SetText(ctx, field, text);
    W32(record + kRecordAction, action);
    W32(data + kListCount, row + 1);
    Show(ctx, thread, field, true);
}

}  // namespace

// Fills the list of Options (in kInOptions) and another one, and shows it
X86_EXTERN_FUNC(__imp__sub_0026E3D0);
X86_FUNC(sub_0026E3D0) {
    const uint32_t thread = R32(ctx.esp + 4), node = R32(kCurrentNode), data = R32(node + kData);
    __imp__sub_0026E3D0(ctx, base);
    if (!R32(data + kInOptions) || R32(thread + kThreadLeaving)) return;
    AddListRow(ctx, thread, data, 2, "RECOMP", kActionRecomp);
    AddListRow(ctx, thread, data, 3, "CHEATS", kActionCheats);
}

// A, left and right in the menus
X86_EXTERN_FUNC(__imp__sub_002759E0);
X86_FUNC(sub_002759E0) {
    const uint32_t thread = R32(ctx.esp + 4), node = R32(kCurrentNode), data = R32(node + kData);
    if (R32(data + kQuestion) || !R32(data + kInOptions)) return __imp__sub_002759E0(ctx, base);
    if (!R32(data + kInPage)) {
        const uint32_t record = Item(R32(data + kList), R32(data + kListSelected));
        const uint32_t action = R32(record + kRecordAction);
        g_page.open = action == kActionRecomp || action == kActionCheats;
        if (!g_page.open) return __imp__sub_002759E0(ctx, base);
        g_page.cheats = action == kActionCheats;
        g_page.section = 0;
        g_page.Read(MostRows(data));
        // opened as the Settings page
        W32(record + kRecordAction, kActionSettings);
        __imp__sub_002759E0(ctx, base);
        W32(record + kRecordAction, action);
        g_page.open = R32(data + kInPage) != 0;
        if (g_page.open && !R32(thread + kThreadLeaving)) Fill(ctx, thread, data);  // the title came last
        LOGI("%s page %s", g_page.cheats ? "cheats" : "recomp", g_page.open ? "opened" : "not opened");
        return;
    }
    if (!g_page.open) return __imp__sub_002759E0(ctx, base);
    constexpr uint32_t kLeft = 2, kRight = 3, kHandled = 0x496;
    const uint32_t direction = R32(data + kDirection);
    if (direction == kLeft || direction == kRight) {
        const uint32_t row = R32(data + kSelected);
        if (g_page.Steps(row)) {
            g_page.Step(row, direction == kRight ? 1 : -1, MostRows(data));
            PlayMove(ctx);
            Refresh(ctx, thread, node);
        }
    }
    if (!R32(thread + kThreadLeaving)) CallThis(ctx, 0x3EA2B0, node, {kHandled, 0});
    kernel::Return(ctx, 0, 0);
}

X86_EXTERN_FUNC(__imp__sub_00271610);
X86_FUNC(sub_00271610) {
    const uint32_t data = R32(R32(kCurrentNode) + kData);
    if (PageShown(data)) SetCount(ctx, data);
    __imp__sub_00271610(ctx, base);
}

// Writes the values of the page's rows, after it cleared all of them, and places the arrows
X86_EXTERN_FUNC(__imp__sub_00268B20);
X86_FUNC(sub_00268B20) {
    const uint32_t thread = R32(ctx.esp + 4), data = R32(R32(kCurrentNode) + kData);
    __imp__sub_00268B20(ctx, base);
    if (PageShown(data) && !R32(thread + kThreadLeaving)) Fill(ctx, thread, data);
}

// Y on the Settings page: its options back to their defaults
X86_EXTERN_FUNC(__imp__sub_00270FB0);
X86_FUNC(sub_00270FB0) {
    const uint32_t thread = R32(ctx.esp + 4), node = R32(kCurrentNode), data = R32(node + kData);
    if (!PageShown(data)) return __imp__sub_00270FB0(ctx, base);
    LOGI("%s page: defaults", g_page.cheats ? "cheats" : "recomp");
    if (g_page.cheats) {
        CheatsOff();
        app::Save();
    } else {
        // the cheats have a page of their own
        bool* const cheats[] = {&g_cheat_loco, &g_cheat_weapons, &g_cheat_rewinds, &g_cheat_health};
        bool on[4];
        for (int i = 0; i < 4; i++) on[i] = *cheats[i];
        app::panel::RestoreSettings();
        for (int i = 0; i < 4; i++) *cheats[i] = on[i];
        app::Save();
    }
    g_page.Read(MostRows(data));
    Refresh(ctx, thread, node);
    kernel::Return(ctx, 0, 0);
}

// The menus' state, each frame: the panel on F10 changes the same settings
X86_EXTERN_FUNC(__imp__sub_00277E90);
X86_FUNC(sub_00277E90) {
    const uint32_t thread = R32(ctx.esp + 4), node = R32(R32(thread + 0x40)), data = R32(node + kData);
    if (PageShown(data) && !R32(thread + kThreadLeaving) && ++g_page.age >= 30) {
        const uint32_t before = R32(kCurrentNode);
        g_page.Read(MostRows(data));
        Refresh(ctx, thread, node);
        W32(kCurrentNode, before);
    }
    __imp__sub_00277E90(ctx, base);
}
