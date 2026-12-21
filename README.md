<div align="center">

# ReBuriki

**Buriki One, rebuilt for Windows.**<br>
An unofficial PC version of SNK's 1999 Hyper Neo Geo 64 arcade fighter.

[![Latest release](https://img.shields.io/github/v/release/QuietClubGames/ReBuriki?label=download&style=for-the-badge&color=e8a33d)](../../releases/latest)
[![Downloads](https://img.shields.io/github/downloads/QuietClubGames/ReBuriki/total?style=for-the-badge&color=4c8bf5)](../../releases)
![Windows](https://img.shields.io/badge/Windows-10%20%2F%2011-0078D6?style=for-the-badge&logo=windows&logoColor=white)
[![Licence](https://img.shields.io/badge/licence-MIT%20%2B%20MAME's-6e7781?style=for-the-badge)](LICENSE.md)

**[Download](../../releases/latest)** · [Install](#install) · [How to play](#how-to-play) · [The menu](#the-menu) · [Save states](#save-states) · [Controls](#controls) · [Playing online](#playing-online-experimental) · [Troubleshooting](#troubleshooting) · [FAQ](#faq)

<img src="docs/images/fight.png" alt="A fight in widescreen with enhanced graphics" width="820">

</div>

> [!IMPORTANT]
> ReBuriki does **not** include the game. You need your own legally obtained copies of two arcade ROM sets, as
> MAME names them: `buriki.zip` (Buriki One, rev. B) and `hng64.zip` (the Hyper Neo Geo 64 system ROMs). Setup
> builds the game from them on your PC. The download contains only ReBuriki's own code and the open-source
> tools it uses.

> [!TIP]
> **The pause menu:** press **Tab** or **Esc** (on a controller, **Back + Start**). **LB** / **RB** (**Q** / **E**)
> change the tab, up / down and left / right change the settings, **B** / **Esc** goes back to the game. The
> mouse can work it too (System > Menu mouse). **Save states:** F5 saves, F8 loads (Back + RB / Back + LB on a controller).
> What's new in each version: [release notes](docs/RELEASE_NOTES.md).

## Contents

- [What ReBuriki adds](#what-reburiki-adds)
- [The game](#the-game)
- [What you need](#what-you-need)
- [Install](#install), [update](#updating) and [uninstall](#uninstalling)
- [How to play](#how-to-play)
- [The menu](#the-menu)
- [Picture and graphics](#picture-and-graphics)
- [Save states](#save-states)
- [Controls](#controls)
- [Arcade settings, and Silber](#arcade-settings-and-silber)
- [Playing online (experimental)](#playing-online-experimental)
- [Your files](#your-files)
- [Troubleshooting](#troubleshooting)
- [FAQ](#faq)
- [Known gaps](#known-gaps)
- [For developers](#for-developers)
- [About and credits](#about-and-credits)

## What ReBuriki adds

| | |
|---|---|
| **Sharper 3D** | The fighters are redrawn on your graphics card at your screen's resolution, with smooth edges and textures. Or keep the original picture (F9 switches). |
| **Widescreen** | Fights fill a 16:9 screen, up to 21:9, with more of the arena at the sides. The health bars can stay where the arcade put them or sit at the screen edges. |
| **Your screen, your way** | Window, borderless or exclusive full screen; 4:3, stretched or pixel-perfect scaling; sharp, smooth, scanlines, or the look of an arcade monitor (**CRT**, flat or curved). |
| **English or Japanese** | Choose the board's region from the menu. |
| **Controllers** | Most controllers for two players (Xbox, PlayStation, Switch, 8BitDo, Saturn and Genesis adapters, arcade sticks), with control schemes made for this game (move on the left stick, attack on the right, a guard button, A selects), a fully custom scheme, keyboard, and remapping for both. |
| **Save states** | Eight slots with a picture of each moment. Quick save F5, quick load F8, undo a load with F4; on a controller, hold Back with a bumper. They survive quitting the game. See [Save states](#save-states). |
| **A pause menu** | Everything above in one place, with a controller, the keyboard or the mouse; hold one button to peek at the game behind it. See [The menu](#the-menu). |
| **Runs on weaker PCs** | Auto quality steps down by itself if your graphics card can't keep up, and Low suits handheld PCs such as the Steam Deck. See [Picture and graphics](#picture-and-graphics). |
| **Arcade settings** | Free play, difficulty, attack power, timer speed and more from an in-game menu, plus an option to have the hidden fighter Silber from the start. |
| **Online play (experimental)** | Two players over the internet or a home network, with rollback so it stays responsive on an ordinary connection. See [Playing online](#playing-online-experimental). |
| **Native** | Not an emulator: the arcade code is recompiled into a Windows program. |

<div align="center">
<img src="docs/images/fight2.png" alt="A knock-down in widescreen with enhanced graphics" width="400"> <img src="docs/images/demo.png" alt="Ryo Sakazaki in the attract demo, enhanced graphics" width="400">
</div>

## The game

*Buriki One: World Grapple Tournament '99 in Tokyo* is a 3D fighting game SNK released in arcades in 1999
on its Hyper Neo Geo 64 board. Each fighter stands for one
fighting style, and the select screen lists them by style: Total Fighting, Karate, Muay Thai, Tae Kwon Do,
Wrestling, Sumo Wrestling, Boxing, Judo, Professional Wrestling, Aikido and Tai Chi. A twelfth, Silber
("Original Karate"), is hidden.

It also controls unlike other fighting games: two **buttons** move your fighter and the **stick** attacks.

<div align="center">
<img src="docs/images/select.png" alt="The player select screen" width="480">
</div>

## What you need

- 64-bit Windows 10 or 11.
- A graphics card with Direct3D 11. Without one the game still runs, with the original picture and no
  pause menu.
- Your own `buriki.zip` and `hng64.zip` (see the note at the top).
- About 500 MB of free disk space while installing. The installed game takes about 62 MB.
- For a controller: almost any USB or Bluetooth pad or stick. The keyboard always works.

## Install

1. Download **`ReBuriki-Setup.zip`** from the [latest release](../../releases/latest) and unzip the whole
   folder anywhere.
2. Run **`Setup.exe`**.
3. Choose your `buriki.zip` and `hng64.zip` and where to install, then press **Install**. If the two zips
   are next to `Setup.exe` or in your Downloads folder, Setup finds them itself.

Setup checks the ROMs, builds the game from them on your PC and adds desktop and Start menu shortcuts and an
entry in Windows' **Apps & features** list (untick any of the three boxes for what you don't want). It keeps a copy
of your two zips in the install's `roms` folder and the game reads its ROMs straight from them, so nothing is
unpacked. It takes a minute or two on a recent PC. No administrator rights are needed and nothing is downloaded:
everything Setup uses is in the folder you unzipped, which you can delete afterwards.

Any MAME version's sets work as long as they are complete: Setup finds the files it needs by checksum,
whatever they are named. `hng64.zip` must include the I/O board file `tmp87ph40an.bin`, which MAME sets have
had for some years.

> [!NOTE]
> Setup isn't code-signed, so Windows may show **"Windows protected your PC"**. Choose **More info**, then
> **Run anyway**. If your antivirus blocks `Setup.exe`, that is an automatic guess about new, unsigned
> programs: allow it in the antivirus's history list and run Setup again. Please don't turn your antivirus off.

### Updating

Download the new `ReBuriki-Setup.zip` and install into the same folder as before. Your settings, controls
and the arcade's saved records are kept.

### Uninstalling

**Windows Settings → Apps → ReBuriki (Buriki One PC port) → Uninstall**, or run `Uninstall.exe` in the
install folder (the only way if you unticked **Apps & features entry** in Setup). It asks whether to keep your
settings (and save states), and removes only the game's own files.

## How to play

1. Start the game from its shortcut. It boots like the arcade machine, into the title and demo screens.
2. **Insert a coin**, then press **Start**. With **Free play** on (menu, System section), Start alone is enough.
3. Choose your fighter with the stick and confirm with **Select** (A on a controller, Z on the keyboard).
4. In a fight, **step** left and right to close in or back off, **attack** with the stick, and **guard**
   by holding both step buttons or the Guard button.

A second player can join at any time by putting in a coin and pressing their Start, as in the arcade.

To see the commands on screen while you play, turn on **Move commands on screen** (menu, System section). It is
the arcade's own "COMMAND DISP." option.

## The menu

<img src="docs/images/menu_list.png" alt="The pause menu: the sections as tabs across the top, the Picture settings on the right" width="420" align="right">

Press **Back + Start** together on a controller (View + Menu on newer Xbox pads), or **Tab** / **Esc** on the
keyboard. The game pauses while the menu is open. The sections are tabs in a black band across the top; the
chosen section's settings are in a panel on the right, over a faint picture of one of the game's
fighting-style portraits (a different one each time, made from your ROMs); a bar along the bottom shows which
buttons do what.

| | Controller | Keyboard | Mouse (System > Menu mouse) |
|---|---|---|---|
| Change the tab | LB / RB | Q / E | Click the tab |
| Choose a setting | Up / down | Up / down | Point at it |
| Change it | Left / right, or A | Left / right, or Enter | Click it (‹ › step a value) |
| Back to the game | B or Start | Esc or Tab | Right click, or click RESUME |
| Peek at the game (hold) | Y | P | Middle button |
| Open the menu | Back + Start | Tab or Esc; arcade cabinet: Coin + Start (5 + 1, player 2: 6 + 2) | |

**Arcade cabinets** (whose buttons send only the game's keys, no Esc or Tab): press a player's **Coin and Start
keys together** to open the menu. Coin on its own still adds a credit when you let go of it, and Start on its own
starts as usual.

Hold **Y** (**P** on the keyboard, the middle mouse button with Menu mouse on) to **peek**: the menu fades away
and the paused game shows full size with the settings as they are now, with a small tag at the top for a moment;
let go and the menu comes back where it was. (Not on the Save states page, where Y deletes.)

Prefer the menu as it was before 0.1.6? **System > Menu style** also has **Two steps** (the sections down a strip
on the left: choose one, A to go in, B to come back) and **Quick** (the same strip, LB / RB change the section and
the settings are chosen straight away).

<br clear="right">

<img src="docs/images/menu.png" alt="The Picture page, with the screen filter's preview card" width="400"> <img src="docs/images/peek.png" alt="Peek: the menu faded away, the paused fight full size through the CRT filter" width="400">
<img src="docs/images/sound.png" alt="The Sound page: sound in the background and sound output" width="400"> <img src="docs/images/system.png" alt="The System page: pause in the background, Menu style, Menu mouse" width="400">
<img src="docs/images/quit.png" alt="The Quit box" width="400">

*Left to right: choosing a screen filter shows the paused fight through it on a big card; holding Y (P) to peek;
the Sound page; the bottom of the System page; the Quit box.*

| Section | What's there |
|---|---|
| **Resume** | Straight back to the game |
| **Save states** | Eight save-state slots with pictures and dates: Enter (A) load, F5 (X) save here (straight away, even over a save), Delete (Y) delete (press twice). See [Save states](#save-states) |
| **Picture** | Window / borderless / exclusive full screen, window size, monitor, picture shape (4:3, stretch, whole-number, widescreen), where the health bars sit in widescreen, enhanced or original graphics, quality, screen filter (with a preview card showing the paused game close up through it), frame pacing, graphics card, frame-rate counter |
| **Sound** | Volume, mute, sound in the background (on: the game keeps playing its sound while another window is in front; off: it goes quiet), sound output (Automatic, which follows the Windows default, or any of the PC's speakers, headphones, TVs by name; it switches straight away) |
| **Controls** | Control scheme (Modern, Classic, Buttons attack, Custom); then in four groups: change any key or controller button, up to three buttons per control, what each stick does, stick dead zone, restore defaults; the save state keys and buttons |
| **System** | Unlock Silber, free play, language / region (applies after a restart); the arcade operator's settings: difficulty, attack power and timer speed (1 player and versus), continue, replay, blood, move commands on screen, sound in the title demo; the arcade's operator menu; pause in the background (off by default; on: the game stands still while another window is in front, never during online play); Menu style (Tabs, the default; Two steps; Quick); Menu mouse (off by default) |
| **Online** | Experimental. Host a game, join one by address, input delay, this PC's address, leave |
| **Quit** | A small box: back to the game, restart the game, or quit to the desktop |

## Picture and graphics

<img src="docs/images/quality.png" alt="The Picture page with Quality set to Low" width="420" align="right">

All of this is in the menu's Picture section.

- **Graphics: Enhanced or Original arcade.** Enhanced redraws the 3D fighters on your graphics card at high
  resolution. Original is the arcade board's own 512×448 picture. **F9** switches while you play.
- **Quality.** Auto starts at your screen's resolution with smooth edges and steps down by itself (less edge
  smoothing, then a lower resolution) if your graphics card can't keep full speed. **Low** is the arcade's own
  resolution with no edge smoothing, for handheld PCs and older laptops. The other fixed settings run from
  Performance (2×) to Extreme (8×).
- **Picture shape.** Arcade 4:3, stretch to fill, 4:3 at a whole-number scale, or **Widescreen**.
  Widescreen shows more of the arena at the sides in fights, up to 21:9; the title, the select screens and
  other flat screens stay 4:3. It needs Enhanced graphics.
- **Widescreen display.** Where the health bars and the boxes at the top sit in a widescreen fight: where
  the arcade put them, or out at the edges of the screen.
- **Screen filter.** Sharp pixels, smooth scaling, simple scanlines, or the look of an arcade monitor: **CRT**
  (glowing lines and the screen's colour stripes) or **CRT (curved)**, bent like the tube's glass.
- **Frame pacing.** Arcade speed is the board's own 59.43 frames a second. Display vsync is smoother on a
  60 Hz screen but about 1% fast.
- **Display mode.** Window, borderless full screen (alt-tab stays instant) or exclusive full screen.
  **Alt+Enter** or **F11** also switch.
- **Graphics card.** For PCs with more than one: which one draws the game. It changes straight away; if the
  chosen card can't be used, the game stays on the one before and says so.

<br clear="right">

<div align="center">
<img src="docs/images/low_vs_auto.png" alt="The same moment close up: Low quality on the left, Auto on the right" width="820">
</div>

*The same moment close up: **Low** (left) has the arcade's own resolution and visible steps along the edges;
**Auto** (right) on a graphics card that keeps up is sharp and smooth.*

| Key | Does |
|---|---|
| Alt+Enter or F11 | Window / full screen |
| F9 | Enhanced graphics on / off |
| F2 | The arcade's Test button (operator menu) |
| F5 / F8 | Quick save / quick load ([Save states](#save-states)) |
| 9 | The arcade's Service button |

## Save states

<img src="docs/images/saves.png" alt="The Save states page with three slots filled" width="420" align="right">

Save the game at any moment and come back to it later, even after quitting. There are eight slots; the
**Save states** section of the menu shows each with a picture of the moment and the date it was saved.

| | Keyboard | Controller |
|---|---|---|
| Quick save in the chosen slot | F5 | Back + RB |
| Quick load the chosen slot | F8 | Back + LB |
| Choose the slot | F6 / F7 | Back + D-pad left / right |
| Undo the last load (again puts it back) | F4 | Back + LT |
| Open the menu's Save states section | F1 | Back + Y |

In the Save states section: **A** (Enter) loads, **X** (F5) saves the paused moment in that slot, **Y** (Delete) deletes. Saving over a
filled slot replaces it straight away; deleting asks for a second press. While Back is held, the game doesn't see the D-pad, the bumpers, LT, Y
or Start; Back let go on its own still puts in a coin. All of these keys and buttons can be changed:
Controls section, **Show: Save states** (pads without a Back button can hold Start or a stick click instead).

Save states are kept in the `saves` folder and are off during online play. After an update, older save states
show as "Older version: can't load".

<br clear="right">

## Controls

The game calls its two buttons L and R. In a fight they step left and step right, and held together they
raise your guard. On the arcade cabinet they also confirm on the game's own screens, such as choosing your
fighter. ReBuriki treats stepping, guarding and confirming as separate controls, so a trigger doesn't pick a
fighter and A doesn't step.

The first controller connected is player 1 and the second is player 2. Controllers are read through SDL and
its community list of thousands of pads, so most (Xbox, PlayStation, Switch, 8BitDo, Saturn and Genesis USB
adapters, arcade sticks) have their buttons in the right places. A pad that isn't on the list joins when you
first press one of its buttons; set its buttons in the Controls section if they aren't where you want them.
Pads with no Back button (Saturn, Mega Drive / Genesis): **Start** also puts in a coin (press it twice to start
a game), and holding **Start** for a second opens the menu.

### Controller schemes

A controller comes with three ready-made **control schemes** (menu, Controls section), and **Custom**, your own:

| | Modern (default) | Classic | Buttons attack |
|---|---|---|---|
| **In a fight** | | | |
| Step left / right | Left stick, or LT / RT | LT, LB / RT, RB | Left stick, or LT / RT |
| Attack | Right stick, or D-pad | Either stick, or D-pad | Y, A, X, B (up, down, left, right), right stick or D-pad |
| Guard | LB, RB or X | X, or both triggers | LB or RB |
| **On the game's screens** | | | |
| Move the cursor | Either stick, or D-pad | Either stick, or D-pad | Either stick, or D-pad |
| Select / other button | A / B | A / B | A / B |
| **The cabinet** | | | |
| Start / insert coin | Start / Back | Start / Back | Start / Back |
| Menu | Back + Start | Back + Start | Back + Start |
| Save states | Back + RB, LB, D-pad, LT or Y | Back + RB, LB, D-pad, LT or Y | Back + RB, LB, D-pad, LT or Y |

- **Modern** plays like a modern game: move with the left stick, attack with the right.
- **Classic** keeps the stick for attacks, as on the cabinet.
- **Buttons attack** is for players who would rather press buttons than flick a stick.
- **Custom** is whatever you set. Change anything about the controller and the scheme becomes Custom,
  starting from the scheme you were on. Custom is remembered, so you can try another scheme and come back.

Each player has their own scheme.

### Keyboard

The keyboard is the same in every scheme:

| | Player 1 | Player 2 |
|---|---|---|
| Stick (attacks, and the cursor) | Arrow keys | R F D G (up, down, left, right) |
| Step left / right (and select / other on screens) | Z / X | A / S |
| Guard | Space, or Z and X together | A and S together |
| Start / insert coin | 1 / 5 | 2 / 6 |
| Buttons 3 and 4 (spare) | C, V | Q, W |
| Menu | Tab or Esc, or Coin + Start together (5 + 1) | Coin + Start together (6 + 2) |
| Save states | F5 save, F8 load, F6 / F7 slot, F4 undo load, F1 the Save states section | |

### Changing controls

<img src="docs/images/controls.png" alt="The Controls section, with the controller's button hints along the bottom" width="420" align="right">

In the menu's Controls section, **Show** switches between four groups: in a fight; the game's screens and the
cabinet; sticks; save states. Choose a control and press Enter (A on a controller) to open its box:

- Press a controller button to add it, and again to take it off. A control can have up to three.
- Press a key to make it the keyboard key.
- The same key or button can be on several controls.
- Esc closes the box. With only a controller, it closes by itself after a few seconds.

In the sticks group, each stick can **step left and right**, **attack**, or be switched **off**, and you
can set how far a stick must move before it counts. **Restore defaults** puts both players back on the
Modern scheme and the original keys.

In the save states group, each action has a key and a controller button. The button can be on its own or
held with the **Hold button** (Back by default; Start or a stick click for pads without Back).

<br clear="right">

## Arcade settings, and Silber

The arcade machine had an operator's menu for the owner of the cabinet. ReBuriki puts its settings in the
pause menu, and keeps them in the arcade's own save memory, so they agree with the original menu.

- **Free play** (System section). On: Start alone begins a game. Off: insert a coin first.
- **Further down the System section:** difficulty; attack power and timer speed, separately for one player and versus; continue;
  the slow-motion replay; blood; move commands on screen; sound in the title demo. They apply from the next
  fight.
- **Language / region** (System section). Japan (Japanese), USA or World (English). The board reads it at power
  on, so it applies after a restart.
- **The arcade's operator menu** itself is still there: System section, near the bottom, or F2. It has the input and sound
  tests and the bookkeeping.

**Silber**, the final boss, is the hidden twelfth fighter: "Original Karate", at the bottom of the style
list. With **Unlock Silber** on (System section, on by default) he can be picked from the start. Turn it off to
earn him the arcade's way; what you have earned is kept either way.

## Playing online (experimental)

**This part is experimental.** It has been tested thoroughly with two copies of the game on one PC,
through simulated slow and unreliable connections, and the two stayed in step every time. It has not
yet been played much between two real PCs over the internet. It connects the two players' PCs directly:
there is no server, lobby or matchmaking, so you arrange a game with someone yourselves. Nothing here
affects ordinary play. If something goes wrong, please report it with `buriki.log` from both players
(see [Troubleshooting](#troubleshooting)); the game writes a line there if the two sides ever disagree.

Two players, each on their own PC with their own copy of ReBuriki. One hosts and is player 1; the other
joins and is player 2. Each of you plays with your own Player 1 keys or first controller.

1. **Host:** open the menu, go to **Online**, choose **Host a game**. The game restarts and shows a
   waiting screen with your address.
2. **Joiner:** on the Online page choose **Address to join**, type the host's address (Enter to start
   typing, Ctrl+V pastes), then **Join a game**.
3. The game starts from power on for both of you, with the host's settings: free play, difficulty and
   the other rules, and whether Silber is unlocked. Put in a coin (unless free play is on), press Start,
   and the second player pressing Start is the arcade's "here comes a new challenger".

To stop, either player chooses **Leave the online game** (or closes the game). The other is told, and
both go back to ordinary play.

Things to know:

- **Same network** (two PCs at home): the joiner types the address the host's waiting screen shows.
- **Over the internet:** the joiner needs the host's public address (the host can search the web for
  "what is my IP"), and the host's router must forward **UDP port 7600** to the host's PC. A virtual-LAN
  tool such as Tailscale, ZeroTier or Radmin VPN avoids the router setup: both install it and the joiner
  types the host's address in that tool.
- **Windows Firewall** asks the first time you host. Choose Allow.
- **Both players need the same Language / region** (System section) and the same game files and version of
  ReBuriki. If not, the joiner is told so and nothing starts.
- **Pausing pauses both.** While one player has the menu open, the other sees "Waiting for the other
  player".
- **Input delay** (Online page, the host's choice): the number of frames before the game sees a button
  press. 2 suits most connections. Raise it if the picture often jumps; lower it on a very good
  connection.
- With the frame-rate counter on (Picture section), the ping is shown next to it.
- The joiner's own arcade save memory is not touched; the host's is used and kept.

<details>
<summary><b>How it works, briefly</b></summary>

Both copies run the whole game from power on with the same settings, and send each other only their button
presses. Each plays your own presses a couple of frames late (the input delay), which is usually enough for
the other player's to arrive in time. When they are late, the game carries on with a guess; if the guess
was wrong, it goes back to its saved state from that moment and replays the frames since, in a few
thousandths of a second. That is "rollback". Once a second the two copies compare a fingerprint of the
game's memory, to be sure they are still playing the same game.
</details>

## Your files

The game keeps everything in its install folder. It sends nothing over the internet except, in an online
game, your button presses to the other player.

| File | What it is |
|---|---|
| `settings.ini` | The pause menu's settings |
| `controls.ini` | Keys, controller buttons and schemes. It can be edited by hand; the comments at its top explain it |
| `nvram.bin` | The arcade's own save memory: operator settings, records, what you have unlocked |
| `saves\` | Your save states (`slot1.state` ... `slot8.state`, and `undo.state` for undoing a load). Save states from an older version of the game can't be loaded |
| `buriki.log` | What happened in the last run. `buriki.old.log` is the run before |
| `setup.log` | What Setup did |
| `roms\` | Setup's copies of your `buriki.zip` and `hng64.zip`, which the game reads its ROMs from, and `zips.txt`, its list of where each file is |

To start completely fresh, delete `settings.ini`, `controls.ini`, `nvram.bin` and the `saves` folder while the game
is closed.

## Troubleshooting

<details>
<summary><b>Setup says a ROM file is missing or wrong.</b></summary>

Setup names the file. `buriki.zip` must be the rev. B set, and `hng64.zip` must include the I/O board file
`tmp87ph40an.bin`: older MAME sets don't have it. Both must be complete; the names inside don't matter.
</details>

<details>
<summary><b>Windows or my antivirus stops Setup.</b></summary>

Setup isn't code-signed. On "Windows protected your PC" choose **More info**, then **Run anyway**. If an
antivirus removed `Setup.exe` or a file in the `files` folder, restore it from the antivirus's history and
allow it, then run Setup again. Unzipping the download again also brings the files back.
</details>

<details>
<summary><b>The picture looks wrong, or the 3D is missing.</b></summary>

Press **F9** to switch between Enhanced and Original graphics. If Original looks right and Enhanced doesn't,
update your graphics driver, and please report it with `buriki.log`. On a PC with two graphics cards, try
the other one (Picture section, Graphics card; it changes straight away).
</details>

<details>
<summary><b>The game runs slowly or stutters.</b></summary>

Set **Quality** to Auto (Picture section): it starts sharp and steps down by itself if your graphics card can't
keep full speed. On a handheld PC or an older laptop, choose **Low**: the arcade's own resolution with no edge
smoothing. Original graphics (F9) is lighter still. Turn on the frame-rate counter to see the speed: it should
read about 59 or 60. If Frame pacing is on Display vsync and your screen is not close to 60 Hz, use Arcade
speed. If it is still slow, please report it with `buriki.log`: every 10 seconds it notes the speed and how
long the processor and the graphics card took for each frame.
</details>

<details>
<summary><b>Steam Deck and Linux.</b></summary>

ReBuriki is made for Windows, but runs through Steam's Proton. Add `Setup.exe` to Steam as a non-Steam game,
force a Proton version in its Compatibility settings and install; then do the same for `ReBuriki.exe` in the
install folder. On the Deck, set **Quality** to Low (or keep Auto), use borderless full screen, and on the OLED
model set the screen to 60 Hz in the Performance menu so the game's 59.43 frames a second show evenly. Not
tested on a Deck by us: reports and logs welcome.
</details>

<details>
<summary><b>The pause menu doesn't open.</b></summary>

The menu is drawn with Direct3D 11. On a PC without it the game falls back to a plain picture and the menu
can't be shown. `settings.ini` and `controls.ini` can still be edited by hand.
</details>

<details>
<summary><b>My controller doesn't work, or the buttons are odd.</b></summary>

ReBuriki reads most controllers. A pad that isn't on SDL's list of known controllers only counts once you
press one of its buttons. The Controls section shows whether each player's controller is connected and its
name. If `SDL2.dll` is missing from the install folder, only Xbox-style controllers work: run Setup again. If the buttons aren't what you expect, choose a **Control scheme** there,
or **Restore defaults**.
</details>

<details>
<summary><b>There is no sound.</b></summary>

Check Volume, Mute and Sound output in the Sound section, and that Windows is playing to the right device. The title demo is
silent if "Sound in the title demo" is off (System section).
</details>

<details>
<summary><b>Online: the joiner gets "no answer".</b></summary>

- The host must be on the waiting screen before the joiner joins.
- On the same network, use the address on the host's waiting screen.
- Over the internet, use the host's public address, and the host's router must forward UDP port 7600 to
  the host's PC, or both use a virtual-LAN tool.
- The host must have allowed the game through Windows Firewall.
</details>

<details>
<summary><b>Online: "the two players' games differ".</b></summary>

Both players need the same Language / region (System section), the same ROM sets and the same version of
ReBuriki.
</details>

<details>
<summary><b>Reporting a problem.</b></summary>

Open an [issue](../../issues) and attach `buriki.log` from the install folder (the previous run's is
`buriki.old.log`), and `setup.log` if the problem was with installing. For an online problem, the log from
both players helps.
</details>

## FAQ

<details>
<summary><b>Is this an emulator?</b></summary>

No. ReBuriki is a *static recompilation*: a tool translates the arcade game's MIPS processor code into C,
which is compiled into a native Windows program, with the arcade hardware (graphics, sound, inputs) replaced
by portable code. This happens on your PC when you install, from your own ROMs.
</details>

<details>
<summary><b>Which ROMs do I need?</b></summary>

The MAME sets `buriki.zip` (Buriki One: World Grapple Tournament '99 in Tokyo, rev. B) and `hng64.zip` (the
Hyper Neo Geo 64 system ROMs). Please don't ask where to get them.
</details>

<details>
<summary><b>Why does Setup build the game instead of just installing it?</b></summary>

Because the game's program belongs to its owners, ReBuriki can't ship it in any form. So the download holds
only ReBuriki's own code and the tools, and the translation of the game's code happens on your PC from your
own ROMs. Nothing made from the game is ever distributed.
</details>

<details>
<summary><b>How do I play as Silber?</b></summary>

He is the twelfth style, "Original Karate", at the bottom of the list on the player select screen. The menu's
"Unlock Silber" option (System section) is on by default. Turn it off to earn him the arcade's way; what you have
earned is kept either way.
</details>

<details>
<summary><b>Can two people play on one PC?</b></summary>

Yes: two controllers, a controller and the keyboard, or both on the keyboard. The second player puts in a
coin and presses Start.
</details>

<details>
<summary><b>Does online play need an account or a server?</b></summary>

No. The two PCs connect directly to each other. That is also why there is no lobby: you arrange a game with
someone yourselves.
</details>

<details>
<summary><b>Where are my settings saved?</b></summary>

In the install folder: `settings.ini` (menu settings), `controls.ini` (keys and buttons) and `nvram.bin` (the
arcade's own settings and records). Save states are in the `saves` folder. See [Your files](#your-files).
</details>

<details>
<summary><b>What do I need to run it?</b></summary>

64-bit Windows 10 or 11 and a graphics card with Direct3D 11. Without one the game falls back to the original
picture.
</details>

## Known gaps

- The sound chip's echo effect isn't reproduced. The game uses it, but how the chip does it isn't
  documented, and no emulator has it yet.
- Online play is experimental and connects directly: no lobby, and over the internet the host needs a
  forwarded port or a virtual-LAN tool.
- Setup isn't code-signed, so Windows warns about it.
- Windows only.

Everything else is believed to match the arcade. Reports are welcome.

## For developers

- [docs/DEVELOPING.md](docs/DEVELOPING.md): building from source, the tools, the test options.
- [NOTES.md](NOTES.md): the project's working diary: what was found in the game and the hardware, what was
  measured, and why things are the way they are.
- [docs/RELEASE_NOTES.md](docs/RELEASE_NOTES.md): what each release contains.

The repository contains no game data and nothing made from the game.

## About and credits

ReBuriki was made with Claude, Anthropic's AI model.

It stands on other people's work:

- **[MAME](https://www.mamedev.org/)** and its Hyper Neo Geo 64 driver. The parts of ReBuriki that stand in
  for the arcade hardware are ports of MAME code; [LICENSE.md](LICENSE.md) lists each one with its authors.
- **[N64Recomp](https://github.com/N64Recomp/N64Recomp)** by Wiseguy, the tool that translates the game's
  processor code.
- **[ReLayer](https://github.com/QuietClubGames/ReLayer)**, the sister project for Fighting Layer, whose
  front end and installer this one grew from.

The licences are in [LICENSE.md](LICENSE.md): the project's own code is MIT, and the parts ported from MAME
keep MAME's licences. They cover ReBuriki only, not the game.

<sub>ReBuriki is a fan project, not affiliated with or endorsed by SNK. Buriki One and Hyper Neo Geo 64 are
trademarks of their owners.</sub>
