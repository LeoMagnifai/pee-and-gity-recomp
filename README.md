**Pee & Gity Special (Extended)** was created to run a classic 1994 Korean game by Family Production on modern Windows and Linux systems. At the moment, the project runs only on the x86-64 architecture. It is fully playable from start to finish. Created by Vladimir Rustamov and developed on the Claude platform in October-December 2026.

## What do I need to do to play Pee & Gity Special (Extended)?

You need to move all the original game files into the "game" folder. The original MS-DOS title had a Korean and a Taiwanese releases. You can pick either of these, this recompilation is fully compatible with both of the two.

## Table of Contents

- [System Requirements](#system-requirements)
- [Features](#features)
  - [Native Windows and Linux Support](#native-windows-and-linux-support)
  - [Smooth 60 FPS Interpolated Rendering](#smooth-60-fps-interpolated-rendering)
  - [Save and Load System](#save-and-load-system)
  - [Multi-Language Localization](#multi-language-localization)
- [Changes from the Original MS-DOS Version](#changes-from-the-original-ms-dos-version)
  - [Gameplay & Combat](#gameplay--combat)
  - [Enemy & Boss AI Fixes](#enemy--boss-ai-fixes)
  - [Menus, Progression & QoL](#menus-progression--qol)
  - [Visuals, Cutscenes & Presentation](#visuals-cutscenes--presentation)
- [Controls and Command-Line Options](#controls-and-command-line-options)
- [Credits and Libraries Used](#credits-and-libraries-used)

---

## System Requirements

Because *Pee & Gity Special: Extended* renders the original 320×200 256-color framebuffer using SDL2, it runs effortlessly on virtually any modern PC:

- **Windows:** Windows 10 or Windows 11 (64-bit)
- **Linux:** Any modern 64-bit Linux distribution with SDL2 (`libsdl2-2.0`)
- **Hardware:** Any x86-64 CPU and basic SDL2 and DirectX 9 compatible GPU/display driver. 

---

## Features

### Native Windows and Linux Support
Runs natively as a 64-bit executable with a resizable window (default 3× integer scale) and instant fullscreen toggling via `F11`.
### Smooth 60 FPS Interpolated Rendering
The original MS-DOS release coupled game logic and rendering at roughly 10 updates per second, causing visibly choppy camera scrolling whenever characters walked or ran. This port keeps the original fixed logic tick rate (10 Hz by default) while smoothly interpolating camera movement, heroes, enemies, projectiles, and items at a true **60 FPS**. Sprite animation frames continue to advance at their authentic original cadence.

*Note: You can fine-tune the simulation tick rate via `--tick <ms>` (default `100`) or revert character movement speed to the exact original DOS pacing with `--boost 1.0`.*

### Save and Load System
Play at your own pace with an in-game `Esc` menu featuring **Save and Load slots**. Saves preserve your stage progress along with your score, special orbs, and power gauge as of the start of the stage, accessible directly from `LOAD GAME` on the title screen.

### Multi-Language Localization
This project features full UI localization in menus and selectable cutscene subtitles in **English** (default), **Korean**, and **Chinese**.



---

## Changes from the Original MS-DOS Version

While this port strives to preserve the charm of the 1994 original, numerous deliberate improvements and bug fixes were made to modernize gameplay and address rough edges in the original DOS release.

### Gameplay & Combat
- **+16% Player Movement Speed:** Walking, running, sliding, and jumping displacement is increased by 16% by default using fractional sub-pixel accumulation for smooth pacing. Attacks, grabs, knockdowns, and enemy speeds retain their original timing so combat balance stays intact. Use `--boost 1.0` to play at original DOS speed.
- **Immediate Movement After Attacks:** Removed the ~0.5–0.7 second input lockout that previously froze the player in place during combo-wait windows. You can now move immediately during pauses between combo hits while still continuing a combo chain if you press Attack while moving.
- **Refined Hitboxes & Tactile Contact:**
  - Player melee attacks use the original two-point forward hit check with a tuned `+5 px` horizontal margin, eliminating both "phantom" long-range hits and frustrating point-blank whiffs.
  - Expanded hitboxes on destructible stage props (phone booths, poles, vending machines, etc.) so they can be broken reliably from above or below.
  - Fine-tuned item pickup margins (`X=1`, `Y=2`) to make picking up dropped food, orbs, and weapons smoother without accidentally interrupting nearby combat.
  - Refined left-edge boundaries, double-tap run input detection, and projectile hitboxes.
- **Broken Stage Timer Removed:** The original DOS stage timer did not reliably count down on its own (only decrementing during rightward camera movement) and has been removed.

### Enemy & Boss AI Fixes
- **No More Off-Screen Camping:** Knocked-back enemies can still fly off-screen upon taking a hit, but they now automatically walk back into the visible playfield rather than hiding in blind spots and attacking from outside the screen. Enemies less than half-visible cannot land hits on players. (Intentional screen-crossing enemies, such as the Stage 6 runner, are unaffected.)
- **Stalled Enemy Lane Alignment:** Ranged/thrower enemies idling near the player on a different Y-lane for more than a second now gradually step toward the player's lane instead of stalling passively.

### Menus, Progression & QoL
- **Modernized Title & In-Game Menus:** Main menu options updated to `START NEW GAME`, `LOAD GAME`, `OPTIONS`, and `EXIT TO DESKTOP`. Pressing `Esc` in-game opens a menu with Save/Load slots instead of immediately kicking you back to the title screen.
- **Pause Feature:** Pressing `Enter` pauses and resumes gameplay.
- **Unlockable Stage Select (`1–7`):** Direct stage jumping via number keys `1–7` is now an unlockable bonus earned by beating the game on **Hard** difficulty.
- **HUD Enhancements:** Added an **item name panel** to the HUD and a **Stage Clear** banner when finishing a stage.

### Visuals, Cutscenes & Presentation
- **Unskippable Mid-Game Cutscenes:** Story cutscenes following Stage 5 and Stage 6 are now unskippable so players don't accidentally skip past them; the opening intro remains skippable with any key (or disabled globally with `--no-movies`).
- **Bug Fixes:** Fixed hit sparks occasionally getting stuck permanently on screen (now also cleared by a real-time timer) and fixed a Stage 1→2 transition bug where stale interpolation snapshots caused enemy sprites to briefly appear in the player's position.

### Audio & Music
- **Custom `Stage Clear` Track:** Added the short music track for the Stage Clear screen.
---

## Controls and Command-Line Options

### Default Controls (Taiwanese version)

| Action | Player 1 | Player 2 |
|---|---|---|
| Move | Arrow Keys | `W` / `A` / `S` / `D` |
| Run | Double-tap Left / Right | Double-tap `A` / `D` |
| Attack / Pick Up / Throw (`A`) | `Z` or `Space` | `F` (also joins via `PUSH START`) |
| Jump (`B`) | `X` | `G` |
| Special Attack / Mech Suit (`C`) | `C` | `H` |

**System & Utility Keys:**
- `Enter` — Pause / Resume
- `Esc` — In-game Menu (Save / Load) / Back
- `F11` — Toggle Fullscreen
- `F2` — Toggle Player 2
- `F3` — Toggle Y-lane / hitbox debug overlay
- `1–7` — Jump to Stage 1–7 *(unlocked after beating Hard mode)*


### Credits and libraries used

Original Game: Pee & Gity Special (1994) by Family Production

Port Curator, Testing & Direction: Vladimir Rustamov of Untamed Heart

AI-Assisted Reverse Engineering & Development: Claude (Anthropic — Sonnet 5.5 & Opus 5.5)

Libraries & Tools Used:

SDL2 — Windowing, 2D rendering, audio output, and input handling

stb_vorbis — Ogg Vorbis audio decoding for custom/re-recorded tracks

Ghidra, Reko, Rizin, and REA (Reverse Engineer Anything) — 16-bit DOS MZ binary analysis and decompilation.




