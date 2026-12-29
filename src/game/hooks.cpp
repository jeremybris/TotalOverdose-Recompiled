// Hooks for Total Overdose's default.xbe. A strong X86_FUNC definition replaces the recompiled function at that address.
#include "app/app.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "xdk/hle.h"

// ---- Widescreen ------------------------------------------------------------------------------------------------------
// The game draws 16:9 by itself. 0x47F50 creates the device and keeps the console's setting (XGetVideoFlags) as a byte
// of the renderer, which 0x25EA0 and the cameras read each frame: written here, the port's setting changes it live.
constexpr uint32_t kRenderer = 0x559F20;  // pointer to it
constexpr uint32_t kRendererWide = 0x4358;

void TodFrame() {  // the game's thread, as it reads the first controller
    const uint32_t renderer = kernel::R32(kRenderer);
    if (!renderer) return;
    uint8_t& wide = *static_cast<uint8_t*>(kernel::HostPtr(renderer + kRendererWide));
    const uint8_t want = app::Widescreen();
    if (wide != want) LOGI("widescreen %s", want ? "on" : "off");
    wide = want;
}

// ---- Intro videos ----------------------------------------------------------------------------------------------------
// The script IntroMain goes from one state to the next with 0x6BCD0 (this = its thread; from, to, node, argument): the
// language check, the publisher's, the developer's and the game's videos, then the title screen. Skipping them turns the
// first of these moves into the last one, with the same arguments; no video has been started by then. The title screen
// finds all it uses by itself. The video it shows when left alone and the story's scenes are other states.
constexpr uint32_t kLanguageCheck = 0x2BD020, kFirstVideo = 0x2BC990, kTitleScreen = 0x2BEBB0;
bool g_skip_intro = true;  // the player's setting

X86_EXTERN_FUNC(__imp__sub_0006BCD0);
X86_FUNC(sub_0006BCD0) {
    if (g_skip_intro && kernel::R32(ctx.esp + 4) == kLanguageCheck && kernel::R32(ctx.esp + 8) == kFirstVideo) {
        LOGI("intro videos skipped");
        *static_cast<uint32_t*>(kernel::HostPtr(ctx.esp + 8)) = kTitleScreen;
    }
    __imp__sub_0006BCD0(ctx, base);
}

// ---- Frame rates above 30 --------------------------------------------------------------------------------------------
// The game measures each frame (0x413B50, whole milliseconds) and moves everything by that time, so its speed holds at
// any rate. Two things count frames instead. At the console's 30 frames a second both are left as they were.
constexpr uint32_t kRealSeconds = 0x55E2B8, kGameSeconds = 0x55E2C0;  // the frame's time, as measured and slowed down

// how much of a console frame this one is, 1 from 30 frames a second down
static float ConsoleFrames() {
    const float seconds = kernel::G<float>(kRealSeconds);
    return seconds < 0.03f ? seconds * 30.0f : 1.0f;
}

// The clock that scripts wait on adds the frame's milliseconds without their fraction. In slow motion, 0.1375 of the
// speed or less, that is little of a long frame and all of a short one: the clock would stand still at 144 frames a
// second. Here it goes on once a console frame's time, by what the console would have added.
// 0x53470 turns a float into an integer, for the clock when it returns to 0x4145BF
void ApplyCheats(X86Context& ctx);  // cheats.cpp
X86_EXTERN_FUNC(__imp__sub_00053470);
X86_FUNC(sub_00053470) {
    const bool clock = kernel::R32(ctx.esp) == 0x4145BF;
    __imp__sub_00053470(ctx, base);
    if (!clock) return;
    ApplyCheats(ctx);
    static float real = 0, game = 0;  // seconds not counted yet
    const float seconds = kernel::G<float>(kGameSeconds);
    if (seconds == 0 || seconds >= kernel::G<float>(kRealSeconds)) {  // paused, or no slow motion
        real = game = 0;
        return;
    }
    if (ConsoleFrames() == 1.0f && real == 0) return;  // as long as the console's, and no short one before it
    real += kernel::G<float>(kRealSeconds);
    game += seconds;
    ctx.eax = 0;
    if (real < 0.0325f) return;  // two frames of 16 and 17 ms are one of the console's
    ctx.eax = uint32_t(game * 1000.0f);
    real = game = 0;
}

