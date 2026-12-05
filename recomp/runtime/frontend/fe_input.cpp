// Host controls: keyboard keys and controllers (SDL, or XInput without it) -> the arcade's per-player controls,
// with remappable bindings saved to controls.ini next to the exe.
//
// Controller handling adapted from ReLayer (port/pc/pad_map.c, pad_xinput.c), Copyright (c) 2026 The ReLayer
// project, MIT License (see LICENSE-ReLayer.txt in this folder). Changes for Buriki One: four buttons, a
// keyboard binding next to each controller binding, one mapping per player, several controller buttons per
// control, the fight / other screens split, a job for each stick, and ready-made controller schemes.
#include "fe_internal.h"
#include "frontend.h"
#include "settings.h"
#include "../hw.h"
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>
#include <type_traits>

// ---------------------------------------------------------------- XInput
struct XPad { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XState { DWORD dwPacketNumber; XPad Gamepad; };
typedef DWORD(WINAPI* XInputGetStateFn)(DWORD, XState*);

// no_back: the controller has no Back button (Saturn and Mega Drive pads): see fe_read_host and the menu host.
struct PadRaw { int connected; uint16_t buttons; uint8_t lt, rt; int16_t lx, ly, rx, ry; int no_back; };

static XInputGetStateFn g_get;
static PadRaw g_slot[4];
static int g_retry[4];          // frames until we look at an empty slot again (polling those is slow)
static bool g_pad_tried;

static const uint16_t k_xbits[SRC_COUNT] = {
    0, 0x0001, 0x0002, 0x0004, 0x0008,    // none, d-pad up down left right
    0x0010, 0x0020, 0x0040, 0x0080,       // start, back, ls, rs
    0x0100, 0x0200, 0x1000, 0x2000, 0x4000, 0x8000,   // lb rb a b x y
    0, 0,                                 // lt rt (analogue)
};

static const struct { const char* name; int src; } k_pad_names[] = {
    {"none", SRC_NONE}, {"dup", SRC_DUP}, {"ddown", SRC_DDOWN}, {"dleft", SRC_DLEFT}, {"dright", SRC_DRIGHT},
    {"start", SRC_START}, {"back", SRC_BACK}, {"view", SRC_BACK}, {"menu", SRC_START},
    {"ls", SRC_LS}, {"rs", SRC_RS}, {"lb", SRC_LB}, {"rb", SRC_RB},
    {"a", SRC_A}, {"b", SRC_B}, {"x", SRC_X}, {"y", SRC_Y}, {"lt", SRC_LT}, {"rt", SRC_RT},
};

// ---------------------------------------------------------------- SDL (most controllers)
// Controllers are read through SDL2 (SDL2.dll next to the exe, which Setup installs), whose game-controller layer
// knows thousands of pads and adapters and where their buttons are (its built-in list, plus gamecontrollerdb.txt
// next to the exe: the community SDL_GameControllerDB): Xbox, PlayStation, Switch, 8BitDo, the Mayflash Saturn
// adapter, Retro-Bit Genesis pads, arcade sticks... Each is presented in the Xbox layout (A B X Y, bumpers,
// triggers, D-pad, sticks), so the bindings and the menu work as before. A pad SDL has no entry for is given a
// plain layout (buttons 1-10 as A B X Y LB RB Back Start LS RS, the hat as the D-pad, the first two axes as the
// stick), which the player can then rebind. SDL is loaded at run time: without SDL2.dll the game uses XInput
// (Xbox controllers only) as before. Only the few SDL2 functions needed are declared here (its stable C ABI).
namespace sdl {
struct GUID { uint8_t data[16]; };
typedef void Controller;
typedef void RWops;
enum { INIT_GAMECONTROLLER = 0x2000, IGNORE_EVENTS = 0 };
enum { B_A, B_B, B_X, B_Y, B_BACK, B_GUIDE, B_START, B_LS, B_RS, B_LB, B_RB, B_UP, B_DOWN, B_LEFT, B_RIGHT };
enum { AX_LX, AX_LY, AX_RX, AX_RY, AX_LT, AX_RT };
static int (*Init)(uint32_t);
static int (*SetHint)(const char*, const char*);
static RWops* (*RWFromFile)(const char*, const char*);
static int (*AddMappingsFromRW)(RWops*, int);
static int (*AddMapping)(const char*);
static int (*NumJoysticks)(void);
static int (*IsGameController)(int);
static GUID (*JoystickGetDeviceGUID)(int);
static void (*JoystickGetGUIDString)(GUID, char*, int);
static int32_t (*JoystickGetDeviceInstanceID)(int);
static const char* (*JoystickNameForIndex)(int);
static Controller* (*ControllerOpen)(int);
static void (*ControllerClose)(Controller*);
static int (*ControllerGetAttached)(Controller*);
static const char* (*ControllerName)(Controller*);
static uint8_t (*ControllerGetButton)(Controller*, int);
static int16_t (*ControllerGetAxis)(Controller*, int);
static void (*ControllerUpdate)(void);
static int (*ControllerEventState)(int);
static int (*JoystickEventState)(int);
static const char* (*GetError)(void);
typedef void Joystick;
static Joystick* (*JoystickOpen)(int);
static void (*JoystickClose)(Joystick*);
static int (*JoystickNumButtons)(Joystick*);
static uint8_t (*JoystickGetButton)(Joystick*, int);
static int (*JoystickNumHats)(Joystick*);
static uint8_t (*JoystickGetHat)(Joystick*, int);
static int32_t (*JoystickInstanceID)(Joystick*);
static int (*JoystickGetAttached)(Joystick*);
static int (*ControllerHasButton)(Controller*, int);
}
// Devices SDL has no entry for wait here until one of their buttons is pressed, and only then become a player's
// controller: some keyboards (Keychron's, for one) also present a gamepad with 16 buttons and 6 axes, which
// otherwise took players 1 and 2 ahead of a real pad.
static sdl::Joystick* g_sdl_waiting[8];
static bool g_sdl = false;
static sdl::Controller* g_sdl_pad[4];
static int32_t g_sdl_id[4] = {-1, -1, -1, -1};
static char g_pad_name[4][64];

static std::string exe_folder() {
    char p[MAX_PATH];
    const DWORD n = GetModuleFileNameA(nullptr, p, MAX_PATH);
    std::string s(p, n);
    const size_t c = s.find_last_of("\\/");
    return c == std::string::npos ? std::string() : s.substr(0, c + 1);
}

static bool sdl_load() {
    const std::string dir = exe_folder();
    HMODULE h = LoadLibraryA((dir + "SDL2.dll").c_str());
    if (!h) return false;
    bool ok = true;
    auto get = [&](auto& fn, const char* name) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(reinterpret_cast<void*>(GetProcAddress(h, name)));
        if (!fn) ok = false;
    };
    get(sdl::Init, "SDL_Init");
    get(sdl::SetHint, "SDL_SetHint");
    get(sdl::RWFromFile, "SDL_RWFromFile");
    get(sdl::AddMappingsFromRW, "SDL_GameControllerAddMappingsFromRW");
    get(sdl::AddMapping, "SDL_GameControllerAddMapping");
    get(sdl::NumJoysticks, "SDL_NumJoysticks");
    get(sdl::IsGameController, "SDL_IsGameController");
    get(sdl::JoystickGetDeviceGUID, "SDL_JoystickGetDeviceGUID");
    get(sdl::JoystickGetGUIDString, "SDL_JoystickGetGUIDString");
    get(sdl::JoystickGetDeviceInstanceID, "SDL_JoystickGetDeviceInstanceID");
    get(sdl::JoystickNameForIndex, "SDL_JoystickNameForIndex");
    get(sdl::ControllerOpen, "SDL_GameControllerOpen");
    get(sdl::ControllerClose, "SDL_GameControllerClose");
    get(sdl::ControllerGetAttached, "SDL_GameControllerGetAttached");
    get(sdl::ControllerName, "SDL_GameControllerName");
    get(sdl::ControllerGetButton, "SDL_GameControllerGetButton");
    get(sdl::ControllerGetAxis, "SDL_GameControllerGetAxis");
    get(sdl::ControllerUpdate, "SDL_GameControllerUpdate");
    get(sdl::ControllerEventState, "SDL_GameControllerEventState");
    get(sdl::JoystickEventState, "SDL_JoystickEventState");
    get(sdl::GetError, "SDL_GetError");
    get(sdl::JoystickOpen, "SDL_JoystickOpen");
    get(sdl::JoystickClose, "SDL_JoystickClose");
    get(sdl::JoystickNumButtons, "SDL_JoystickNumButtons");
    get(sdl::JoystickGetButton, "SDL_JoystickGetButton");
    get(sdl::JoystickNumHats, "SDL_JoystickNumHats");
    get(sdl::JoystickGetHat, "SDL_JoystickGetHat");
    get(sdl::JoystickInstanceID, "SDL_JoystickInstanceID");
    get(sdl::JoystickGetAttached, "SDL_JoystickGetAttached");
    get(sdl::ControllerHasButton, "SDL_GameControllerHasButton");
    if (!ok) { fe_log("[input] SDL2.dll is missing functions; Xbox controllers only"); return false; }
    // read the controllers whether or not the game window has focus (the game decides that itself), and not
    // through SDL's own event queue (nothing here empties it): the state is read each frame instead
    sdl::SetHint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
    if (sdl::Init(sdl::INIT_GAMECONTROLLER) != 0) {
        fe_log("[input] SDL could not start its controller support (%s); Xbox controllers only", sdl::GetError());
        return false;
    }
    sdl::ControllerEventState(sdl::IGNORE_EVENTS);
    sdl::JoystickEventState(sdl::IGNORE_EVENTS);
    if (sdl::RWops* rw = sdl::RWFromFile((dir + "gamecontrollerdb.txt").c_str(), "rb")) {
        const int n = sdl::AddMappingsFromRW(rw, 1);
        fe_log("[input] controller list: %d entries from gamecontrollerdb.txt", n);
    }
    return true;
}

