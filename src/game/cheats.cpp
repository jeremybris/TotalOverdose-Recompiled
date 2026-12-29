// The game's four cheat codes as settings that are on or off. A code typed on the controller ends in 0x2CA1A0, which does
// its work once: no damage, every weapon, or the most of all loco moves or of the rewinds. Here the same is done, through
// the game's own functions, each time it is no longer so, for as long as the cheat is on. Turned off, a cheat takes back
// what it gave: the loco moves and rewinds go back to the number there was, and the weapons the player did not have go,
// the one in hand once the player changes to another.
#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <utility>
#include <vector>

#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "xdk/hle.h"

bool g_cheat_loco = false, g_cheat_weapons = false, g_cheat_rewinds = false, g_cheat_health = false;  // settings

namespace {

using kernel::CallGuest;
using kernel::G;
using kernel::R32;
using kernel::W32;

constexpr uint32_t kRunning = 0x55BD74;  // what the scripts run now, three values
constexpr uint32_t kGlobals = 0x55BBA4, kCommon = 0x55BBA8;
constexpr uint32_t kGameSeconds = 0x55E2C0;  // the frame's time, 0 while the game is paused
constexpr uint32_t kGameClock = 0x55E2CC;    // milliseconds; it goes back in a rewind
constexpr uint32_t kData = 0x18;             // of a node: its script's variables
// each has its step at +0x24 and, among its functions, the operations at +0x44
constexpr uint32_t kNumbers = 0x55C11C, kFlags = 0x55C2F4, kNodes = 0x55BEC0;  // the lists of each kind
constexpr uint32_t kSetItem = 0x0B;

// among the common globals, and of the player
constexpr uint32_t kPlayer = 0x84, kWeaponTypes = 0x16C;
constexpr uint32_t kHealth = 0x58, kInventory = 0x6C, kPowers = 0x8C;
// among the globals
constexpr uint32_t kHud = 0x260, kWeapons = 0x3B8;

constexpr uint32_t kDamage = 0x614, kMostDamage = 0x615, kSlot = 0x1F0, kMagazine = 0xA6F;  // fields by their name's number
constexpr uint32_t kPowersChanged = 0x392, kHealthChanged = 0x3BA;
constexpr uint32_t kGiveWeapon = uint32_t(-15);  // to the inventory: type, how many, 0

// the inventory's variables; its lists: has it (by slot), has two (by slot), rounds left (by type), most, rounds loaded
constexpr uint32_t kLists = 0x14, kStored = 0x1C, kInHand = 0x38, kListsIndex = 2;
constexpr uint32_t kHas = 0, kHasTwo = 4, kRounds = 8, kLoaded = 16;
constexpr uint32_t kPowersIndex = 4;  // the numbers of rewinds and loco moves, then the most of each

constexpr uint32_t kRewind = 1, kLoco[] = {2, 3, 4, 6, 8, 9, 10};  // as in 0x2CA1A0
bool Cheated(uint32_t type) { return type < 32 && type != 10 && (type < 15 || type > 17); }

// What the cheats gave, to be taken back
struct Record {
    uint32_t given = 0;       // weapon types the player has from the cheat alone
    bool kept[11] = {};       // before holds this power's number from before its cheat
    uint32_t before[11] = {};
    bool powers_stored = false;  // the story took the powers away for a while, as it does with the weapons
} g_record;
std::vector<std::pair<uint32_t, Record>> g_earlier;  // the records before each change and its time
bool g_giving = false;

// before each change of g_record. A rewind undoes what the scripts did, so the record has to follow
void Note() {
    if (g_earlier.size() >= 512) g_earlier.erase(g_earlier.begin(), g_earlier.begin() + 256);
    g_earlier.emplace_back(R32(kGameClock), g_record);
}

void FollowRewind() {
    while (!g_earlier.empty() && R32(kGameClock) < g_earlier.back().first) {
        g_record = g_earlier.back().second;
        g_earlier.pop_back();
    }
}

uint32_t Scratch() {
    static const uint32_t at = mem::AllocSystem(32);
    return at;
}

uint32_t Data(uint32_t node) { return node ? R32(node + kData) : 0; }

// for the scripts' functions: the node that runs is the player's inventory (or powers)
bool OfPlayer() {
    constexpr uint32_t kOwner = 0x40;  // of a node
    const uint32_t common = Data(R32(kCommon)), node = R32(kRunning);
    return common && node && R32(common + kPlayer) && R32(node + kOwner) == R32(common + kPlayer);
}

void IsThePlayers(uint32_t type) {
    if (type >= 32 || !(g_record.given >> type & 1)) return;
    Note();
    g_record.given &= ~(1u << type);
}

void CallThis(X86Context& ctx, uint32_t fn, uint32_t self, std::initializer_list<uint32_t> args) {
    ctx.ecx = self;
    CallGuest(ctx, fn, args);
}

uint32_t ByIndex(X86Context& ctx, uint32_t node, uint32_t index) {
    W32(Scratch(), 0);
    CallThis(ctx, 0x3E9D10, node, {index, Scratch()});
    return R32(Scratch());
}

uint32_t Field(X86Context& ctx, uint32_t node, uint32_t name) {
    W32(Scratch(), 0);
    CallThis(ctx, 0x3EA610, node, {name, Scratch()});
    return R32(Scratch());
}

void Tell(X86Context& ctx, uint32_t node, uint32_t event) {
    if (node) CallThis(ctx, 0x3EA2B0, node, {event, 0});
}

uint32_t Length(uint32_t ops, uint32_t list) { return R32(list + 8) / std::max(R32(R32(ops) + 0x24), 1u); }

uint32_t Item(uint32_t ops, uint32_t list, uint32_t i) {
    if (i >= Length(ops, list)) return 0;
    return R32(R32(R32(list + 4) + 4) + i * R32(R32(ops) + 0x24) * 4);
}

// as the scripts do it, which first note the variable that holds the list: a rewind brings back what it was
void SetItem(X86Context& ctx, uint32_t node, uint32_t index, uint32_t ops, uint32_t list, uint32_t i, uint32_t value) {
    if (i >= Length(ops, list) || Item(ops, list, i) == value) return;
    CallThis(ctx, 0x3EB000, node, {index});
    const uint32_t at = Scratch(), self = R32(ops);
    W32(at, i);
    W32(at + 4, value);
    W32(at + 8, list);
    CallThis(ctx, R32(R32(self) + 0x44), self, {kSetItem, at});
}

// true when a number changed
bool Power(X86Context& ctx, uint32_t node, uint32_t i, bool on) {
    const uint32_t lists = ByIndex(ctx, node, kPowersIndex);
    if (!lists) return false;
    const uint32_t list = R32(lists), now = Item(kNumbers, list, i), most = Item(kNumbers, R32(lists + 4), i);
    uint32_t wanted = now;
    if (on != g_record.kept[i]) {
        Note();
        g_record.kept[i] = on;
        if (on) g_record.before[i] = now;
        else wanted = std::min(now, g_record.before[i]);
    }
    if (on) wanted = std::max(now, most);
    SetItem(ctx, node, kPowersIndex, kNumbers, list, i, wanted);
    return wanted != now;
}

void Weapons(X86Context& ctx, uint32_t node, uint32_t types, bool on) {
    const uint32_t data = Data(node), lists = R32(data + kLists), classes = R32(Data(R32(kGlobals)) + kWeapons);
    // the story takes all weapons away for a while and gives them back: they are not the player's then
    if (!lists || !classes || R32(data + kStored) || (!on && !g_record.given)) return;
    const uint32_t in_hand = R32(data + kInHand);
    for (uint32_t type = 0; type < types; type++) {
        const uint32_t weapon = Cheated(type) ? Item(kNodes, classes, type) : 0;
        if (!weapon) continue;
        const uint32_t slot = Field(ctx, weapon, kSlot);
        const bool has = Item(kFlags, R32(lists + kHas), slot) != 0;
        if (!on) {
            if (!(g_record.given >> type & 1) || (has && type == in_hand)) continue;
            SetItem(ctx, node, kListsIndex, kFlags, R32(lists + kHas), slot, 0);
            SetItem(ctx, node, kListsIndex, kFlags, R32(lists + kHasTwo), slot, 0);
            SetItem(ctx, node, kListsIndex, kNumbers, R32(lists + kRounds), type, 0);
            SetItem(ctx, node, kListsIndex, kNumbers, R32(lists + kLoaded), type, 0);
            IsThePlayers(type);
        } else if (!has) {
            const uint32_t at = Scratch();
            W32(at, type);
            W32(at + 4, 1);
            W32(at + 8, 0);
            g_giving = true;
            CallThis(ctx, 0x3E9CF0, node, {kGiveWeapon, at});
            g_giving = false;
            Note();
            g_record.given |= 1u << type;
        } else if (type != in_hand && !Item(kNumbers, R32(lists + kRounds), type) &&
                   !Item(kNumbers, R32(lists + kLoaded), type)) {
            // an empty one gets the magazine a new one comes with
            SetItem(ctx, node, kListsIndex, kNumbers, R32(lists + kRounds), type, Field(ctx, weapon, kMagazine));
        }
    }
}

}  // namespace

