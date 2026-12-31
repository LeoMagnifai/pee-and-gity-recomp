# Destructible objects (props-v1)
Objects of types 333/336/339 (sprite slot 4: level 1 - set 66 ... level 7 - 73; 9 frames = 3 variants of 3 frames, offset +3/+6 for 336/339 from 1054:019E) are created by the level's initial set and by waves (template 4).
Port: objects are drawn and hit like enemies (hit, throw, special attack, projectile); at hp<1 they fly off (state 0xE), sound 7, an item drops (forced, bypassing the drop alternation - HYPOTHESIS).
HYPOTHESIS: 1BAC:31A2 frees the slot outside states 9/0xC; the port has no freeing, the object disappears only after being destroyed. They are not counted among the living enemies for waves, nor for shadows.

# fix-v1
- Hit sparks: besides 6 engine frames, they are also extinguished by time (250 ms), so they do not hang if the enemy step is not called.
- Level 5 boss (type 500): previously, at a row offset >= 12, it endlessly repeated the 0x15 jump (in the air, invulnerable) and did not align. Port: in ticks 1-16 of state 0x15 the boss shifts along Y by 3 px toward the hero's row. PORT FIX, the original's alignment mechanism was not found.

# end-v1
- Hero selection: on confirmation the hero's shout plays (sound 4 PEE04 for Pee, sound 3 GITY02 for Gity). HYPOTHESIS: the selection screen code was not found in the decompilation.
- Finale after the level 7 boss (found in 1054:0F56 after the level loop): 2FE8:0342 + 2FE8:01E4 - the palette shifts toward gray (3R+5G+2B)/10 over 64 steps (delay 3C62:0002(0x14), taken as 20 ms); 2FE8:0532(1) - 50 steps of vertically squeezing the frame toward the middle line (2FE8:0483, rows at y0=k..199-k, k=1,3,..99); then cutscene 4. The squeeze step duration of 30 ms is a hypothesis (there is no delay in the code).

# feel-v1
- The hero can move during a combo hit (0x0F) immediately; the facing direction does not change for the duration of the hit (port fix).
- Enemies: clamping by box - the box stays in the visible area (camera+18 .. camera+302); previously the clamp was by X [cam, cam+300] and enemies at the right edge were hidden.
- The hit sound on the hero does not play while the hero is blinking/invulnerable (hit_player).
- Destructible objects: the hit zone is wider (by Y +14, by X +22 for hits, +20 for special attacks, +14 for projectiles).

# feel-v2
- Movement after a hit: the cause of the pause is that combo 0x0F, after each hit of the series, waits for the next press for up to 4 ticks (pwait) in the hit pose (ticks 1-3 hit + up to 4 ticks of waiting ~ 0.5-0.7 s). Now a movement key with A released interrupts the combo from tick 2 (the tick 1 hit has already landed); verified: the hero walks from the next tick (previously ~7 ticks). The shift of the hero in the hit pose from feel-v1 was removed.
- Enemies beyond the edge: the restriction is now by the opaque pixels of the current frame (EnemyWorld::spr_ext), not by the hitbox: the sprite must be entirely within 16..303 from the camera; return at 12 px per tick; knockback after a hit (0xC/0xD/0xE/0x65) is not restricted, after it the enemy returns. An attack 0xF/0x10/0x11 started far beyond the edge (>24 px) is cancelled (walks into the frame). An enemy visible by less than half does not hit the hero (atk_blocked). Type 99 (the level 6 runner, a dash across the screen) is not restricted - this is intended in the original.
- Sound while blinking: hit_player is the only source of the hero-hit sound; logs (PG_SNDLOG) on levels 1, 2, 4, 5 without hero attacks: not a single sound at pinv > 0. At that time the only sounds come from the hero's own hits.

# feel-v3
The feel-v2 change was reverted: interrupting the combo with a movement key turned the series into single hits. Now the combo is not interrupted; in the waiting pauses (ticks 4, 8, 12) the hero, with movement held, walks immediately (walk frames), and a new A press in the pause continues the series. Hit ticks do not change movement (as in the original). Verified: with the arrow held and A pressed every 3 ticks, the series reaches tick 12.

# depth-v1
Depth order of the hero and objects: a hero standing above an object (enemy or destructible item) by Y (py+1 < y) is drawn before it and is overlapped by its sprite; below - on top. Implemented with callbacks in EnemyWorld::draw.

# final-v2
Transition after the boss to the STAGE screen: end_wait 10 ticks (was 20) + done_wait 20 ticks (was 40) = 3 s instead of ~6-7 s. The STAGE screen is unchanged (500/2000/500 ms). Window title: «Pee and Gity Special».

# zhfont-v1
The Chinese font (assets/lang/ui_zh.fnt) was rebuilt from the pixel fonts Cubic 11 (11 px) and GNU Unifont 16.0.04 (16 px): tools/mk_ui_font.py assets/lang zh, fonts and licenses in tools/fonts. Korean was not changed.

# kofont-v1
The Korean font (assets/lang/ui_ko.fnt) was rebuilt from the pixel fonts Galmuri11 (11 px) and Galmuri14 (14 px in a 16 px cell), v2.40.4, OFL: tools/mk_ui_font.py assets/lang ko. Chinese was not changed.