// A newly found controller: opened as a game controller (with the plain layout if SDL has no entry for it).
static void sdl_open(int index) {
    int slot = -1;
    for (int i = 0; i < 4; i++) if (!g_sdl_pad[i]) { slot = i; break; }
    if (slot < 0) return;
    if (!sdl::IsGameController(index)) {     // (claimed by a button press: see sdl_poll)
        char guid[40] = {0}, map[400];
        sdl::JoystickGetGUIDString(sdl::JoystickGetDeviceGUID(index), guid, sizeof guid);
        const char* name = sdl::JoystickNameForIndex(index);
        snprintf(map, sizeof map, "%s,%s,a:b0,b:b1,x:b2,y:b3,leftshoulder:b4,rightshoulder:b5,back:b6,start:b7,"
                 "leftstick:b8,rightstick:b9,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,",
                 guid, name && *name ? name : "Controller");
        sdl::AddMapping(map);
        fe_log("[input] %s: not in the controller list; a button was pressed on it, so it is a controller now, "
               "with the plain layout (rebind it on the Controls page)", name ? name : "a device");
    }
    sdl::Controller* c = sdl::ControllerOpen(index);
    if (!c) return;
    g_sdl_pad[slot] = c;
    g_sdl_id[slot] = sdl::JoystickGetDeviceInstanceID(index);
    const char* name = sdl::ControllerName(c);
    snprintf(g_pad_name[slot], sizeof g_pad_name[slot], "%s", name && *name ? name : "Controller");
    fe_log("[input] controller %d connected: %s", slot + 1, g_pad_name[slot]);
}

static void sdl_poll() {
    sdl::ControllerUpdate();                      // also finds controllers plugged in or taken out
    for (int i = 0; i < 4; i++)
        if (g_sdl_pad[i] && !sdl::ControllerGetAttached(g_sdl_pad[i])) {
            fe_log("[input] controller %d disconnected: %s", i + 1, g_pad_name[i]);
            sdl::ControllerClose(g_sdl_pad[i]);
            g_sdl_pad[i] = nullptr; g_sdl_id[i] = -1; g_pad_name[i][0] = 0;
        }
    static int look = 0;
    if (look-- <= 0) {                            // new ones: about twice a second
        look = 30;
        const int n = sdl::NumJoysticks();
        for (int j = 0; j < n; j++) {
            const int32_t id = sdl::JoystickGetDeviceInstanceID(j);
            bool known = false;
            for (int i = 0; i < 4; i++) known |= g_sdl_id[i] == id;
            for (sdl::Joystick* w : g_sdl_waiting) known |= w && sdl::JoystickInstanceID(w) == id;
            if (known) continue;
            if (sdl::IsGameController(j)) { sdl_open(j); continue; }
            for (sdl::Joystick*& w : g_sdl_waiting)
                if (!w) {
                    w = sdl::JoystickOpen(j);
                    const char* name = sdl::JoystickNameForIndex(j);
                    fe_log("[input] %s: not in the controller list; it becomes a controller when one of its buttons "
                           "is pressed", name ? name : "a device");
                    break;
                }
        }
    }
    // a waiting device whose button is pressed: now a controller (with the plain layout)
    for (sdl::Joystick*& w : g_sdl_waiting) {
        if (!w) continue;
        if (!sdl::JoystickGetAttached(w)) { sdl::JoystickClose(w); w = nullptr; continue; }
        bool pressed = false;
        for (int b = 0, nb = sdl::JoystickNumButtons(w); b < nb && !pressed; b++) pressed = sdl::JoystickGetButton(w, b) != 0;
        for (int h = 0, nh = sdl::JoystickNumHats(w); h < nh && !pressed; h++) pressed = sdl::JoystickGetHat(w, h) != 0;
        if (!pressed) continue;
        const int32_t id = sdl::JoystickInstanceID(w);
        sdl::JoystickClose(w); w = nullptr;
        for (int j = 0, n = sdl::NumJoysticks(); j < n; j++)
            if (sdl::JoystickGetDeviceInstanceID(j) == id) { sdl_open(j); break; }
    }
    static const struct { int b; uint16_t bit; } k_map[] = {
        {sdl::B_A, 0x1000}, {sdl::B_B, 0x2000}, {sdl::B_X, 0x4000}, {sdl::B_Y, 0x8000}, {sdl::B_BACK, 0x0020},
        {sdl::B_START, 0x0010}, {sdl::B_LS, 0x0040}, {sdl::B_RS, 0x0080}, {sdl::B_LB, 0x0100}, {sdl::B_RB, 0x0200},
        {sdl::B_UP, 0x0001}, {sdl::B_DOWN, 0x0002}, {sdl::B_LEFT, 0x0004}, {sdl::B_RIGHT, 0x0008},
    };
    auto neg = [](int16_t v) { return (int16_t)(v == -32768 ? 32767 : -v); };   // SDL: down is +; XInput: up is +
    for (int i = 0; i < 4; i++) {
        PadRaw& p = g_slot[i];
        sdl::Controller* c = g_sdl_pad[i];
        if (!c) { memset(&p, 0, sizeof p); continue; }
        p.connected = 1;
        p.no_back = !sdl::ControllerHasButton(c, sdl::B_BACK);
        p.buttons = 0;
        for (auto& m : k_map) if (sdl::ControllerGetButton(c, m.b)) p.buttons |= m.bit;
        p.lx = sdl::ControllerGetAxis(c, sdl::AX_LX);
        p.ly = neg(sdl::ControllerGetAxis(c, sdl::AX_LY));
        p.rx = sdl::ControllerGetAxis(c, sdl::AX_RX);
        p.ry = neg(sdl::ControllerGetAxis(c, sdl::AX_RY));
        p.lt = (uint8_t)(std::max<int>(0, sdl::ControllerGetAxis(c, sdl::AX_LT)) >> 7);
        p.rt = (uint8_t)(std::max<int>(0, sdl::ControllerGetAxis(c, sdl::AX_RT)) >> 7);
    }
}

const char* pad_player_name(int player) {
    int n = 0;
    for (int i = 0; i < 4; i++)
        if (g_slot[i].connected) {
            if (n == player) return g_sdl ? g_pad_name[i] : "Xbox controller";
            n++;
        }
    return nullptr;
}

