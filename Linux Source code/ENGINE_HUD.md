# Original HUD in the port framework (P&G Special)

Source: 3315:053f (called every frame after the scene is drawn). Sprites: FX4 set 23 (slot 1: digits 0-9, letters A-Z frames 10-35, "1P"/"2P" frames 40/41, portraits 42/43, charge dots 44/45, empty dot 46), set 22 (slot 7: large timer digits, frames 26-35; POW indicator, frames 45-50), slot 15 (GO hand, frame 19).

Layout (x, y): 1P/2P label (18,6)/(180,6); lives (36,6)/(199,6); name (40,17)/(203,17); score (48,6)/(211,6) = score with two zeros appended; portrait (18,16)/(180,16); health bar (38,27)/(200,27), 100 px, frame color 0xA0, fill 0xAD and 0xBD, color 0xD3 when health >100; in the suit, the suit bar (0xD3/0xAD); charges: 6 dots starting at x=86/249 with step 9, y=18, blinking 44/45 by frame parity; POW (15,180)/(165,180), blinking depends on power (<0x1F: counter%6<3; <0x46: (c&3)<2; otherwise even ones), with power>0x45 frame 49/50 is drawn on top; HIGH (94,6) and high score (129,6), starts at 10000; timer as two large digits (148,20),(160,20) = DS:341D/50, starts at 4000, decrements by a step per tick; PUSH START (24,13)/(219,13) for a non-participating player; GO at (210,90), blinks with a period of 12.

Hypotheses: the meaning of timer DS:341D (in the original video the value was 87, mine starts at 80); lives are shown as the constant 1; the high score is not saved between runs. Not ported: the enemy panel (3315:092f), TIME OVER, GAME OVER, the level splash screen.

## Enemy panel, TIME OVER, GAME OVER

Enemy panel (3315:092f): after an enemy is hit, it is shown for 9 steps at the player who dealt the hit: portrait (slot 15, frame min(field +1455, 5)+13) at (18,37)/(180,37), name (string +1483 of the object) at (40,38)/(203,38), health bar at (38,49)/(200,49), maximum health from field +1447. Hypothesis: I determine the author of the hit as the player nearest by X, the original knows it exactly. The item panel (3315:0204) is not ported.

TIME OVER: when the timer reaches 0 (3315:0ab8) - the caption is drawn with slot 7 at (100+12i, 76), the active players' life reserve is zeroed, and the timer is reset to 4000. The fade-out animation and credit consumption are not ported.

GAME OVER (3315:0b72): the caption at (100+12i, 86). A death with a life reserve >0 removes one life and restores health to 100; without a reserve the player is eliminated; when all are eliminated - GAME OVER and a level restart with lives 1. Credits and the continue screen are absent. GAME OVER has not been visually verified in the build (the panel and TIME OVER were verified).

## Title menu and OPTION

Title (31cd:0968): palette 17 (PEE.HSV), FX4 set 25 in slot 15: frames 0 and 1 - the logo at (26,18) and (163,18), frame 2 - the background tile (18 copies per table DS:0BF8, offset (3k,-2k), k=0..25, clear color 0xFE), frame 3 - the menu text block at (73,121), frame 4 - the cursor at (59/160, 121/134). Items in a 2x2 grid: ONE PLAYER, OPTION, TWO PLAYERS, EXIT TO DOS.
OPTION (31cd:0360): palette 34, the same background (logos darkened by the palette), rows EXIT, LEVEL (NORMAL/HARD, DS:00B0), SPEED (SLOW/NORMAL/FAST/VERY FAST, DS:0CB2), MUSIC TEST, CONTINUE (credits, default 2). Text uses the font of set 23, step 6 px.
Hypotheses and gaps: the effect of LEVEL (in the original it is the multiplier DS:00B0) and of credits on the game is not wired up yet; my SPEED changes the duration of a logic step (1.25 / 1 / 0.8 / 0.65), and the real link to the frame wait DS:09A2 was not found (the code is corrupted in the decompilation); KEY CHANGE is not ported; title song 3 is an assumption; the splash screens before the menu and the CODE NUMBER screen (copy protection) are not ported; the background animation runs at 16 times per second.
Menu controls: arrows, Enter/Z/Space - select, Esc - back or exit. In the game Esc returns to the title; after GAME OVER it also returns to the title. Launching with --level N starts the game immediately.

## Credits, CONTINUE, player 2 joining, LEVEL (port)
Source: DS:00AE (credits, default 2) and DS:00B0 (difficulty multiplier); the rules below are my own hypotheses, the original continue code has not been analyzed.
- LEVEL HARD: DS:00B0 = 2. Damage to the player and points for combos are multiplied (in ENEMY_STATES.md the enemy damage is multiplied by W[0xB0]).
- When the last living player has no life reserve and credits remain: the CONTINUE screen with a 9..0 countdown (10 steps per digit); the attack button spends a credit, returns the players with full health and invulnerability, the level timer is reset, the score is kept. Without credits or when the countdown expires: GAME OVER and the title.
- Player 2 joins the game with the attack button (F) under the PUSH START caption; this also spends a credit (hypothesis); appears next to player 1 with a zero score.
- Debugging: PG_NOCONT=1 disables continuing by button in autotests; F3 - ground line overlay.
Correction not from the original: fighters (types 0-7, 13, 22-24) idle or walking outside the hero's lane for longer than 12 steps drift toward it by 2 px.