// Once a frame, from the game's clock (hooks.cpp)
void ApplyCheats(X86Context& ctx) {
    FollowRewind();
    const bool kept = std::any_of(std::begin(g_record.kept), std::end(g_record.kept), [](bool k) { return k; });
    if (!g_cheat_loco && !g_cheat_weapons && !g_cheat_rewinds && !g_cheat_health && !g_record.given && !kept) return;
    if (G<float>(kGameSeconds) <= 0) return;
    const uint32_t common = Data(R32(kCommon)), globals = Data(R32(kGlobals));
    const uint32_t player = common ? Data(R32(common + kPlayer)) : 0;
    if (!player || !globals) return;

    const X86Context keep = ctx;
    const uint32_t running[] = {R32(kRunning), R32(kRunning + 4), R32(kRunning + 8)};
    const uint32_t hud = Data(R32(globals + kHud));
    const uint32_t shown = hud ? R32(hud + 0x10) : 0;

    if (const uint32_t health = R32(player + kHealth); health && g_cheat_health) {
        W32(Scratch() + 16, Field(ctx, health, kDamage));
        W32(Scratch() + 20, Field(ctx, health, kMostDamage));
        const float damage = G<float>(Scratch() + 16), most = G<float>(Scratch() + 20);
        if (damage > 0 && damage < most) {  // not for a player who is dead
            G<float>(Scratch() + 16) = 0;
            CallThis(ctx, 0x3EA630, health, {kDamage, Scratch() + 16});
            Tell(ctx, shown, kHealthChanged);
        }
    }
    if (const uint32_t powers = R32(player + kPowers); powers && !g_record.powers_stored) {
        bool changed = Power(ctx, powers, kRewind, g_cheat_rewinds);
        for (uint32_t i : kLoco) changed |= Power(ctx, powers, i, g_cheat_loco);
        if (changed && shown) Tell(ctx, ByIndex(ctx, shown, kPowersIndex), kPowersChanged);
    }
    if (const uint32_t inventory = R32(player + kInventory)) Weapons(ctx, inventory, R32(common + kWeaponTypes), g_cheat_weapons);

    for (uint32_t i = 0; i < 3; i++) W32(kRunning + i * 4, running[i]);
    ctx = keep;
}