void pad_init(void) {
    if (g_pad_tried) return;
    g_pad_tried = true;
    if (!getenv("BURIKI_NO_SDL") && sdl_load()) { g_sdl = true; fe_log("[input] controllers via SDL"); return; }
    for (const char* dll : {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"}) {
        if (HMODULE h = LoadLibraryA(dll)) {
            g_get = (XInputGetStateFn)(void*)GetProcAddress(h, "XInputGetState");
            if (g_get) { fe_log("[input] gamepad support via %s", dll); return; }
        }
    }
    fe_log("[input] no XInput found; keyboard only");
}

void pad_poll(void) {
    pad_init();
    if (g_sdl) { sdl_poll(); return; }
    if (!g_get) return;
    for (int i = 0; i < 4; i++) {
        if (!g_slot[i].connected && g_retry[i] > 0) { g_retry[i]--; continue; }
        XState st = {};
        int was = g_slot[i].connected;
        if (g_get((DWORD)i, &st) == ERROR_SUCCESS) {
            g_slot[i].connected = 1;
            g_slot[i].buttons = st.Gamepad.wButtons;
            g_slot[i].lt = st.Gamepad.bLeftTrigger;
            g_slot[i].rt = st.Gamepad.bRightTrigger;
            g_slot[i].lx = st.Gamepad.sThumbLX;
            g_slot[i].ly = st.Gamepad.sThumbLY;
            g_slot[i].rx = st.Gamepad.sThumbRX;
            g_slot[i].ry = st.Gamepad.sThumbRY;
        } else {
            memset(&g_slot[i], 0, sizeof g_slot[i]);
            g_retry[i] = 120;     // look again in about two seconds
        }
        if (was != g_slot[i].connected)
            fe_log("[input] XInput slot %d %s", i, g_slot[i].connected ? "connected" : "disconnected");
    }
}

static int src_held(int src, const PadRaw* p) {
    if (src <= SRC_NONE || src >= SRC_COUNT) return 0;
    if (src == SRC_LT) return p->lt > 30;
    if (src == SRC_RT) return p->rt > 30;
    return (p->buttons & k_xbits[src]) != 0;
}

static uint32_t held_sources(const PadRaw* p) {
    uint32_t m = 0;
    if (!p->connected) return 0;
    for (int s = 1; s < SRC_COUNT; s++) if (src_held(s, p)) m |= 1u << s;
    return m;
}

// The first connected controller is player 1 and the second is player 2, whatever XInput slots they use.
static const PadRaw* player_pad(int player) {
    int n = 0;
    for (auto& s : g_slot) if (s.connected) { if (n == player) return &s; n++; }
    return nullptr;
}
int pad_player_connected(int player) { return player_pad(player) != nullptr; }
int pad_any_without_back(void) { for (auto& s : g_slot) if (s.connected && s.no_back) return 1; return 0; }
uint32_t pad_held_all(void) { uint32_t m = 0; for (auto& s : g_slot) m |= held_sources(&s); return m; }
int pad_stick_dir(void) {
    int d = 0;
    for (auto& s : g_slot) {
        if (!s.connected) continue;
        if (s.ly > 20000) d |= 1;
        if (s.ly < -20000) d |= 2;
        if (s.lx < -20000) d |= 4;
        if (s.lx > 20000) d |= 8;
    }
    return d;
}

const char* pad_src_name(int src) {
    static const char* n[SRC_COUNT] = {
        "\xE2\x80\x94", "D-UP", "D-DOWN", "D-LEFT", "D-RIGHT", "MENU", "VIEW", "LS", "RS",
        "LB", "RB", "A", "B", "X", "Y", "LT", "RT",
    };
    return src >= 0 && src < SRC_COUNT ? n[src] : "?";
}

// ---------------------------------------------------------------- keyboard key names
static const struct { int vk; const char* name; const char* shown; } k_keys[] = {
    {VK_UP, "up", "\xE2\x86\x91"}, {VK_DOWN, "down", "\xE2\x86\x93"}, {VK_LEFT, "left", "\xE2\x86\x90"},
    {VK_RIGHT, "right", "\xE2\x86\x92"}, {VK_SPACE, "space", "Space"}, {VK_RETURN, "enter", "Enter"},
    {VK_SHIFT, "shift", "Shift"}, {VK_CONTROL, "ctrl", "Ctrl"}, {VK_MENU, "alt", "Alt"},
    {VK_LSHIFT, "lshift", "L Shift"}, {VK_RSHIFT, "rshift", "R Shift"}, {VK_LCONTROL, "lctrl", "L Ctrl"},
    {VK_RCONTROL, "rctrl", "R Ctrl"}, {VK_BACK, "backspace", "Backspace"}, {VK_INSERT, "insert", "Ins"},
    {VK_DELETE, "delete", "Del"}, {VK_HOME, "home", "Home"}, {VK_END, "end", "End"}, {VK_PRIOR, "pageup", "PgUp"},
    {VK_NEXT, "pagedown", "PgDn"}, {VK_OEM_1, "semicolon", ";"}, {VK_OEM_2, "slash", "/"}, {VK_OEM_3, "backquote", "`"},
    {VK_OEM_4, "lbracket", "["}, {VK_OEM_5, "backslash", "\\"}, {VK_OEM_6, "rbracket", "]"}, {VK_OEM_7, "quote", "'"},
    {VK_OEM_COMMA, "comma", ","}, {VK_OEM_PERIOD, "period", "."}, {VK_OEM_MINUS, "minus", "-"}, {VK_OEM_PLUS, "equals", "="},
    {VK_NUMPAD0, "num0", "Num 0"}, {VK_NUMPAD1, "num1", "Num 1"}, {VK_NUMPAD2, "num2", "Num 2"}, {VK_NUMPAD3, "num3", "Num 3"},
    {VK_NUMPAD4, "num4", "Num 4"}, {VK_NUMPAD5, "num5", "Num 5"}, {VK_NUMPAD6, "num6", "Num 6"}, {VK_NUMPAD7, "num7", "Num 7"},
    {VK_NUMPAD8, "num8", "Num 8"}, {VK_NUMPAD9, "num9", "Num 9"}, {VK_ADD, "numplus", "Num +"}, {VK_SUBTRACT, "numminus", "Num -"},
    {VK_MULTIPLY, "numstar", "Num *"}, {VK_DIVIDE, "numslash", "Num /"}, {VK_DECIMAL, "numdot", "Num ."},
    {VK_F1, "f1", "F1"}, {VK_F3, "f3", "F3"}, {VK_F4, "f4", "F4"}, {VK_F5, "f5", "F5"}, {VK_F6, "f6", "F6"},
    {VK_F7, "f7", "F7"}, {VK_F8, "f8", "F8"}, {VK_F10, "f10", "F10"}, {VK_F12, "f12", "F12"},
};

static const char* key_name(int vk, bool shown) {
    static char buf[8][16];
    static int n;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        char* b = buf[n++ & 7];
        b[0] = (char)vk; b[1] = 0;
        return b;
    }
    if (shown && vk >= 0xBA && vk <= 0xE2) {       // a symbol key: the character this keyboard layout has on it
        const UINT c = MapVirtualKeyA((UINT)vk, MAPVK_VK_TO_CHAR) & 0x7FFF;
        if (c > 32 && c < 127) { char* b = buf[n++ & 7]; b[0] = (char)c; b[1] = 0; return b; }
    }
    for (auto& k : k_keys) if (k.vk == vk) return shown ? k.shown : k.name;
    if (vk == 0) return shown ? "\xE2\x80\x94" : "none";
    char* b = buf[n++ & 7];
    snprintf(b, 16, "vk%02X", vk);
    return b;
}

static int key_from_name(const char* s) {
    char low[32];
    size_t i = 0;
    for (; s[i] && i < sizeof low - 1; i++) low[i] = (char)tolower((unsigned char)s[i]);
    low[i] = 0;
    if (i == 1 && (isalpha((unsigned char)low[0]) || isdigit((unsigned char)low[0]))) return toupper((unsigned char)low[0]);
    if (!strcmp(low, "none")) return 0;
    for (auto& k : k_keys) if (!strcmp(low, k.name)) return k.vk;
    unsigned v;
    if (sscanf(low, "vk%x", &v) == 1 && v > 0 && v < 256) return (int)v;
    return -1;
}