## KEY CHANGE (port)
The OPTION row below CONTINUE opens a screen made of EXE strings (KEY CHANGE, PLAYER 1/2, LEFT, RIGHT, UP, DOWN, ATTACK, JUMP, SPECIAL). Row selection with arrows, input - wait for a key (Esc cancels), PLAYER switches the player, EXIT/Esc save to `keys.cfg` next to the program. The original `KEY.CFG` (14 words, 7 per player: arrows, Alt, Ctrl, Enter and D/G/R/F/Tab/Q/W) is not used; the default layout is mine. The placement and look of the screen are my own layout in the style of OPTION.
Not ported: the CODE NUMBER screen (copy protection, "Warnning: don't copy program"; I did not look for the answer code in the data) and the introductory splash screens - no separate splash screens were found in the EXE strings or in the game files (P&G.PCX is the background of the SETUP.EXE program).

## DAC.DAT movies (port)
I earlier wrongly wrote that there were no splash screens: they are in `DAC.DAT` (7 FLI files, offsets in `DAC.IND`; extraction - `dac_extract.py`). The original's player is `3477:0007(number, delay, mode)`: mode 0 is interrupted by any key, modes 1 and 2 are not; mode 2 (credits) waits 3 seconds on frames 0x28, 100, 0xAF, 0xBB (`3cc2:0002(3)`).
Calls (from the decompilation of the main function `1054:0f56` and the title `33dc:0002`):
- 0 - Family Pro logo at startup, song 0xF;
- 6 - title intro (Pee and Gity with dynamite), at the start of `33dc:0002`, interruptible;
- 5 - logo with a whirl after selecting ONE/TWO PLAYERS, interruptible;
- 2 - after level 5 (snow), song 0xD, interruptible; 1 - after level 6 (railway station), song 0xD, interruptible;
- 4 - after level 7, song 0, not interruptible; then a call to `33dc:0841` (not analyzed, skipped) and 3 - credits with pauses.
The frame rate is taken from the FLI header (in 1/70 s); how the original waits between frames (`2a0b:001e` with parameters 0x32/0x50) I did not determine. The movie sounds (including TITLE5.VOC) are not played. In the port the movies play only on a normal launch from the title; `--no-movies` disables them, `--movie N` shows number N in test mode.

## Full intro (correction to the movies section)

