# Player special attacks, suit and HUD in the port framework

Sources: 2260:3CA6 (hits), 2A0B:04DA (input). Code: engine/main.cpp (tick, draw_hud), engine/enemies.cpp (special_hit).

## Input (04DA)
- A+B (energy >= 5, not in suit): energy -2; state 0x10 if the power counter (+1248) < 70, otherwise 0x11.
- C without suit: with 1..5 charges - one is spent, state 0x11 (no energy cost); with 6 charges - suit: charges = 0, suit timer (+957, +959) = 100, state 0x1E (3 ticks, table 935), sprite set 27.
- In the suit, special attacks and C are unavailable (condition +1 == 0).
- Port keys: Z/Space = A, X = B, C = C.

## Hits (3CA6)
- 0x10 (table 194, 12 ticks, strike on ticks 4..8): |dy| <= 12; forward zone (dir -1: px+0x28, px+0x14; dir +1: px+0x50, px+100). Enemy health -10 (power < 70) or -20; score +20; power +2; player energy -3 (not below 1). Levels 3, 7, 8 and an enemy with flag +1505 == 1: enemy goes to 0x14, energy -5, no damage.
- 0x11 (table 230, 12 ticks, strike on ticks 4..7): |dy| <= 20; zone around the player (px-10, +0x14, +0x32, +0x50, +0x6E). Health -20, score +20, power +3. The enemy's knockdown direction depends on which point was hit.
- Death from a special attack: state 0xE, counter 1, no item drops (the 3CA6 branch does not call it).
- Correction to the earlier hypothesis: the damage of the regular 0x0F combo is tick + 2 (not tick); with power > 0x45 the damage is doubled; power +1 per hit. Score per hit: tick. In the suit, combo damage = tick * 2 (from the 3CA6 branch; the branch with a fixed 25 belongs to a different state, this is not verified).

## Suit
- Drawn from set 27: stand 545, walk 611, combo 551, knockdown 815/845, transformation 935, breaking 944.
- Damage to the player in the suit is subtracted from the timer (+957), not from energy. There is no passive timer decay in 04DA.
- Timer < 1: suit destroyed, state 0x1F (3 ticks, table 944), then the normal hero. In the original this is a blocking animation with sound; the 3-tick length is my hypothesis. I do not apply a knockdown on breaking (hypothesis).
- Not implemented in the suit: run, jump, strikes 0x07/0x09/0x0A.

## HUD (layout is mine, not from the original)
Top left: energy bar, six charge cells, below them a blue suit timer bar; to the right of the bar - the score in a 3x5 pixel font.

## Not done
Special attack sounds, player projectile hitbox, jump, run, grab, player 2.

## Debugging
PG_DBG=1 prints special attack hits; PG_CHG=1 gives 6 charges at start; PG_SPEC=1 makes the bot use A+B more often.