// Keys the front end keeps for itself: the menu, full screen, the Test / Service buttons.
static bool key_reserved(int vk) {
    return vk == VK_ESCAPE || vk == VK_TAB || vk == VK_F11 || vk == VK_F9 || vk == VK_F2 || vk == '9' ||
           vk == VK_LWIN || vk == VK_RWIN;
}

// ---------------------------------------------------------------- bindings
// Each of a player's controls (FB_*) has one keyboard key and any number of controller buttons (a set of
// SRC_* bits; the menu allows up to MAX_PAD_PER). The same key or button may be on several controls.
// Each stick has a job in a fight: step left and right, be the arcade stick (attack), or nothing.
//
// The controller side comes as a scheme: one of three ready-made layouts, or Custom, the player's own.
// Changing anything while on a ready-made scheme copies it to Custom and switches to that. Custom is kept
// when another scheme is chosen, so the player can go back to it. The keyboard is the same in every scheme.
enum { ROLE_MOVES, ROLE_ATTACKS, ROLE_OFF };
enum { SCHEME_MODERN, SCHEME_CLASSIC, SCHEME_BUTTONS, SCHEME_CUSTOM, SCHEME_COUNT };
enum { MAX_PAD_PER = 3 };
struct PadLayout {
    uint32_t pad[FB_COUNT];
    int stick[2];              // left, right: ROLE_*
};
struct Bindings {
    int key[2][FB_COUNT];
    int scheme[2];             // SCHEME_*
    PadLayout custom[2];
    float deadzone;            // sticks, 0..1 of full deflection
    // the save state buttons (SS_*): a key, and a controller button with or without a held button
    int ss_key[SS_COUNT];
    int ss_hold[SS_COUNT], ss_btn[SS_COUNT];   // SRC_*; hold SRC_NONE = the button on its own
};
static Bindings g_b;
static const char* const k_ss_names[SS_COUNT] = {"quick_save", "quick_load", "slot_prev", "slot_next", "undo_load",
                                                 "saves_page"};
static const char* k_fb_names[FB_COUNT] = {"up", "down", "left", "right", "b1", "b2", "b3", "b4", "start", "coin",
                                           "select", "other", "guard"};
static const char* const k_scheme_names[SCHEME_COUNT] = {"modern", "classic", "buttons", "custom"};
static const char* const k_role_names[3] = {"moves", "attacks", "off"};

// The game only uses two buttons, which it calls L and R. In a fight they step left and right, and held
// together they raise the guard. On the game's other screens they confirm.
#define S(x) (1u << (x))
#define DPAD S(SRC_DUP), S(SRC_DDOWN), S(SRC_DLEFT), S(SRC_DRIGHT)
static const PadLayout k_presets[3] = {
    // Modern: the left stick steps, the right stick and the D-pad attack; triggers step too; LB, RB or X guard.
    {{DPAD, S(SRC_LT), S(SRC_RT), S(SRC_Y), 0, S(SRC_START), S(SRC_BACK), S(SRC_A), S(SRC_B),
      S(SRC_LB) | S(SRC_RB) | S(SRC_X)}, {ROLE_MOVES, ROLE_ATTACKS}},
    // Classic: both sticks and the D-pad attack; triggers and bumpers step; X guards (so do both triggers).
    {{DPAD, S(SRC_LT) | S(SRC_LB), S(SRC_RT) | S(SRC_RB), S(SRC_Y), 0, S(SRC_START), S(SRC_BACK), S(SRC_A), S(SRC_B),
      S(SRC_X)}, {ROLE_ATTACKS, ROLE_ATTACKS}},
    // Buttons attack: the left stick and triggers step; Y A X B attack up, down, left, right; LB or RB guard.
    {{S(SRC_DUP) | S(SRC_Y), S(SRC_DDOWN) | S(SRC_A), S(SRC_DLEFT) | S(SRC_X), S(SRC_DRIGHT) | S(SRC_B),
      S(SRC_LT), S(SRC_RT), 0, 0, S(SRC_START), S(SRC_BACK), S(SRC_A), S(SRC_B),
      S(SRC_LB) | S(SRC_RB)}, {ROLE_MOVES, ROLE_ATTACKS}},
};
#undef DPAD

static const PadLayout& layout(int pl) {
    return g_b.scheme[pl] == SCHEME_CUSTOM ? g_b.custom[pl] : k_presets[g_b.scheme[pl]];
}
// The layout to change: the player's own, starting from the scheme they were on.
static PadLayout& editable(int pl) {
    if (g_b.scheme[pl] != SCHEME_CUSTOM) {
        g_b.custom[pl] = k_presets[g_b.scheme[pl]];
        g_b.scheme[pl] = SCHEME_CUSTOM;
    }
    return g_b.custom[pl];
}

static void defaults(Bindings* b) {
    // (keyboard: the same two keys step in a fight and confirm on the other screens, as on the cabinet;
    //  both together guard, and player 1 also has Space for that)
    static const int p1[FB_COUNT] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'Z', 'X', 'C', 'V', '1', '5', 'Z', 'X', VK_SPACE};
    static const int p2[FB_COUNT] = {'R', 'F', 'D', 'G', 'A', 'S', 'Q', 'W', '2', '6', 'A', 'S', 0};
    memcpy(b->key[0], p1, sizeof p1);
    memcpy(b->key[1], p2, sizeof p2);
    // The letter and number keys above are a US keyboard's. On another layout (AZERTY, QWERTZ...) the defaults are
    // the keys in the same places, so the hands sit the same way; the key that is saved and shown is the layout's own.
    static const struct { char us; uint8_t scan; } k_place[] = {
        {'Z', 0x2C}, {'X', 0x2D}, {'C', 0x2E}, {'V', 0x2F}, {'R', 0x13}, {'F', 0x21}, {'D', 0x20}, {'G', 0x22},
        {'A', 0x1E}, {'S', 0x1F}, {'Q', 0x10}, {'W', 0x11}, {'1', 0x02}, {'2', 0x03}, {'5', 0x06}, {'6', 0x07}};
    for (auto& pl : b->key)
        for (int& vk : pl)
            for (auto& k : k_place)
                if (vk == k.us) {
                    const int there = (int)MapVirtualKeyA(k.scan, MAPVK_VSC_TO_VK);
                    if (there > 0 && there < 256 && !key_reserved(there)) vk = there;
                    break;
                }
    for (int pl = 0; pl < 2; pl++) { b->scheme[pl] = SCHEME_MODERN; b->custom[pl] = k_presets[SCHEME_MODERN]; }
    b->deadzone = 0.35f;
    // save states: the same keys and buttons as in the other recomps (D:\Recomp Shared\TRACKER.md). RB, LB, LT,
    // Y and the D-pad may be the game's too, but not while Back is held (back_chords).
    static const int ssk[SS_COUNT] = {VK_F5, VK_F8, VK_F6, VK_F7, VK_F4, VK_F1};
    static const int ssb[SS_COUNT] = {SRC_RB, SRC_LB, SRC_DLEFT, SRC_DRIGHT, SRC_LT, SRC_Y};
    for (int i = 0; i < SS_COUNT; i++) { b->ss_key[i] = ssk[i]; b->ss_hold[i] = SRC_BACK; b->ss_btn[i] = ssb[i]; }
}

static int pad_from_name(const char* tok) {
    for (auto& n : k_pad_names) if (!_stricmp(tok, n.name)) return n.src;
    return -1;
}

