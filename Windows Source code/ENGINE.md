# SDL2 port skeleton

Directory engine/. Build (requires SDL2 and g++):
  cd engine && make            # if the libsdl2-dev package is installed
  make SDL_INC=<path to SDL2 include> LDFLAGS=-L<directory with libSDL2.so>   # if there is no dev package

Run: ./pg_port "<game folder>" [--level N] [--no-audio]
Headless snapshot: --level N --cam X --frames K --dump file.ppm [--bot] (the bot walks to the nearest enemy and attacks)

Controls: arrows - walk, Z or space - attack (combo 0x0F), 1-7 - level, M - music, F11 - fullscreen, Esc - quit.

Contents:
- pg_data.*: reading DATA.DAT/IND, FX4 sets, the PEE.HSV palette, the hero's animation tables, mirrored blit.
- pg_music_player.*: port of the FSM driver and sequencer onto an OPL3 emulator (opl3.c/h, Nuked OPL3, LGPL 2.1).
- main.cpp: 320x200 buffer, tiles as in 36AC:0107, 288x192 game window with a (16,4) offset, 20 Hz logic with a fixed step, the camera follows the hero.

Verified: build, headless output of levels 1 and 3 (map, palette, hero sprite), launching the window under a virtual display with a stubbed audio, comparison of the player's note pitches against the pyopl render.
Not verified: listening (the sound was not listened to), comparison with DOSBox, which side the hero is mirrored on (currently: sprites face left, right is mirrored; hypothesis).
Scene objects: simple ones (flames, smoke, windows) are drawn; the special branches of levels 1, 3, 4, 7 are not.
Enemies and waves: see ENGINE_ENEMIES.md.
Not done: weapons, items, mechanical suit, camera interpolation (postponed by the user's decision).

## Intro: empty room before the dialogue (intro-v1)
After the characters slide out (phase 10), the code redrew the background with a single sprite and waited a full 180 ms step before the first frame of the dialogue script, so for ~0.2 s a room without characters was shown. Now the first dialogue frame is drawn immediately on leaving phase 10 (main.cpp, intro_update).

## OPTION -> OPTIONS (options-v1)
The main menu item is drawn inside FX4 sprite 25 no. 3 (origin 73,121, 5x7 glyphs, pitch 6): the letter S is copied from the word PLAYERS (x 136..140, y 135..141) to the position after OPTION (x 214..218, y 123..129) when the set is loaded (main.cpp, next to load_sprite_set(fx4, 25, titleset)). The settings screen title is drawn by htext: "OPTIONS" shifted by 3 px.

## Port notice and EXIT TO DESKTOP (build 21.11 credits-v1)
- Mode 9 (credits_begin/credits_update/draw_credits in main.cpp): after movie 0 (logo, movie_end after==0), a black screen with a caption in the HUD font (FX4 set 23, palette 34). Fade-in 0.75 s, hold 2.5 s, fade-out 0.75 s (4 s total), any key skips; then enter_title(). HUD font: only A-Z, 0-9, `.` (frame 36), `!` (38), `?` (39); the quotation marks are drawn by code from the top of the "!".
- Menu item: in enter_title_menu, sprite 3 of set 25 is widened from 179 to 200 px, row 13..21 (from x 100) is replaced with "EXIT TO DESKTOP". The letters are taken from the original captions (EXIT TO DOS, OPTIONS), K is drawn by hand; outline 0x68 (by 4 neighbours), fill 0x29 on top and 0x21 at the bottom.
- Debugging: the variable PG_CREDITS=ms with --title --dump shows the caption frame.

## Subtitle language (build 22.11 lang-v1)
- g_lang: 0 English (default), 1 한국어, 2 中文; lang.cfg (a number) next to keys.cfg; for testing, the variable PG_LANG=0/1/2. OPTIONS has a LANGUAGE row (osel 6, y=85; there are now 7 rows), the value is switched like LEVEL; the language names 한국어 and 中文 are drawn as 9 px pictures (cjk_name), rendered from Noto Sans CJK Bold at size 9 without anti-aliasing, outline 0xFA, fill 0xAD/0xB7.
- The intro lines are the scripts VISUAL1/2.DAT (identical in the Taiwanese and Korean releases; only FX4 sets 85/86 and colors 0x4B..0x5A of palette 38 differ). The script places pieces of text (kind 1 - bottom lines, kind 2 - the final line) frame by frame as a running total.
- Korean: sets 85/86 from the Korean release are dumped by the utility engine/mk_lang.cpp into assets/lang/ko_dialog.bin (+16 palette colors). Chinese: as before (FX4.DAT).
- English: the eng_item table (kind, frame) -> text, x, y; the text is drawn with ENGLISH.FNT (8x16, 8 px pitch) with a gradient 0x4C..0x5A. Translated from the Korean original: Pee: What's going on? / Gity: ?! / Pee: All the villagers are gone... / Gity: Hey, look over there! / Now then, let's help Pee and Gity rescue the villagers and defeat the Demon King Herusu!
- The Korean release has only levels 1-4; FX4 sets 68 and 72 (80x150 sprites), FSM.FSM and palette 38 in PEE.HSV also differ; they have not been analyzed.

## Pause (build 22.11 pause-v1)
- Enter/KP Enter in mode 2 (not during a fade-out and not on TIME OVER/GAME OVER): set_pause(). g_paused: the game loop stands still (acc=0, no tick, no fade/stage/win update), audio_cb outputs silence and only g_psnd (assets/sounds/pause.wav, 48 kHz stereo, resampled on the fly to 44.1 kHz); the music and sounds do not advance and resume from the same place. Leaving pause cuts off the pause sound; enter_title() clears the pause. The PAUSE label is htext, centered (draw_pause_label). Check: PG_PAUSE=1 with --level --dump.

## End of the credits and opening of the level jump (build 22.11 endnotes-v1)
- After movie 3 (credits, movie_end arg 99), instead of an immediate enter_title(), endnotes_begin() is called: mode 9 with cr_end=true, pages cr_pages (ENGLISH.FNT, wrapped at 36 characters, colors 0x4B..0x5A from lang_palette(pal)); display time 2 s + 40 ms per character, fades of 0.75 s each, any key skips once the text has appeared. The second page (congratulation) is shown only if the game was completed on Hard (win_hard = difficulty == 2 in win_begin).
- g_unlocked/g_jump in extras.cfg ("unlocked jump"): on completing the game on Hard, g_unlocked=true, g_jump=true. Keys 1-7 in the game (load_level) work only when g_unlocked && g_jump. When g_unlocked is set, OPTIONS gets a LEVEL JUMP row (osel 7, y=95). Check: PG_UNLOCK=1 (menu), PG_ENDNOTES=1|2 with --title --dump (pages).

## Orb carry-over and item panel (build 24.11 carry-v1)
- load_level saves score/charges/power of both heroes before H[i].reset and restores them after the items are loaded, unless fresh_game; start_game_now sets fresh_game=true before stage_begin(1) (score and orbs 0; PG_CHG=1 gives 6 orbs). Health = 100 on every level.
- Pickup: Hero::pk_timer=9, pk_idx=items.last_idx (ItemWorld::last_idx is set in pickup()). draw_item_panel(p) (from draw_enemy_panel, when ptimer[p]<=0): the icon = frame of set 15 taken from the item record at +0x7A, drawn at (0x12,0x25) for P1 / (0xb4,0x25) for P2; the name = the string of the record at +0x7C in capitals, htext at (0x26 or 200, 0x31). Check: PG_PANEL=<item number 0..6> with --level --dump.
- Note: the port loads the item table of record 32 for all levels, while in DATA.DAT records 32..38 are per level; the correspondence has not been verified.

## In-game menu (build 24.11 menu-v1)
- Mode 7. Esc in mode 2 (fade_ph==0, ovl==0) -> gm_open(): remembers pal, loads the title sprites (enter_title_menu, if not yet loaded), palette gm_palette() = 17 + colors 0x90..0xFD of the HUD font from palette 34. draw_menu in mode 7 draws the animated tiles without the logo/copyright and draw_gmenu(). tick() does not run in mode != 2, acc=0.
- gm_sub: 0 main, 1 SAVE, 2 LOAD, 3 exit confirmation. OPTIONS: mode=1 with opt_game=true; leaving OPTIONS returns to mode 7 and applies g_diff=difficulty. Exit: enter_title_menu().
- Saves saveN.dat (text): "1 level diff two ch credits allhard" + one line per hero "lives score charges power". gm_load: sets the heroes, fresh_game=false, stage_begin(level) (load_level restores score/charges/power). win_hard = g_diff==2 && !not_all_hard. Debugging: PG_GM=0|1|3 with --dump (menu frame), PG_GMT=1 (save/load check).
- From the in-game menu OPTIONS opens with opt_game=true: the LEVEL row (difficulty) is hidden and skipped by the cursor. Difficulty does not change during the game.

## Timer removed, new music recordings (build 24.11 music-v6)
- t341d is no longer decremented in tick() and is not drawn in draw_hud_common (TIME OVER 3315:0ab8 does not trigger; ovl==1 is unreachable).
- GAME OVER: want_song = 1 (in the original 2a0b:4401 == 0 -> 3533:0007(1)), ovl_wait = 160 ticks.
- Recordings assets/music/songNN.ogg: 02 (selection), 06, 12, 11, 09, 04 (levels 1, 3, 5, 6, 7), 13 (intro), 01 (GAME OVER) - from the user's FLAC via ffmpeg: volume to -12.6 LUFS + alimiter 0.97, libvorbis q5. The durations match the OPL render of the songs (23, 57, 79, 49, 65, 39, 28, 32 s); recordings longer than 10 s loop.

## Main menu: START NEW GAME / LOAD GAME (build 24.11 title-v1)
- Sprite 3 of set 25: the left column (rows 0..21, x 0..99) is redrawn from the NT table (5x7 letters of the same picture; G, M drawn by hand; fill 0x29 when row+column/4 < 3.5, otherwise 0x21; outline 0x68 by 4 neighbours). copyrt - a copy of sprite 3 without rows 0..29 (copyright only).
- Mode 10 (ONE PLAYER / TWO PLAYERS selection -> start_game) and mode 11 (slots -> gm_load) are drawn in draw_menu in place of the menu captions with the HUD font, palette gm_palette(). Esc returns to mode 0. Check: PG_TM=10|11 with --level --dump.
- Pause sound: PauseSnd plays g_sfx.d[6] (the item pickup sound, 8-bit 8192 Hz, -4 dB) instead of pause.wav.
- title-v2: in mode 10, Enter calls start_game without switching to mode 0, so the fade-out (fade_ph 1) draws the player selection window. Check: PG_TM=10 PG_TF=1.

## Interface localization (build 24.11 lang-v1)
- lang_apply() loads assets/lang/ui_<ko|zh>.txt (key=text) and ui_<ko|zh>.fnt (PGUI format: 60-byte record: cp, adv11, adv16, r11[11], r16[16]); tr(key, English default). The key is the English string; for a string with two meanings: OPT_LEVEL (difficulty) and LEVEL (level in the slots).
- ltext()/lwidth(): ASCII with the HUD font (only A-Z, 0-9, . ! ?), everything else with 11 px glyphs with outline 0xFA and fill 0xAD/0xB7 (cj_canvas). rowy(r): the row pitch of OPTIONS/KEY CHANGE is 10 px (English) or 13 px (CJK).
- Main menu: title_sprites() (a wrapper around the previous sprite loading) + title_cjk_items() redraws the 4 items in sprite 3 (widened to 260 px). After the language is changed in OPTIONS, title_dirty=true, and the sprites are rebuilt on leaving OPTIONS.
- Credits and the pages after the credits: eng_textu() (ENGLISH.FNT for ASCII + 16 px glyphs, same gradient), wrap_px() (wrapping at spaces for Korean and between characters for Chinese, width 296). ctext() now goes through ltext().
- The font is built by tools/mk_ui_font.py (Noto Sans CJK Medium 11 px / Bold 16 px, KR and TC, threshold by BOX averaging).

## Stage Clear (build 24.11 clear-v1)
- tick(): when ew.level_done and level_no<7, clear_on=true is set once, clear_t0=SDL_GetTicks(), want_song=16 (song16.ogg; MusicPlayer::setOggRoots reads songNN.ogg for 0..16, there is no OPL version of 16). The transition (stage_begin / movies 5 and 6) happens at done_wait>62 ticks instead of 19 (track length 6.4 s). clear_on is reset in load_level.
- draw_clear(): the letters of slot 7 (like GAME OVER), y from the bottom of the field (VIEW_Y+VIEW_H) to 0x56 over 1600 ms with deceleration; transparency is 4x4 ordered dithering (alpha = min(1, 1.4*p)). Debugging: PG_CLEAR=<ms> (frame), PG_LD=1 (run of ticks after level_done).
- song16.ogg: from the user's FLAC, volume +4.8 dB to -12.6 LUFS, alimiter 0.97, libvorbis q5.

## Controls and save fixes (build 24.11 feel-v1)
- Save: lvl_sc[k] = score at the start of the level (recorded in load_level), slot_write writes these instead of the current ones. Orbs and power are saved as before (current).
- Left boundary of the hero: px >= cam + 16 - LEFT_MARGIN (34): the hero's frames facing left have ~38 px of empty field (sprite 110 px, visible columns 38..67).
- Running: Input.lp/rp - the number of left/right presses in the interval between ticks (main: g_lp/g_rp from SDL_KEYDOWN); Hero::pre counts them by the edge, two presses in one interval immediately give the double-tap window (tapL/tapR). A second press of the same side within 450 ms sets force_tick: the logic steps immediately.
- EnemyWorld::proj_hit: the hit zone of a thrown item is +-4 px in Y and +-8 px in X.

## ko/zh fonts (cjk-v1)
- ui_ko.fnt / ui_zh.fnt are built by tools/mk_ui_font.py from the pixel fonts in tools/fonts: Galmuri11/14 (ko), Cubic 11 and GNU Unifont (zh). Licenses: assets/lang/licenses. The engine code was not changed.

## Save (save-v2)
- In addition to lvl_sc, load_level records lvl_ch (orbs) and lvl_pw (power) after the carry-over between levels; slot_write writes exactly those.