// ---- What the player gets while a cheat is on is the player's --------------------------------------------------------

// the inventory gets a weapon: this one's arguments begin with its type
X86_EXTERN_FUNC(__imp__sub_001D1C00);
X86_FUNC(sub_001D1C00) {
    if (!g_giving && OfPlayer()) IsThePlayers(R32(R32(ctx.esp + 8)));
    __imp__sub_001D1C00(ctx, base);
}

// one is picked up from the ground
X86_EXTERN_FUNC(__imp__sub_001CFFE0);
X86_FUNC(sub_001CFFE0) {
    constexpr uint32_t kFound = 0x30, kType = 0x14;
    if (OfPlayer()) {
        if (const uint32_t weapon = Data(R32(Data(R32(kRunning)) + kFound))) IsThePlayers(R32(weapon + kType));
    }
    __imp__sub_001CFFE0(ctx, base);
}

// two kinds of reward, which write into the inventory themselves
X86_EXTERN_FUNC(__imp__sub_00202740);
X86_FUNC(sub_00202740) {
    IsThePlayers(R32(R32(ctx.esp + 8)));
    __imp__sub_00202740(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_00202C10);
X86_FUNC(sub_00202C10) {
    switch (R32(R32(ctx.esp + 8))) {  // the reward, and the weapon type it stands for
        case 0x13: IsThePlayers(0); break;
        case 0x14: IsThePlayers(1); break;
        case 0x15: IsThePlayers(6); break;
        case 0x17: IsThePlayers(3); break;
        case 0x21: IsThePlayers(5); break;
    }
    __imp__sub_00202C10(ctx, base);
}

// ---- A level that starts fills the player's lists anew: nothing in them is from a cheat ------------------------------
X86_EXTERN_FUNC(__imp__sub_001CE650);
X86_FUNC(sub_001CE650) {
    if (OfPlayer()) {
        Note();
        g_record.given = 0;
    }
    __imp__sub_001CE650(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_0017D450);
X86_FUNC(sub_0017D450) {
    if (OfPlayer()) {
        Note();
        std::fill(std::begin(g_record.kept), std::end(g_record.kept), false);
        g_record.powers_stored = false;
    }
    __imp__sub_0017D450(ctx, base);
}

// ---- The story takes the player's powers away and gives them back ----------------------------------------------------
X86_EXTERN_FUNC(__imp__sub_0017D360);
X86_FUNC(sub_0017D360) {
    if (OfPlayer()) {
        Note();
        g_record.powers_stored = true;
    }
    __imp__sub_0017D360(ctx, base);
}

X86_EXTERN_FUNC(__imp__sub_001801D0);
X86_FUNC(sub_001801D0) {
    if (OfPlayer()) {
        Note();
        g_record.powers_stored = false;
    }
    __imp__sub_001801D0(ctx, base);
}