static char* trim(char* s) {
    while (isspace((unsigned char)*s)) s++;
    char* e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

static int name_index(const char* v, const char* const* names, int n) {
    for (int i = 0; i < n; i++) if (!_stricmp(v, names[i])) return i;
    return -1;
}

// controls.ini:  p1_scheme = modern   p1_b1_key = Z   p1_b1_pad = LT LB   p1_left_stick = moves   ...
// The _pad and _stick lines are the player's Custom layout, whichever scheme is chosen.
static void load(Bindings* b, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return;
    bool seen_scheme[2] = {}, seen_pad[2][FB_COUNT] = {}, seen_key[2][FB_COUNT] = {};
    int old_stick[2] = {-1, -1};          // "attack_stick" of earlier versions: 0 left, 1 right, 2 either
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char* h = strchr(line, '#');
        if (h) *h = 0;
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *key = trim(line), *val = trim(eq + 1);
        if (!strcmp(key, "stick_deadzone")) {
            float dz = 0;
            if (sscanf(val, "%f", &dz) == 1 && dz > 0.05f && dz < 0.95f) b->deadzone = dz;
            continue;
        }
        // save state buttons: quick_save_key = F5   quick_save_pad = BACK RB  (or one button, or none)
        bool ss_line = false;
        for (int i = 0; i < SS_COUNT && !ss_line; i++) {
            const size_t n = strlen(k_ss_names[i]);
            if (strncmp(key, k_ss_names[i], n) || key[n] != '_') continue;
            ss_line = true;
            if (!strcmp(key + n + 1, "key")) {
                const int vk = key_from_name(val);
                if (vk >= 0 && !key_reserved(vk)) b->ss_key[i] = vk;
            } else if (!strcmp(key + n + 1, "pad")) {
                int t[2] = {0, 0}, nt = 0;
                bool ok = true;
                for (char* tok = strtok(val, " ,+\t"); tok; tok = strtok(nullptr, " ,+\t")) {
                    const int src = pad_from_name(tok);
                    if (src < 0 || nt == 2) ok = false;
                    else if (src != SRC_NONE) t[nt++] = src;
                }
                if (ok && nt == 0) b->ss_hold[i] = b->ss_btn[i] = SRC_NONE;
                if (ok && nt == 1) { b->ss_hold[i] = SRC_NONE; b->ss_btn[i] = t[0]; }
                if (ok && nt == 2 && t[0] != t[1]) { b->ss_hold[i] = t[0]; b->ss_btn[i] = t[1]; }
            }
        }
        if (ss_line) continue;
        int pl = 0;
        char rest[32];
        if (sscanf(key, "p%d_%31s", &pl, rest) != 2 || pl < 1 || pl > 2) continue;
        pl--;
        if (!strcmp(rest, "scheme")) {
            const int s = name_index(val, k_scheme_names, SCHEME_COUNT);
            if (s >= 0) { b->scheme[pl] = s; seen_scheme[pl] = true; }
            continue;
        }
        if (!strcmp(rest, "left_stick") || !strcmp(rest, "right_stick")) {
            const int r = name_index(val, k_role_names, 3);
            if (r >= 0) b->custom[pl].stick[rest[0] == 'r'] = r;
            continue;
        }
        if (!strcmp(rest, "attack_stick")) {
            static const char* const old[3] = {"left", "right", "either"};
            old_stick[pl] = name_index(val, old, 3);
            continue;
        }
        char* us = strrchr(rest, '_');
        if (!us) continue;
        *us = 0;
        const char *what = rest, *dev = us + 1;
        const int t = name_index(what, k_fb_names, FB_COUNT);
        if (t < 0) continue;
        if (!strcmp(dev, "key")) {
            int vk = key_from_name(val);
            if (vk >= 0 && !key_reserved(vk)) { b->key[pl][t] = vk; seen_key[pl][t] = true; }
            else fe_log("[input] %s: unknown key '%s'", path, val);
        } else if (!strcmp(dev, "pad")) {
            // a list of controller buttons: "LT LB A" (or "none")
            uint32_t mask = 0;
            bool ok = true;
            for (char* tok = strtok(val, " ,\t"); tok; tok = strtok(nullptr, " ,\t")) {
                int s = -1;
                for (auto& n : k_pad_names) if (!_stricmp(tok, n.name)) s = n.src;
                if (s < 0) { ok = false; fe_log("[input] %s: unknown controller button '%s'", path, tok); }
                else if (s != SRC_NONE) mask |= 1u << s;
            }
            if (ok) { b->custom[pl].pad[t] = mask; seen_pad[pl][t] = true; }
        }
    }
    fclose(f);

    // Files from earlier versions (no scheme line).
    for (int pl = 0; pl < 2; pl++) {
        // Select and Other did not exist once: their keys follow the L and R keys, so the keyboard works as it did.
        if (!seen_key[pl][FB_SELECT]) b->key[pl][FB_SELECT] = b->key[pl][FB_B1];
        if (!seen_key[pl][FB_OTHER]) b->key[pl][FB_OTHER] = b->key[pl][FB_B2];
        if (seen_scheme[pl]) continue;
        bool any = false;
        for (bool s : seen_pad[pl]) any |= s;
        if (!any) continue;                                  // nothing about the controller: the default scheme
        PadLayout& c = b->custom[pl];
        const PadLayout& classic = k_presets[SCHEME_CLASSIC];
        for (int t = 0; t < FB_COUNT; t++) if (!seen_pad[pl][t]) c.pad[t] = classic.pad[t];
        c.stick[0] = old_stick[pl] == 1 ? ROLE_OFF : ROLE_ATTACKS;
        c.stick[1] = old_stick[pl] == 0 ? ROLE_OFF : ROLE_ATTACKS;
        // A layout that is still one of the earlier versions' untouched defaults becomes the Modern scheme.
        // Anything the player had changed is kept, as Custom.
        auto is = [&](int t, uint32_t m) { return c.pad[t] == m; };
        const bool dpad = is(FB_UP, S(SRC_DUP)) && is(FB_DOWN, S(SRC_DDOWN)) && is(FB_LEFT, S(SRC_DLEFT)) && is(FB_RIGHT, S(SRC_DRIGHT));
        const bool rest = is(FB_START, S(SRC_START)) && is(FB_COIN, S(SRC_BACK)) && dpad;
        const uint32_t l3 = S(SRC_LT) | S(SRC_LB) | S(SRC_A), r3 = S(SRC_RT) | S(SRC_RB) | S(SRC_B);
        const bool v1 = rest && old_stick[pl] < 0 && is(FB_B1, S(SRC_X)) && is(FB_B2, S(SRC_Y)) && is(FB_B3, S(SRC_A)) && is(FB_B4, S(SRC_B));
        const bool v2 = rest && old_stick[pl] == 2 && is(FB_B1, l3) && is(FB_B2, r3) && is(FB_B3, S(SRC_X)) && is(FB_B4, S(SRC_Y));
        const bool v3 = rest && old_stick[pl] == 2 && is(FB_B1, S(SRC_LT) | S(SRC_LB)) && is(FB_B2, S(SRC_RT) | S(SRC_RB)) &&
                        is(FB_B3, S(SRC_X)) && is(FB_B4, S(SRC_Y)) && is(FB_SELECT, S(SRC_A)) && is(FB_OTHER, S(SRC_B));
        if (v1 || v2 || v3) { b->scheme[pl] = SCHEME_MODERN; c = k_presets[SCHEME_MODERN]; continue; }
        b->scheme[pl] = SCHEME_CUSTOM;
        if (!seen_pad[pl][FB_SELECT] && is(FB_B1, l3) && is(FB_B2, r3)) {   // A and B are Select and Other now
            c.pad[FB_B1] = S(SRC_LT) | S(SRC_LB);
            c.pad[FB_B2] = S(SRC_RT) | S(SRC_RB);
        }
    }
}
#undef S

// The names of the controller buttons in a set, in a fixed order (the order the menu shows them in).
static int pad_list(uint32_t mask, int* out) {
    static const int order[] = {SRC_LT, SRC_LB, SRC_RT, SRC_RB, SRC_A, SRC_B, SRC_X, SRC_Y, SRC_DUP, SRC_DDOWN,
                                SRC_DLEFT, SRC_DRIGHT, SRC_START, SRC_BACK, SRC_LS, SRC_RS};
    int n = 0;
    for (int s : order) if (mask & (1u << s)) out[n++] = s;
    return n;
}