Correction: movie 5 (whirl with the logo) plays not after selecting ONE/TWO PLAYERS, but at the end of the intro, before the menu. Selecting the mode starts the game immediately.
Intro order (from function 33dc:0002 and the original's video): Gity walks from the left (FX4 87, background FBK 6, palette 37) -> Pee walks from the right (FX4 88) -> movie 6 (dynamite) -> dialogue in the log house (FBK 7, palette 38, sets 89, 90, 85, 86; scripts VISUAL1.DAT and VISUAL2.DAT: frame = a byte with the element count, then elements of 7 bytes: kind, frame, x, y, flag) -> movie 5 -> menu.
Any key skips the whole intro.
Timings are taken from the video (DOSBox), not from the code, so this is an approximation: walk step 50 ms, dialogue frame 180 ms, movies 5 and 6 at 100 ms per frame. The song during the intro (3) is a hypothesis: in the video the music plays right up to the menu.
There is no music in the menu and on the OPTION screen (in the video the sound cuts off when the menu appears); selecting a song in OPTION still plays it for testing.
Debugging: --intro MS shows the intro frame at MS milliseconds.

## AAAAK! shouts and the strike zone

Shouts. They are drawn by the enemy drawing loop (it contains 30e2:0244 with slot 1, i.e. FX4 set 23). Frame 0x37 (50x15): the enemy in state 0xC has counter +0x1B equal to 3, or in 0xD counter +0x1E equal to 3, or in 0xE counter +0x21 equal to 3. Frame 0x36 (70x25): state 0xE, counter +0x21 equal to 2. Position: x = enemy x - camera (+0x1E if the enemy faces right), y = enemy lane + 0x28. Light hits (state 9) do not produce shouts. The +1471 offset in X was not analyzed in the original and is assumed to be 0; the Y position was checked against the video only approximately (hypothesis).
Combo strike zone (2260:3CA6, the branch with the check on +964). Instead of the previous 0x32 window around the hero's center there are now two probe points: forward px+0x28 (left) or px+0x50 (right), and px+0x46 (in the suit +0x1E). The enemy takes damage only if one of the points lies within its X box; the Y tolerance is 8, as before.

## Invulnerability while jumping (change relative to the original)

According to the analysis of 1efc (the enemy's near and far zone flags), the original zeroes them only for player states 9, 0xA, 0xC, 0xD, 0xE, 0x10, 0x11, 0x12; a jump (5, 7, 0x19, 0x1A) is not in the list, and an explicit jump check exists only for type 100. Most likely, in the original the jumping hero can be hit. At the user's request, in the port the hero in a jump (including a jump attack) is invulnerable to enemy strikes and projectiles. Condition: pjump == 0 in the vuln computation (engine/main.cpp).

## SELECT PLAYER screen
Backgrounds: FBK.DAT entries 0 (Pee highlighted) and 1 (Gity highlighted), palette 33 of the PEE.HSV file; the PLAYER 1 caption is drawn in the background itself. The call was not found in the analyzed code, so the logic is made from a screenshot of the original (hypothesis): after ONE/TWO PLAYERS the left/right arrows change the selection, Enter confirms, ESC returns to the menu. The selected character becomes player 1 (sprites, structure, HUD, voice), player 2 gets the other one. For testing: the --select option (PG_G=1 - Gity).

## Strike zone +15
At the player's request, the enemy hitbox for player strikes (combo and jump/run moves) is widened by 15 pixels on each side (enemies.cpp, player_hit and move_hit). Special attacks are unchanged.

## Intro: standing in the center
After Pee comes out, both figures stand in the center for ~2 s with the animation continuing (frames 0/1, as when walking, step 50 ms; hypothesis: this is how the fluttering of clothes looks), then movie 6. When movie 6 starts, the scene's screen and palette are saved, so there is no black frame between them.

Intro, clarification: the clothes animation (frames 0/1) runs continuously from Pee's exit, in the stance and over movie 6 up to frame 21 (until the legs start moving); over the movie only the pixels where frames 0 and 1 differ are replaced, the blinking area is not touched (main.cpp, wind_overlay).

Intro, fix: the wind animation runs only while Pee walks to the center; as soon as he stops, movie 6 starts immediately, skipping the static frames 1-8, i.e. straight to Gity's blinking and leg movement. The 2 s pause and the animation overlay are removed from the call (wind_overlay remains in the code unused).

Intro, fix 2: Gity's blinking is in frames 2-8 of movie 6, so they are no longer skipped: after Pee's exit movie 6 plays from the first frame.

## Transition to SELECT PLAYER
Menu -> selection screen: fade to black (500 ms), then the screen appears from black (500 ms) via the palette brightness multiplier (fade_k, Game::fade_update). Song 2 plays on the selection screen (hypothesis: in the song table from 1054:04C7 it is listed as the menu; not checked by ear). The fade durations were chosen by eye.

## STAGE N screen
Before each level: background FBK 2 (Pee, odd stages) or FBK 3 (Gity, even), palette 35; the STAGE caption and number are slot 7 sprites (set 22) per 3315:0a49 (letters x=0xB4+12*i, digit x=0xFA, y=0x50, digit frame = number + 0x1A). Order: selection screen - fade-out 500 ms - STAGE appears from black (500 ms), shown for 2 s, fade-out 500 ms - level. The same screen between levels. The durations and the absence of music on the screen are hypotheses. Debugging: --stage N.

## Fix: hero after level 1
Bug stage-v1: the level was loaded in stage_update outside the logic step, and the position snapshots for interpolation (prevv/curv) remained from the previous level; the first interpolation frame wrote the old positions into the new objects (the hero went off screen, enemies took his place). Now load_level updates both snapshots itself.

## Shadows and water splashes
Shadow: 2E89:0A37 calls it before the object bodies. Player: 2260:1C8D, set 23 (slot 1) frame 0x33, x = X + 38 (in the suit +75, DS:0970/0974), y = Y + 70. Enemy: 1EFC:309A, the same frame, x = X + 28, y = Y + 65 (fields +0x5BF/+0x5C1 of the enemy record; for the enemies checked they are 28 and 65), not drawn for items (types 333-350).
Splashes: 2260:0823 after the player's body at (X+0x14, Y+0x41): level 1 with X+0x14 in 0x62C..0x749, level 3 in 0x410..0x604; set 22 (slot 7), frames 0x33-0x38 (65x15). Walking, running, sliding: 0x33+(tick&3); falling: 0x37+(tick&1); otherwise 0x36+(tick&1); not drawn when dy <= -11 (jump). For enemies no call was found in the original; the port uses the same logic, the position (X+10, Y+60) was picked by hand [hypothesis]. Debugging: PG_HX=X puts the hero at X after 20 frames.

## Hit sparks
Set 23 (slot 1), frames 0x34 (small spark) and 0x35 (large spark). I did not find where the original draws them in the decompilation (the call is assembled from jump tables); in the port a spark is placed at the contact point for 6 ticks: a light hit - small, knockdown, kill, damage to the hero >= 15 - large [hypothesis]. The hero's strike zone tolerance against enemies was narrowed from +15 to +5 px (value picked by hand). Debugging: PG_FXHOLD=1 keeps the sparks from fading.