// Sounds fade in and out by 0.051 a frame, in the update of each kind of sound
static void Fade(X86Context& ctx, uint8_t* base, void (*update)(X86Context&, uint8_t*)) {
    constexpr uint32_t kFadeStep = 0x520780;  // read by these two alone
    static const float step = kernel::G<float>(kFadeStep);
    kernel::G<float>(kFadeStep) = step * ConsoleFrames();
    update(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_0003A740);
X86_FUNC(sub_0003A740) { Fade(ctx, base, __imp__sub_0003A740); }
X86_EXTERN_FUNC(__imp__sub_0003D6B0);
X86_FUNC(sub_0003D6B0) { Fade(ctx, base, __imp__sub_0003D6B0); }

// ---- Gun vibration ---------------------------------------------------------------------------------------------------
// The game vibrates the controller for the player's two shotguns alone (0x3C4240). With the player's setting on, the
// controller vibrates whenever the ammunition of the player's weapon goes down, with that same request to the game's own
// rumble script, which still goes by the game's own vibration setting; sent twice for one shot, it counts once. All of
// the game's code that takes a bullet away writes it with 0x3EA630. Two functions of the script weapon_effects_ctrl
// cover the shots that cost none: 0x3B9330, a shot's damage by distance, and 0x3BE910, which shows a shot in one of the
// player's special moves.
constexpr uint32_t kRunning = 0x55BD74;  // what the scripts run now, three values: the node is the first
constexpr uint32_t kScriptGlobals = 0x55BBA4, kCommonGlobals = 0x55BBA8;
constexpr uint32_t kNodeData = 0x18, kWeapon = 0x84;                      // the script's weapon
constexpr uint32_t kMasterCtrl = 0x250, kRumbleCtrl = 0x64;               // among the globals, in MASTER_CTRL
constexpr uint32_t kPlayerNode = 0x84;                                    // among the common globals
constexpr uint32_t kAmmo = 0xA70, kOwner = 0x6B6, kWeaponClass = 0x10C3;  // an entity's fields
constexpr uint32_t kRumbleTime = 0x5259C4, kRumblePeriod = 0x527860;      // the shotguns' numbers
constexpr uint32_t kSetRumble = uint32_t(-2), kSmallRumble = 7;           // command_set_rumble and its type
bool g_gun_vibration = true;  // the player's setting

X86_EXTERN_FUNC(__imp__sub_003E9CF0);  // sends an entity a command: this, command, its arguments
X86_EXTERN_FUNC(__imp__sub_003EA610);  // reads an entity's field by its name's number: this, number, where to
X86_EXTERN_FUNC(__imp__sub_003EA630);  // writes one: this, number, where from

// Calls one of the first two from below the game's stack and leaves the registers as they were
static uint32_t CallEntity(X86Context& ctx, uint8_t* base, X86Func* function, uint32_t entity, uint32_t id,
                           const uint32_t (&data)[3]) {
    const X86Context keep = ctx;
    const uint32_t sp = ctx.esp - 0x40, at = sp + 0x20;
    for (uint32_t i = 0; i < 3; i++) kernel::W32(at + i * 4, data[i]);
    kernel::W32(sp + 8, at);
    kernel::W32(sp + 4, id);
    kernel::W32(sp, 0);  // where it would return to
    ctx.esp = sp;
    ctx.ecx = entity;
    function(ctx, base);
    ctx = keep;
    return kernel::R32(at);
}

static uint32_t Global(uint32_t globals, uint32_t offset) {
    const uint32_t node = kernel::R32(globals);
    const uint32_t data = node ? kernel::R32(node + kNodeData) : 0;
    return data ? kernel::R32(data + offset) : 0;
}

static bool IsPlayers(X86Context& ctx, uint8_t* base, uint32_t weapon) {
    const uint32_t player = Global(kCommonGlobals, kPlayerNode);
    return player && CallEntity(ctx, base, __imp__sub_003EA610, weapon, kOwner, {}) == player;
}

// the weapon of the script that runs now, if the player holds it
static uint32_t PlayersWeapon(X86Context& ctx, uint8_t* base) {
    const uint32_t weapon = Global(kRunning, kWeapon);
    return weapon && IsPlayers(ctx, base, weapon) ? weapon : 0;
}

static void VibrateForShot(X86Context& ctx, uint8_t* base) {
    const uint32_t master = Global(kScriptGlobals, kMasterCtrl);
    const uint32_t data = master ? kernel::R32(master + kNodeData) : 0;
    const uint32_t rumble = data ? kernel::R32(data + kRumbleCtrl) : 0;
    if (!rumble) return;
    const uint32_t running[] = {kernel::R32(kRunning), kernel::R32(kRunning + 4), kernel::R32(kRunning + 8)};
    CallEntity(ctx, base, __imp__sub_003E9CF0, rumble, kSetRumble,
               {kSmallRumble, kernel::R32(kRumbleTime), kernel::R32(kRumblePeriod)});
    for (uint32_t i = 0; i < 3; i++) kernel::W32(kRunning + i * 4, running[i]);
}

X86_EXTERN_FUNC(__imp__sub_003B9330);
X86_FUNC(sub_003B9330) {
    const bool stopped = kernel::R32(kernel::R32(ctx.esp + 4) + 0x3C) != 0;  // the script's thread: no shot then
    if (g_gun_vibration && !stopped && PlayersWeapon(ctx, base)) VibrateForShot(ctx, base);
    __imp__sub_003B9330(ctx, base);
}

X86_FUNC(sub_003EA630) {
    bool fewer = false;
    if (g_gun_vibration && kernel::R32(ctx.esp + 4) == kAmmo) {
        const uint32_t weapon = ctx.ecx, left = kernel::R32(kernel::R32(ctx.esp + 8));
        fewer = int32_t(left) < int32_t(CallEntity(ctx, base, __imp__sub_003EA610, weapon, kAmmo, {})) &&
                IsPlayers(ctx, base, weapon);
    }
    __imp__sub_003EA630(ctx, base);
    if (fewer) VibrateForShot(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_003BE910);
X86_FUNC(sub_003BE910) {
    if (g_gun_vibration) {
        if (const uint32_t weapon = PlayersWeapon(ctx, base)) {
            const uint32_t kind = CallEntity(ctx, base, __imp__sub_003EA610, weapon, kWeaponClass, {});
            if (kind >= 1 && kind <= 5) VibrateForShot(ctx, base);  // the guns: it shows no other weapon's shot
        }
    }
    __imp__sub_003BE910(ctx, base);
}