static void save(const Bindings* b, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "# Buriki One controls (also editable in the in-game menu: Controls).\n"
               "# Keys: A-Z 0-9 up down left right space enter shift ctrl alt num0-num9 f1 ... or vkXX (hex), or none\n"
               "# Controller buttons: A B X Y LB RB LT RT START BACK LS RS DUP DDOWN DLEFT DRIGHT NONE;\n"
               "#   several can share one control: p1_b1_pad = LT LB. A key or button can be on several controls.\n"
               "# b1 and b2 are the game's L and R buttons in a fight (step left, step right); guard presses both;\n"
               "#   select and other are the same two buttons on the game's other screens (confirm).\n"
               "# scheme: modern, classic, buttons or custom. The _pad and _stick lines are the custom layout.\n"
               "# left_stick / right_stick, in a fight: moves (steps left and right), attacks, or off.\n"
               "# Fixed: Esc / Tab menu, F2 Test, 9 Service, F9 graphics, F11 or Alt+Enter full screen.\n"
               "# Save states: <action>_key, and <action>_pad = a button, or a held button and a button (BACK RB),\n"
               "#   or none. Actions: quick_save quick_load slot_prev slot_next undo_load saves_page.\n\n");
    for (int pl = 0; pl < 2; pl++) {
        fprintf(f, "p%d_scheme = %s\n", pl + 1, k_scheme_names[b->scheme[pl] % SCHEME_COUNT]);
        for (int t = 0; t < FB_COUNT; t++) {
            fprintf(f, "p%d_%s_key = %s\n", pl + 1, k_fb_names[t], key_name(b->key[pl][t], false));
            int list[SRC_COUNT];
            const int n = pad_list(b->custom[pl].pad[t], list);
            fprintf(f, "p%d_%s_pad =", pl + 1, k_fb_names[t]);
            for (int i = 0; i < n; i++)
                for (auto& k : k_pad_names) if (k.src == list[i]) { fprintf(f, " %s", k.name); break; }
            fprintf(f, n ? "\n" : " none\n");
        }
        fprintf(f, "p%d_left_stick = %s\n", pl + 1, k_role_names[b->custom[pl].stick[0] % 3]);
        fprintf(f, "p%d_right_stick = %s\n\n", pl + 1, k_role_names[b->custom[pl].stick[1] % 3]);
    }
    fprintf(f, "stick_deadzone = %.2f\n\n", b->deadzone);
    auto pad_word = [](int src) { for (auto& k : k_pad_names) if (k.src == src) return k.name; return "none"; };
    for (int i = 0; i < SS_COUNT; i++) {
        fprintf(f, "%s_key = %s\n", k_ss_names[i], key_name(b->ss_key[i], false));
        if (!b->ss_btn[i]) fprintf(f, "%s_pad = none\n", k_ss_names[i]);
        else if (b->ss_hold[i]) fprintf(f, "%s_pad = %s %s\n", k_ss_names[i], pad_word(b->ss_hold[i]), pad_word(b->ss_btn[i]));
        else fprintf(f, "%s_pad = %s\n", k_ss_names[i], pad_word(b->ss_btn[i]));
    }
    fclose(f);
}

void bind_defaults(void) { float dz = g_b.deadzone; defaults(&g_b); g_b.deadzone = dz; bind_save(); }
void bind_save(void) { if (!g_no_save) save(&g_b, fe_path("controls.ini").c_str()); }
int bind_deadzone_percent(void) { return (int)lroundf(g_b.deadzone * 100); }
void bind_set_deadzone_percent(int p) { g_b.deadzone = (float)p / 100.0f; bind_save(); }
// Remappable actions: player * 16 + FB_*.
static int action_pl(int action) { return action / 16 & 1; }
static int action_fb(int action) { const int t = action % 16; return t < FB_COUNT ? t : 0; }
static int ss_of(int action) { const int i = action - SS_ACTION; return i >= 0 && i < SS_COUNT ? i : -1; }
int bind_pad_count(int action) {
    if (const int i = ss_of(action); i >= 0) return !g_b.ss_btn[i] ? 0 : g_b.ss_hold[i] ? 2 : 1;
    int list[SRC_COUNT];
    return pad_list(layout(action_pl(action)).pad[action_fb(action)], list);
}
const char* bind_pad_at(int action, int i) {
    if (const int s = ss_of(action); s >= 0) {
        if (!g_b.ss_btn[s]) return pad_src_name(SRC_NONE);
        return pad_src_name(g_b.ss_hold[s] && i == 0 ? g_b.ss_hold[s] : g_b.ss_btn[s]);
    }
    int list[SRC_COUNT];
    const int n = pad_list(layout(action_pl(action)).pad[action_fb(action)], list);
    return i >= 0 && i < n ? pad_src_name(list[i]) : pad_src_name(SRC_NONE);
}
const char* bind_pad_name(int action) { return bind_pad_at(action, 0); }
const char* bind_key_name(int action) {
    if (const int s = ss_of(action); s >= 0) return key_name(g_b.ss_key[s], true);
    return key_name(g_b.key[action_pl(action)][action_fb(action)], true);
}
// A controller button pressed while remapping: one that is already on this control comes off it; another is
// added. 1 added, 0 taken off, -1 the control is full. (The scheme becomes Custom.)
int bind_toggle_pad(int action, int src) {
    const int pl = action_pl(action), t = action_fb(action);
    const uint32_t bit = 1u << src;
    int list[SRC_COUNT];
    if (!(layout(pl).pad[t] & bit) && pad_list(layout(pl).pad[t], list) >= MAX_PAD_PER) return -1;
    uint32_t* row = editable(pl).pad;
    const int r = row[t] & bit ? 0 : 1;
    row[t] ^= bit;
    bind_save();
    return r;
}
void bind_clear_pad(int action) {
    if (const int s = ss_of(action); s >= 0) { g_b.ss_hold[s] = g_b.ss_btn[s] = SRC_NONE; bind_save(); return; }
    editable(action_pl(action)).pad[action_fb(action)] = 0; bind_save();
}
int bind_set_key(int action, int vk) {
    if (key_reserved(vk) || vk <= 0 || vk > 255) return 0;
    if (const int s = ss_of(action); s >= 0) {      // a save state key can't be a player's key, nor the other way round
        for (int pl = 0; pl < 2; pl++) for (int t = 0; t < FB_COUNT; t++) if (g_b.key[pl][t] == vk) return 0;
        for (int i = 0; i < SS_COUNT; i++) if (i != s && g_b.ss_key[i] == vk) g_b.ss_key[i] = 0;   // it moves here
        g_b.ss_key[s] = vk;
        bind_save();
        return 1;
    }
    for (int i = 0; i < SS_COUNT; i++) if (g_b.ss_key[i] == vk) return 0;
    g_b.key[action_pl(action)][action_fb(action)] = vk;
    bind_save();
    return 1;
}
// Sticks: index = player * 2 + (0 left, 1 right); value ROLE_*.
int bind_stick(int index) { return layout(index / 2 & 1).stick[index & 1]; }
void bind_set_stick(int index, int v) {
    editable(index / 2 & 1).stick[index & 1] = v < 0 || v > 2 ? ROLE_ATTACKS : v;
    bind_save();
}
int bind_scheme(int player) { return g_b.scheme[player & 1]; }
void bind_set_scheme(int player, int v) {
    g_b.scheme[player & 1] = v < 0 || v >= SCHEME_COUNT ? SCHEME_MODERN : v;
    bind_save();
}

