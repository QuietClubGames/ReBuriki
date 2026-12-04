// The pause menu's name and colours for this game, in one place (the sister ports each have their own set; see
// D:\Recomp Shared\TRACKER.md, "New pause menu (design A)").
#pragma once

#define GAME_NAME_CAPS "BURIKI ONE"               // the line under the menu's big PAUSE
// The pause menu's colours (0xRRGGBBAA): the slanted strip on the left, the bright accent (its edge, the chosen
// section, values), the accent's darker end, text drawn on the accent, the shadow behind the settings panel, and
// the colour the fighter art in the strip is drawn in. Buriki One: black and orange with steel-blue touches, after
// its title screen (black and grey photo, orange logo, steel-blue badge; owner's choice "3A", 2026-12-04).
#define MENU_STRIP     0x111216FFu
#define MENU_ACCENT    0xFF8A1FFFu
#define MENU_ACCENT2   0xE25D00FFu
#define MENU_INK       0x140800FFu
#define MENU_SHADOW    0x2A5A80FFu
#define MENU_TINT      0x2A5A80FFu
