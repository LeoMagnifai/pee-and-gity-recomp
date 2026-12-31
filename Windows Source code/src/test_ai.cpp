#include "pg_types.h"
#include <cstdio>
#include <cassert>

void clamp_playfield(const GameState&, int&, int&);
void object_update(GameState&, int);
void play_sound(int n) { printf("  [sound %d]\n", n); }
int main() {
  GameState g{}; g.level = 1;
  g.player[0].active = 1; g.player[0].x = 100; g.player[0].y = 60;
  PgObject& e = g.obj[0]; e.active = 1; e.type = 200; e.x = 300; e.y = 100; e.tick_period = 12; e.tick = 6; e.target = 0;
  // 1. enemy walks along lane until level with player, then attacks
  for (int t = 0; t < 12; t++) {
    object_update(g, 0);
    printf("t=%2d state=%02X y=%d facing=%d\n", t, e.state, e.y, e.facing);
    if (e.state == ST_ATTACK_B || e.state == ST_ATTACK_A) break;
  }
  assert(e.state == ST_ATTACK_B && e.y >= 54 && e.y <= 66);
  assert(e.facing == -1);
  // 2. playfield clamp
  int x = -500, y = 500; clamp_playfield(g, x, y); assert(x == -130 && y == 100);
  g.level = 6; x = 1010; y = 10; clamp_playfield(g, x, y); assert(x == 1000 && y == 30 + 10);
  x = 1210; y = 80; clamp_playfield(g, x, y); assert(x == 1245);
  // 3. type 99 intro and release
  PgObject& m = g.obj[1]; m.active = 1; m.type = 99; m.x = 5000; m.state = 0; g.camera_x = 200; g.level = 1;
  object_update(g, 1); assert(m.state == ST_SPAWN && m.y == g.player[0].y && m.x == 200 + 0x15E);
  PgObject& c = g.obj[2]; c.active = 1; c.type = 333; c.state = 0;
  object_update(g, 2); assert(c.active == 0);
  // 4. type 0: lane alignment, then attack when tick == slot index
  GameState h{}; h.level = 1; h.player[0].active = 1; h.player[0].y = 60;
  PgObject& z = h.obj[3]; z.active = 1; z.type = 0; z.y = 90; z.tick_period = 15; z.tick = 6;
  object_update(h, 3); assert(z.state == ST_WALK && z.y == 87);          // not aligned: walk, Y -= 3
  for (int i = 0; i < 7; i++) object_update(h, 3);
  assert(z.y == 66 && z.state == ST_WALK);                                // stops at the edge of the +-6 window
  z.state = ST_IDLE; z.tick = 2;
  object_update(h, 3); assert(z.state == ST_SPAWN && z.tick == 3);       // aligned, tick reaches slot 3
  puts("all tests passed");
}