// ---- the save state buttons
int bind_ss_key(int ss) { return ss >= 0 && ss < SS_COUNT ? g_b.ss_key[ss] : 0; }
void bind_ss_pad(int ss, int* hold, int* btn) {
    *hold = ss >= 0 && ss < SS_COUNT ? g_b.ss_hold[ss] : 0;
    *btn = ss >= 0 && ss < SS_COUNT ? g_b.ss_btn[ss] : 0;
}
// "VIEW + RB" or "F5", for the menu's hints; "" if none
const char* bind_ss_text(int ss, int pad) {
    static char buf[4][48];
    static int k;
    char* b = buf[k++ & 3];
    b[0] = 0;
    if (ss < 0 || ss >= SS_COUNT) return b;
    if (!pad) { if (g_b.ss_key[ss]) snprintf(b, 48, "%s", key_name(g_b.ss_key[ss], true)); }
    else if (g_b.ss_btn[ss] && g_b.ss_hold[ss]) snprintf(b, 48, "%s + %s", pad_src_name(g_b.ss_hold[ss]), pad_src_name(g_b.ss_btn[ss]));
    else if (g_b.ss_btn[ss]) snprintf(b, 48, "%s", pad_src_name(g_b.ss_btn[ss]));
    return b;
}
static bool game_uses(int src) {
    for (int pl = 0; pl < 2; pl++)
        for (int t = 0; t < FB_COUNT; t++) if (layout(pl).pad[t] & (1u << src)) return true;
    return false;
}
int bind_set_ss_pad(int ss, int hold, int btn) {
    if (ss < 0 || ss >= SS_COUNT || btn <= 0 || btn >= SRC_COUNT || hold < 0 || hold >= SRC_COUNT || hold == btn) return 0;
    for (int i = 0; i < SS_COUNT; i++)                  // another save state button on the same buttons loses them
        if (i != ss && g_b.ss_btn[i] == btn && g_b.ss_hold[i] == hold) g_b.ss_hold[i] = g_b.ss_btn[i] = SRC_NONE;
    g_b.ss_hold[ss] = hold;
    g_b.ss_btn[ss] = btn;
    bind_save();
    int warn = 0;
    if (!hold && game_uses(btn)) warn |= 1;
    if (hold && hold != SRC_BACK && hold != SRC_START && game_uses(hold)) warn |= 2;
    return warn;
}
int bind_ss_hold(void) {
    for (int i = 0; i < SS_COUNT; i++) if (g_b.ss_btn[i] && g_b.ss_hold[i]) return g_b.ss_hold[i];
    return SRC_NONE;
}
void bind_set_ss_hold(int src) {
    if (src <= 0 || src >= SRC_COUNT) return;
    for (int i = 0; i < SS_COUNT; i++)
        if (g_b.ss_btn[i] && g_b.ss_hold[i]) {
            if (g_b.ss_btn[i] == src) g_b.ss_btn[i] = g_b.ss_hold[i];   // (swap rather than lose the button)
            g_b.ss_hold[i] = src;
        }
    bind_save();
}

// Tests: BURIKI_FAKEKEY="VK[:FROM-TO],..." (VK in hex, frames counted by fe_read_host) holds those keys down (from
// the start if no frames are given), and BURIKI_FAKEPAD="X LB" holds those
// buttons on player 1's controller (a pretend one if none is plugged in). With either, the arcade buttons the
// game is given are logged as they change (Shared buttons is checked this way, without anyone at the controls).
static unsigned g_fake_frame;
static int fake_key(void) { static int on = -1; if (on < 0) on = getenv("BURIKI_FAKEKEY") != nullptr; return on; }
static bool fake_down(int vk) {
    const char* e = getenv("BURIKI_FAKEKEY");
    while (e && *e) {
        char* end;
        const int v = (int)strtol(e, &end, 16);
        unsigned a = 0, b = ~0u;
        if (*end == ':') { a = (unsigned)strtoul(end + 1, &end, 10); if (*end == '-') b = (unsigned)strtoul(end + 1, &end, 10); }
        if (v == vk && g_fake_frame >= a && g_fake_frame <= b) return true;
        e = *end == ',' ? end + 1 : nullptr;
    }
    return false;
}
static uint32_t fake_pad(void) {
    static int done;
    static uint32_t m;
    if (!done) {
        done = 1;
        if (const char* e = getenv("BURIKI_FAKEPAD")) {
            char buf[128];
            snprintf(buf, sizeof buf, "%s", e);
            for (char* tok = strtok(buf, " ,"); tok; tok = strtok(nullptr, " ,")) {
                const int s = pad_from_name(tok);
                if (s > 0) m |= 1u << s;
            }
        }
    }
    return m;
}
static bool key(int vk) { return vk > 0 && ((fake_key() && fake_down(vk)) || (GetAsyncKeyState(vk) & 0x8000) != 0); }
int bind_game_key(int player, int fb) { return fb >= 0 && fb < FB_COUNT ? g_b.key[player & 1][fb] : 0; }
uint32_t bind_game_pad(int player, int fb) { return fb >= 0 && fb < FB_COUNT ? layout(player & 1).pad[fb] : 0; }

bool keys_bound_held(void) {
    if (!video_focused()) return false;
    for (auto& pl : g_b.key) for (int vk : pl) if (key(vk)) return true;
    return false;
}

void fe_controls_load(void) {
    defaults(&g_b);
    load(&g_b, fe_path("controls.ini").c_str());
}

// ---------------------------------------------------------------- what the game sees
static bool our_process_focused() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

// An analogue stick as the arcade's 8-way stick: 8 sectors of 45 degrees, so diagonals are as easy as
// straight directions.
static void stick_bits(int16_t sx, int16_t sy, bool* b) {
    float x = sx / 32767.0f, y = sy / 32767.0f;
    if (sqrtf(x * x + y * y) > g_b.deadzone) {
        float a = atan2f(y, x) * (180.0f / 3.14159265f);   // 0 = right, 90 = up
        int sector = (int)floorf((a + 22.5f) / 45.0f);
        sector = ((sector % 8) + 8) % 8;
        static const int8_t dx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
        if (dx[sector] > 0) b[FB_RIGHT] = true;
        if (dx[sector] < 0) b[FB_LEFT] = true;
        if (dy[sector] > 0) b[FB_UP] = true;
        if (dy[sector] < 0) b[FB_DOWN] = true;
    }
}

// Tests: BURIKI_TEST_HOLD="1600-1606:select,2500-2530:b1,..." holds player 1's named controls (the names
// controls.ini uses) during those frames, as if a key bound to them were down; "lsx-" / "lsx+" push the left
// stick left / right and "rsx-" / "rsx+" the right one. Unlike an --input-script, which names the arcade's
// buttons directly, this goes through the same step that turns the player's controls into the arcade's.
static void test_hold(bool* raw, int16_t* lx, int16_t* rx) {
    static const char* spec = getenv("BURIKI_TEST_HOLD");
    if (!spec) return;
    const unsigned frame = hw_frame_number();
    for (const char* p = spec; *p;) {
        unsigned f0 = 0, f1 = 0;
        char name[16] = {0};
        if (sscanf(p, "%u-%u:%15[a-z0-9+-]", &f0, &f1, name) == 3 && frame >= f0 && frame < f1) {
            for (int i = 0; i < FB_COUNT; i++) if (!strcmp(name, k_fb_names[i])) raw[i] = true;
            if (!strcmp(name, "lsx-")) *lx = -32767;
            if (!strcmp(name, "lsx+")) *lx = 32767;
            if (!strcmp(name, "rsx-")) *rx = -32767;
            if (!strcmp(name, "rsx+")) *rx = 32767;
        }
        const char* c = strchr(p, ',');
        if (!c) break;
        p = c + 1;
    }
}

// The save state buttons (fe_menu_host.cpp) are a button held with another (Back + RB by default), or one on its own.
// While a hold button is down the game doesn't see it, nor the buttons that go with it, nor Start / Back (the menu
// is Back + Start); when it's let go with nothing pressed alongside, the game gets a short press of it (Back alone
// still puts a coin in, Start alone still starts). A button that is a save state button on its own is the save
// state's only (the menu says so when it's chosen).
static uint32_t back_chords(int pl, uint32_t held) {
    static uint32_t prev[2], down[2], used[2], pulse_bits[2];
    static int pulse[2];
    const uint32_t newly = held & ~prev[pl];
    prev[pl] = held;
    uint32_t mask = 0;
    for (int s = 1; s < SRC_COUNT; s++) {
        const uint32_t h = 1u << s;
        uint32_t chord = 0;
        for (int i = 0; i < SS_COUNT; i++) if (g_b.ss_btn[i] && g_b.ss_hold[i] == s) chord |= 1u << g_b.ss_btn[i];
        if (!chord) continue;
        chord |= ((1u << SRC_START) | (1u << SRC_BACK)) & ~h;
        if (held & h) {
            if (!(down[pl] & h)) { down[pl] |= h; used[pl] &= ~h; }
            if (newly & chord) used[pl] |= h;
            mask |= chord | h;
        } else if (down[pl] & h) {
            down[pl] &= ~h;
            if (!(used[pl] & h)) { pulse_bits[pl] |= h; pulse[pl] = 3; }   // a few frames: the game counts the press
        }
    }
    for (int i = 0; i < SS_COUNT; i++) if (g_b.ss_btn[i] && !g_b.ss_hold[i]) mask |= 1u << g_b.ss_btn[i];
    held &= ~mask;
    if (pulse[pl] > 0) { pulse[pl]--; held |= pulse_bits[pl]; }
    else pulse_bits[pl] = 0;
    return held;
}

