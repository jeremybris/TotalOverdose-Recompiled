#include "app/app.h"
#include "app/panel.h"
#include "core/log.h"
#include "gpu/shaders.h"

void TodPadInput(int port, input::Pad& pad);  // pad_input.cpp: keyboard and scripted pad
extern bool g_skip_intro, g_gun_vibration;     // src/game/hooks.cpp
extern bool g_cheat_loco, g_cheat_weapons, g_cheat_rewinds, g_cheat_health;  // src/game/cheats.cpp

static void DisplayRows() {
    static const char* const kNames[] = {"AUTOMATIC", "ON", "OFF"};
    if (int step = app::panel::OptionRow("WIDESCREEN", kNames[app::g_widescreen < 3 ? app::g_widescreen : 0])) {
        app::g_widescreen = uint32_t(app::panel::Wrap(int(app::g_widescreen), step, 3));
        app::Save();
    }
    if (app::panel::OptionRow("SKIP INTRO VIDEOS", g_skip_intro ? "ON" : "OFF")) {
        g_skip_intro = !g_skip_intro;
        app::Save();
    }
}

static void GraphicsRows() {
    if (app::panel::OptionRow("SOFT FOCUS", gpu::g_soft_focus ? "ON" : "OFF")) {
        gpu::g_soft_focus = !gpu::g_soft_focus;
        app::Save();
    }
    if (app::panel::OptionRow("SOFT SMOKE", gpu::g_soft_smoke ? "ON" : "OFF")) {
        gpu::g_soft_smoke = !gpu::g_soft_smoke;
        app::Save();
    }
}

static void GeneralRows() {
    if (app::panel::OptionRow("GUN VIBRATION", g_gun_vibration ? "ON" : "OFF")) {
        g_gun_vibration = !g_gun_vibration;
        app::Save();
    }
}

static void CheatRows() {
    static const struct {
        const char* label;
        bool* on;
    } kCheats[] = {{"ALL LOCO MOVES", &g_cheat_loco}, {"ALL WEAPONS", &g_cheat_weapons},
                   {"MAX REWINDING", &g_cheat_rewinds}, {"RESTORE HEALTH", &g_cheat_health}};
    app::panel::Section("CHEATS");  // recomp_menu.cpp goes by this name
    for (const auto& cheat : kCheats) {
        if (!app::panel::OptionRow(cheat.label, *cheat.on ? "ON" : "OFF")) continue;
        *cheat.on = !*cheat.on;
        LOGR("cheat %s: %s", cheat.label, *cheat.on ? "on" : "off");
        app::Save();
    }
}

void CheatsOff() { g_cheat_loco = g_cheat_weapons = g_cheat_rewinds = g_cheat_health = false; }

static void Init() {
    app::panel::AddRows({"RESOLUTION", DisplayRows, [] { app::g_widescreen = 0; g_skip_intro = true; }});
    app::panel::AddRows({"ANISOTROPIC FILTERING", GraphicsRows, [] { gpu::g_soft_focus = gpu::g_soft_smoke = false; }});
    app::panel::AddRows({"AUDIO MODE", GeneralRows, [] { g_gun_vibration = true; }});
    app::panel::AddRows({"DUMP FORMAT", CheatRows, CheatsOff});
}

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"Total Overdose",           // window and splash
    .short_title = L"Total Overdose",     // message boxes
    .name = L"TotalOverdose",             // window classes, crash dumps, handover event
    .log = "totaloverdose",               // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "TotalOverdose"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"widescreen", nullptr, &app::g_widescreen}, {"skip_intro", &g_skip_intro}, {"soft_focus", &gpu::g_soft_focus}, {"soft_smoke", &gpu::g_soft_smoke}, {"gun_vibration", &g_gun_vibration}, {"cheat_loco", &g_cheat_loco}, {"cheat_weapons", &g_cheat_weapons}, {"cheat_rewinds", &g_cheat_rewinds}, {"cheat_health", &g_cheat_health}},  // kept in the settings file
    .load = nullptr,
    .save = nullptr,
    .init = Init,
    .loaded = nullptr,
    .window = nullptr,
    .message = app::panel::Message,       // window messages first; true takes one
    .ui = app::panel::Draw,               // ImGui drawing each frame, the settings panel on F10
    .pad = TodPadInput,                   // keyboard as port 0, scripted pad
    .rumble = nullptr,
    .title_frame_rate = false,            // MAX FRAME RATE: the game goes by measured time (hooks.cpp), not frames
    .top_fps_cap = 144,                   // tested up to here: its clock counts whole milliseconds
};
