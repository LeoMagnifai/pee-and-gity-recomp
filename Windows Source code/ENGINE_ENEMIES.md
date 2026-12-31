# Enemies and waves in the framework

Files: engine/enemies.h/.cpp, src/pg_ai.cpp, src/pg_waves.h. The build is the same as in ENGINE.md.

## What is done
- Enemy templates are read from record 9+level in DATA.DAT (99-byte header + N times 1507). The slot-to-FX4-set tables were cross-checked against the loader in the EXE.
- spawn is a port of 1054:019E: copy of the template, type, x = camera + x, y, health, state, direction, color shift for types 0x150 and 0x153. The target is always player 1.
- Waves: when there are no living enemies (except types 333..350), the boundary becomes +320 and the GO hint appears; when the player's x >= the boundary, the current wave replaces the objects. Boundary adjustments and the scenes of levels 1 and 7 follow WAVES.md. After wave 6 (boss) and the death of everyone, the level ends and the next one begins.
- AI ported from the decompilation (src/pg_ai.cpp, src/pg_ai2.cpp): types 0, 1, 2, 3, 4/7/13, 5, 6, 22, 23, 24, 44, 53, 54, 77, 99, 200, 333/336/339, 400, 500, 600, 700, 800, 900. Type 100 (the level 1 boss) was not found by Ghidra; the handler 1BAC:0008 was recovered from the disassembly (pg/out/ai100c.txt).
- State tick: animation tables (counter, length, dx*direction), end of state, transitions 0xC/0xD/0xE, falling on spawn (0x17).
- Rendering: slot+8 for type < 100, as is for type >= 100; mirrored when direction is +1; sorted by Y.
- Player: combo 0x0F, hits on enemies, knockdown and 20 ticks of invulnerability, health bar.

## Hypotheses (not verified against the original)
- Enemy hits on the player: state 0xF - in the middle of the animation, 0x10 - frames 6..9; damage from +0x5A9 and +0x5AB. The windows for each type in the transition table 125e:11d7 have not been worked out.
- Player damage equals the combo tick number; the hit zone is 0x32 forward from the center.
- In handlers 22 and 24 the `slot < tick` comparison is left as in the decompilation: Ghidra may have confused the slot index with another variable.
- For type 3, the player's field +3 is treated as the facing direction (+1 right, -1 left) and compared with the enemy's direction.
- The type-to-handler mapping table (DS:0x33BB) could not be found in the EXE; the mapping is taken from ENEMY_AI_2.md and the calls in the decompilation. The remaining types (items 340..350) get no AI.
- The throw angle (DS:0x3468) is written by the handlers, but there is nothing to read it: there are no projectiles.
- The player's right boundary: camera boundary + 260; the camera does not go right of the boundary.
- All enemies, except items 333..350 and the marker 99, are kept inside the window [camera, camera+300]. Without this, enemies retreating off-screen made fights impossible to finish. In the original, other code probably does this.

## Not done
- Enemy projectiles and the bodies of states 0x10, 0x11, 0x14, 0x15 for bosses.
- The bodies of states 0x14 and 0x15 (special moves of 500-900 and boss 100) have not been worked out: enemies enter them, but play the common animation table without effects.
- Player special attacks, items, weapons, sound, second player, difficulty multiplier.

## Verification
The bot (--bot) in headless mode runs through the levels in sequence: in 16000 ticks it crosses several levels, bosses die, and the transition to the next level works. No crashes. The bot is primitive and sometimes dies or gets stuck; these are its limitations. Listening tests and comparison with DOSBox were not performed.