// A player's controller: its buttons, and its sticks. In a fight a stick does its job (steps, or is the
// arcade stick); on the game's other screens any stick that is not switched off moves the cursor.
//
// Shared buttons > Just the attack (settings shared_give_way): a button that is on two controls does one job at
// a time. In a fight Guard gives way: a button that is also on a stick direction, a step or another of the
// arcade's own controls does only that (X on Stick down and on Guard attacks down, it doesn't guard too). On the
// other screens the stick gives way: a button that is also Select or Other only confirms (A in the Buttons
// attack scheme doesn't move the cursor down as it chooses the fighter).
static void pad_bits(const PadLayout& L, uint32_t held, const int16_t sx[2], const int16_t sy[2], bool fight, bool* b) {
    uint32_t no_guard = 0, no_dir = 0;
    if (g_settings.shared_give_way) {
        if (fight) for (int t = 0; t < FB_ARCADE; t++) no_guard |= L.pad[t];
        else no_dir = L.pad[FB_SELECT] | L.pad[FB_OTHER];
    }
    for (int t = 0; t < FB_COUNT; t++)
        if (held & L.pad[t] & ~(t == FB_GUARD ? no_guard : t <= FB_RIGHT ? no_dir : 0u)) b[t] = true;
    for (int s = 0; s < 2; s++) {
        if (L.stick[s] == ROLE_OFF) continue;
        if (fight && L.stick[s] == ROLE_MOVES) {
            const float x = sx[s] / 32767.0f;
            if (x < -g_b.deadzone) b[FB_B1] = true;
            if (x > g_b.deadzone) b[FB_B2] = true;
        } else {
            stick_bits(sx[s], sy[s], b);
        }
    }
}

// Coin + Start on the keyboard opens the menu (arcade cabinets: their encoders send the game keys, no Esc or Tab),
// as in ReFury. So the coin key reaches the game when it is let go (a few frames, as Back alone on a pad), unless Start
// came while it was down; Start goes through as usual, except while the coin key is down. After the menu opens both
// keys do nothing until both are let go. menu_host takes the request. (Controllers already have Back + Start.)
static bool g_menu_chord_request;
bool bind_key_held(int vk) { return key(vk); }
bool bind_take_menu_chord(void) { const bool r = g_menu_chord_request; g_menu_chord_request = false; return r; }
static void coin_start_chord(int pl, bool* raw) {
    static bool coin_down[2], used[2], latched[2];
    static int pulse[2];
    const bool coin = raw[FB_COIN], start = raw[FB_START];
    raw[FB_COIN] = false;
    if (latched[pl]) {                                   // after the menu opened: nothing until both are let go
        if (!coin && !start) latched[pl] = false;
        raw[FB_START] = false;
        coin_down[pl] = coin;
        return;
    }
    if (coin && start) {
        g_menu_chord_request = latched[pl] = used[pl] = true;
        raw[FB_START] = false;
        coin_down[pl] = true;
        pulse[pl] = 0;
        return;
    }
    if (coin) { if (!coin_down[pl]) used[pl] = false; coin_down[pl] = true; }
    else if (coin_down[pl]) { coin_down[pl] = false; if (!used[pl]) pulse[pl] = 3; }   // the game counts the press
    if (pulse[pl] > 0) { pulse[pl]--; raw[FB_COIN] = true; }
}

void fe_read_host(bool p[2][10], bool* service, bool* test) {
    if (!fe_window_active()) pad_poll();       // headless: nobody else polls the controllers
    *service = *test = false;
    g_fake_frame++;
    bool blocked = fe_window_active() && menu_host_input_blocked();
    if (!blocked) {
        bool raw[2][FB_COUNT] = {};
        bool focused = fake_key() || (fe_window_active() ? video_focused() : our_process_focused());
        const bool fight = hw_fight_in_progress();
        if (focused) {
            for (int pl = 0; pl < 2; pl++)
                for (int i = 0; i < FB_COUNT; i++) raw[pl][i] = key(g_b.key[pl][i]);
            for (int pl = 0; pl < 2; pl++) coin_start_chord(pl, raw[pl]);
            for (int pl = 0; pl < 2 && g_settings.shared_give_way; pl++) {   // Shared buttons, the same for keys (pad_bits)
                const int* k = g_b.key[pl];
                if (fight) { for (int t = 0; t < FB_ARCADE; t++) if (k[FB_GUARD] && k[FB_GUARD] == k[t]) raw[pl][FB_GUARD] = false; }
                else for (int t = FB_UP; t <= FB_RIGHT; t++) if (k[t] && (k[t] == k[FB_SELECT] || k[t] == k[FB_OTHER])) raw[pl][t] = false;
            }
            *service = key('9');
            *test = key(VK_F2);
        }
        for (int pl = 0; pl < 2; pl++) {
            const PadRaw* pad = player_pad(pl);
            int16_t sx[2] = {pad ? pad->lx : (int16_t)0, pad ? pad->rx : (int16_t)0};
            int16_t sy[2] = {pad ? pad->ly : (int16_t)0, pad ? pad->ry : (int16_t)0};
            if (pl == 0) test_hold(raw[0], &sx[0], &sx[1]);
            const uint32_t held = back_chords(pl, (pad ? held_sources(pad) : 0) | (pl == 0 ? fake_pad() : 0));   // (minus the save state buttons)
            pad_bits(layout(pl), held, sx, sy, fight, raw[pl]);
            // A pad with no Back button (Saturn, Mega Drive) has nothing on Coin by default: its Start puts in a
            // coin as well, so pressing Start twice starts a game. (Ignored once the player puts Coin on a button.)
            if (pad && pad->no_back && layout(pl).pad[FB_COIN] == 1u << SRC_BACK && (held & layout(pl).pad[FB_START]))
                raw[pl][FB_COIN] = true;
        }
        // The game's L and R buttons: in a fight they are the two step controls (Guard holds both), and on
        // every other screen they are Select and Other. (So a trigger doesn't pick a fighter, and A doesn't step.)
        for (int pl = 0; pl < 2; pl++) {
            for (int i = 0; i < FB_ARCADE; i++) p[pl][i] = raw[pl][i];
            p[pl][FB_B1] = fight ? raw[pl][FB_B1] || raw[pl][FB_GUARD] : raw[pl][FB_SELECT];
            p[pl][FB_B2] = fight ? raw[pl][FB_B2] || raw[pl][FB_GUARD] : raw[pl][FB_OTHER];
            if (fake_key() || fake_pad()) {
                static unsigned last[2] = {~0u, ~0u};
                unsigned m = fight ? 1u << 16 : 0;
                for (int i = 0; i < FB_ARCADE; i++) m |= (unsigned)p[pl][i] << i;
                if (m != last[pl]) {
                    last[pl] = m;
                    fe_log("test input p%d frame %u/%u (%s): %s%s%s%s%s%s%s%s%s%s", pl + 1, hw_frame_number(), g_fake_frame, fight ? "fight" : "screens",
                           m & 1 ? "up " : "", m & 2 ? "down " : "", m & 4 ? "left " : "", m & 8 ? "right " : "", m & 16 ? "L " : "",
                           m & 32 ? "R " : "", m & 64 ? "b3 " : "", m & 128 ? "b4 " : "", m & 256 ? "start " : "", m & 512 ? "coin " : "");
                }
            }
        }
    }
    if (g_test_pulse > 0) { g_test_pulse--; *test = true; }
}
