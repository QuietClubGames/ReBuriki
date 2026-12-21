# ReBuriki release notes

## 0.1.9

Setup and the size on disk. The game itself plays exactly as before.

- **An "Apps & features entry" box in Setup**, next to the two shortcut boxes. Untick it and Setup writes
  nothing to the Windows registry, so ReBuriki doesn't appear in Windows' list of installed apps. To uninstall
  it then, run `Uninstall.exe` in the game folder (it is always there now). (`Setup.exe /noregister` starts
  with the box unticked.)
- **The game reads its ROMs straight from your zips:** Setup keeps a copy of `buriki.zip` and `hng64.zip` in the
  install's `roms` folder instead of unpacking them, so the installed game takes about 62 MB instead of 176 MB.
  Updating an older install removes the unpacked files.
- Uninstalling also removes the controller files (`SDL2.dll`, `gamecontrollerdb.txt`).

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.
(Save states made with 0.1.8 show as "Older version" and can't be loaded: each version of the game has its own.)

## 0.1.8

- **Coin + Start opens the pause menu** on the keyboard, for arcade cabinets whose buttons send only the game's
  keys (no Esc or Tab): press a player's Coin and Start keys together (5 + 1, player 2: 6 + 2). Coin on its own
  still adds a credit when you let go of it, and Start on its own starts as usual. Controllers already had
  Back + Start.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.
(Save states made with 0.1.7 show as "Older version" and can't be loaded: each version of the game has its own.)

## 0.1.7

Three things asked for on GitHub. The game itself plays exactly as before.

- **The pause menu works with your game buttons too** (for arcade cabinets): the stick moves, **Select** chooses,
  **Other button** goes back, **Move left / Move right** (or Button 3 / 4) change section and **Start** returns to
  the game. With the default keys that is Z to choose, X to go back, C / V for the sections. The usual menu keys
  (arrows, Enter, Esc, Q / E) work as before. **System > Game buttons in the menu** switches it off.
- **Shared buttons** (Controls > Show: In a fight): a key or button put on two controls now does one job at a
  time. A button on both an attack and Guard attacks without guarding, and a button on both a stick direction and
  Select only confirms on the game's screens (in the **Buttons attack** scheme, A and B no longer move the cursor
  as they confirm). **Attack and guard** brings back both at once.
- **Other keyboard layouts** (AZERTY, QWERTZ...): the default keys are now the ones in the same places as on a US
  keyboard, and symbol keys show the character your keyboard has on them. Start and Insert coin can be changed
  for both players as before. Controls you have already set are not touched.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.
(Save states made with 0.1.6 show as "Older version" and can't be loaded: each version of the game has its own.)

## 0.1.6

- **A new look for the pause menu, Tabs, now the default:** the sections are tabs across the top (LB / RB, or
  Q / E, change them; the mouse clicks them), the settings are chosen straight away with up / down and left /
  right, and B (Esc) goes back to the game. The fighter's picture sits faded behind the settings, and the screen
  filter's preview card is twice the size.
- Everyone starts on Tabs once after updating, whatever menu style was chosen before. **System > Menu style**
  still has **Two steps** and **Quick**, and keeps your choice from then on.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.
(Save states made with 0.1.5 show as "Older version" and can't be loaded: each version of the game has its own.)

## 0.1.5

- **Saving over a filled slot no longer asks first** (Save states page): X (F5) saves straight away and replaces
  what was there. Deleting (Y / Delete) still asks for a second press, and quick save is unchanged.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.
(Save states made with 0.1.4 show as "Older version" and can't be loaded: each version of the game has its own.)

## 0.1.4

What changed since 0.1.3: a new pause menu, save states with pictures, and Enhanced graphics that copes with
weaker graphics cards (Steam Deck, older laptops). The game itself plays exactly as before.

**The pause menu** (Tab or Esc; on a controller Back + Start)

- **A new pause menu**, the same as ReFury's: the sections are listed down a slanted black strip on the left
  (Resume, Save states, Picture, Sound, Controls, System, Online, Quit), over a faint picture of one of the
  fighters in steel blue, and the chosen section's settings are in a panel on the right. A bar along the bottom
  shows which keys or buttons do what.
- **The menu works in two steps:** choose a section with up / down (its settings show dimmed on the right),
  press **A** (Enter, or right) to go in, change things, and **B** (Esc) to come back to the sections. B on the
  sections, or Start (Tab) anywhere, goes back to the game. LB / RB (Q / E) still jump between sections as a
  shortcut. Prefer the old way? **System > Menu style: Quick**.
- **Where things went:** Display is now **Picture**, Audio is **Sound**, the old Game and Rules settings and the
  arcade's operator menu are in **System**, and the Saves page is **Save states**. **Quit** opens a small box:
  back to the game, restart the game, or quit to the desktop.
- **Mouse in the menu** (off unless you want it): **System > Menu mouse**. Point and click to choose, click the
  arrows to change a value, right click to go back, the wheel to scroll.
- **Screen filter preview:** while you choose a Screen filter (Picture), a card beside the settings shows the
  paused game close up through that filter.
- **Peek:** hold **Y** (**P** on the keyboard, the middle button with Menu mouse on) in the menu and it fades away so you can see the paused game full
  size with your new settings; let go and the menu is back.
- **Sound output** (Sound): choose which speakers, headphones or TV the game plays on, by the names Windows
  shows, or Automatic to follow the Windows default. It switches straight away.
- **Sound in the background** (Sound, on unless you turn it off): off makes the game quiet while another window
  is in front.
- **Pause in the background** (System, off unless you turn it on): the game stands still while another window is
  in front, and carries on when you come back. Never during online play.

**Graphics**

- **Enhanced graphics on weaker PCs (Steam Deck, older laptops):** a new **Low** quality (menu: Picture) draws
  the 3D at the arcade's own resolution without edge smoothing, and **Auto** now really steps down by itself
  (less edge smoothing, then a lower resolution) when your graphics card can't keep full speed. Enhanced mode
  also no longer draws the 3D a second time, the old way, in the background, which saves the processor work.
  The log notes the speed every 10 seconds, to help with reports of a slow game.
- **Choosing a graphics card takes effect straight away** (menu: Picture, for PCs with more than one), instead
  of after restarting the game. If the chosen card can't be used, the game stays on the one before and says so.

**Save states**

- **Save states: 8 slots with pictures.** Save the game at any moment and come back to it, even after quitting.
  A new **Save states** section in the menu shows each slot with a picture of the moment and the date: Enter (A) loads,
  F5 (X) saves, Delete (Y) deletes (press twice to replace or delete a save). While playing: **F5** quick save,
  **F8** quick load, **F6 / F7** choose the slot, **F4** undoes a load you didn't mean (press it again to go
  back), **F1** opens the menu at the save states. On a controller, hold **Back** (View, Share, −) with RB, LB, D-pad
  left / right, LT or Y. Back on its own still puts in a coin when you let go.
- All of these keys and buttons can be changed: menu, Controls, **Show: Save states**. Pads without a Back
  button can hold Start or a stick click instead.
- Save states are off during online play. They are kept in a `saves` folder next to the game, and Uninstall
  keeps them unless you also delete your settings. After an update, older save states show as "Older version"
  and can't be loaded.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.

> Not yet tried on a Steam Deck. Reports and logs are welcome.

## 0.1.3

- **Most controllers work now**, not only Xbox ones: PlayStation, Switch, 8BitDo, Saturn and Mega Drive / Genesis USB
  adapters (Mayflash, Retro-bit...), arcade sticks. Controllers are read through SDL and its community list of
  thousands of pads, so known ones have their buttons in the right places. A pad that isn't on the list joins
  when you first press one of its buttons (some keyboards also present themselves as a controller; they no longer
  take a player's place). The Controls page shows each controller's name.
- **Pads with no Back button** (Saturn, Mega Drive): Start also puts in a coin (press it twice to start a game),
  and holding Start for a second opens the menu.
- **CRT screen filters** (menu: Display > Screen filter): the look of an arcade monitor, with glowing lines and
  the screen's red, green and blue stripes, flat or curved like the tube's glass.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.

## 0.1.2

One small change:

- **The game's window has its own icon.** The title bar, the taskbar and Alt+Tab showed the plain Windows
  icon; they now show the ReBuriki logo, the same one the shortcuts have.

**Updating:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets and the same
install folder as before. Your settings, controls and the arcade's saved records are kept.

## 0.1.1

One fix:

- **Leaving the arcade's operator menu.** Choosing EXIT on the operator menu (F2, or System in the pause
  menu) left a black screen with the sound still playing, and the game had to be closed by hand. On a real
  cabinet EXIT restarts the machine; ReBuriki now does the same and restarts the game, exactly as
  System > Restart game does. Settings changed in the operator menu are kept.

**Updating from 0.1.0:** download `ReBuriki-Setup.zip`, unzip it and run `Setup.exe` with your two ROM sets
and the same install folder as before. Your settings, controls and the arcade's saved records are kept.

## 0.1.0 (first release)

ReBuriki is an unofficial PC version of Buriki One (SNK, 1999, Hyper Neo Geo 64). It does not include the
game: you need your own legally obtained copies of the MAME sets `buriki.zip` (Buriki One, rev. B) and
`hng64.zip` (the Hyper Neo Geo 64 system ROMs). Setup turns them into a native Windows program on your PC.

**Download:** `ReBuriki-Setup.zip`. Unzip it, run `Setup.exe` and choose your two ROM sets.

What's in it:

- The whole game, running natively: one and two players, the attract mode, the arcade's operator menu and
  its saved settings and records.
- **Enhanced graphics:** the fighters are redrawn at your screen's resolution with smooth edges and textures.
  F9 switches back to the arcade's own picture.
- **Widescreen:** fights fill a 16:9 screen, up to 21:9. Menus and other flat screens stay 4:3. The health
  bars can stay in the arcade's position or move to the screen edges.
- **A pause menu** (Tab / Esc, or Back + Start on a controller): display, audio, controls, game, rules and
  system pages. Its picture is one of the game's ten fighting-style portraits, a different one each time.
- **English or Japanese** by choosing the board's region.
- **Silber**, the hidden twelfth fighter, selectable from the start (it can be turned off).
- **Free play** and the arcade operator's rules (difficulty, attack power, timer speed, continue, replay,
  blood and more) from the menu.
- Xbox-style controllers for two players, keyboard, and remapping for both. Three ready-made controller
  schemes and a fully custom one. The default, Modern, moves on the left stick and attacks on the right,
  with a guard button. Stepping, guarding and selecting are separate controls (on the cabinet two
  buttons did all three), each control can have up to three buttons, and a button can be on several.
- **Online play (experimental)** for two players (menu: Online). One hosts, the other joins by address. It uses
  rollback, so your own moves respond at once and the game corrects itself when the other player's
  arrive late.

Known gaps:

- The sound chip's echo effect is not reproduced (no emulator has it yet).
- Online play connects directly: over the internet the host needs UDP port 7600 forwarded on their
  router, or both players use a virtual-LAN tool. There is no lobby or matchmaking. It has been tested
  thoroughly on one PC with simulated bad connections, and not yet widely between different PCs.
- Setup is not code-signed, so Windows shows "Windows protected your PC" (More info → Run anyway), and an
  antivirus may want you to allow it.

If something goes wrong, please open an issue and attach `buriki.log` from the install folder (the run before
it is `buriki.old.log`), and `setup.log` if the problem was with installing.
