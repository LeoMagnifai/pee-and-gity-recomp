// Hand-cleaned translation of: 2A0B:007A (clamp_playfield), 1EFC:01D8 (update_object_geometry),
// 1BAC:0388 (type 200), 1BAC:309B (type 99), 1BAC:31A2 (types 333/336/339).
#include "pg_types.h"
#include <algorithm>
#include <cstdlib>

static bool in(int v, int lo, int hi) { return v >= lo && v <= hi; }

// 2A0B:007A. Keeps a character (x,y) inside the walkable area of the current level.
// Blockers are active objects of types 333..350 (breakable obstacles).
void clamp_playfield(const GameState& g, int& x, int& y) {
  int bx[7], by[7], nb = 0;
  for (int i = 0; i < 7; i++) {
    const PgObject& o = g.obj[i];
    if (o.active == 1 && o.type > 0x14C && o.type < 0x15F) { bx[nb] = o.x; by[nb] = o.y - o.y_offset; nb++; }
  }
  if (x < -0x82) x = -0x82;
  const int ymax = (g.level == 1) ? 100 : 0x78;
  if (y < 0x1F) y = 0x1E; else if (y > ymax) y = ymax;

  if (g.level == 6) {            // staircase-shaped wall in level 6
    if      (in(x, 1000, 1029) && y <= 49) { x = 1000; y = std::max(y, 40); }
    else if (in(x, 1030, 1059) && y <= 59) { x = 1030; y = std::max(y, 55); }
    else if (in(x, 1060, 1089) && y <= 69) { x = 1060; y = std::max(y, 65); }
    else if (in(x, 1090, 1119) && y <= 79) { x = 1090; y = std::max(y, 75); }
    else if (in(x, 1120, 1149) && y <= 89) { x = 1120; y = std::max(y, 85); }
    else if (y < 90) {
      if (in(x, 1201, 1244)) x = 1245;
      else if (x > 1149 && x < 1245) y = 90;
    }
  }
  // NOTE: the original loop indexes its blocker arrays with the blocker COUNT, not the loop index
  // (visible in the decompilation). We use the loop index (intended behaviour). Verify against DOSBox.
  for (int i = 0; i < nb; i++) {
    if (in(y, by[i] - 6, by[i] + 6) &&
        (in(x + 0x28, bx[i] + 0x14, bx[i] + 0x46) || in(x + 0x46, bx[i] + 0x14, bx[i] + 0x46)))
      y = (y < by[i]) ? by[i] - 6 : by[i] + 6;
  }
}

static bool is_special_action(uint8_t s) { return s >= 0x14 && s <= 0x17; }

// 1EFC:01D8. Called for every object before its AI: refreshes hit box, clamps position,
// updates facing and the per-player range flags.
void update_object_geometry(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  if (is_special_action(o.state)) {
    o.box_x1 = o.box_y1 = o.box_x2 = o.box_y2 = 0;
  } else {
    if (o.wide == 1) {
      if (g.level == 5)      { o.box_x1 = o.x + 0x28; o.box_x2 = o.x + 0x55; }
      else if (g.level == 6) { o.box_x1 = o.x + 0x28; o.box_x2 = o.x + 0x5A; }
      else if (o.type == 800){ o.box_x1 = o.x + 0x1E; o.box_x2 = o.x + 0x3C; }
      else                   { o.box_x1 = o.x + 0x1E; o.box_x2 = o.x + 100; }
      // (the original has a second, unreachable "type == 800" branch with 0x14/100)
    } else {
      o.box_x1 = o.x + 0x1E; o.box_x2 = o.x + 0x41;
    }
    o.box_y1 = o.y; o.box_y2 = o.y + 0x4F;
  }
  if (o.type < 0x136 || o.type > 0x15E) {   // everything except types 310..350 is kept in the playfield
    int x = o.x, y = o.y; clamp_playfield(g, x, y); o.x = (int16_t)x; o.y = (int16_t)y;
  }
  if (g.level == 3 && o.type == 6 && o.x > 0x3B5) o.x = 0x3B6;

  if (o.type < 0x14D || o.type > 0x15E) {
    if (o.state == ST_IDLE || o.state == ST_WALK) {
      const PgPlayer& tp = g.player[o.target & 1];
      o.facing = (tp.x + 0x3C < o.x + 0x2F) ? -1 : 1;
    }
  } else {
    o.facing = -1;
  }
  for (int i = 0; i < 2; i++) {
    const PgPlayer& p = g.player[i];
    if (p.active != 1) continue;
    const uint8_t s = p.state;
    if (s == 9 || s == 10 || s == 12 || s == 13 || s == 0x0E || s == 0x10 || s == 0x11 || s == 0x12) {
      o.in_range_near[i] = 0; o.in_range_far[i] = 0;      // player is down / busy
      continue;
    }
    const bool lane = in(o.y, p.y - 6, p.y + 6);
    const bool a = lane && ((in(o.box_x1, p.x + 0x28, p.x + 0x4F) && o.facing == -1) ||
                            (in(o.box_x2, p.x + 0x28, p.x + 0x4F) && o.facing ==  1));
    o.in_range_near[i] = a ? 1 : 0;
    const bool b = lane && ((in(o.box_x1, p.x + 0x28, p.x + 100) && o.facing == -1) ||
                            (in(o.box_x2, p.x + 10,   p.x + 0x4F) && o.facing ==  1));
    o.in_range_far[i] = b ? 1 : 0;
  }
}

// ---- AI handlers -------------------------------------------------------------------------------
static void set_state(PgObject& o, uint8_t st, uint8_t* counter) { o.state = st; if (counter) *counter = 0; }

// 1BAC:0388, type 200: basic melee enemy. Walks along the depth lane until level with the target,
// then picks attack B (0x10) or, when a range flag is set, attack A (4).
void ai_type200(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  const int ty = g.player[o.target & 1].y;
  auto advance_tick = [&] { o.tick++; if (o.tick >= o.tick_period) o.tick = 0; };
  auto begin_walk_step = [&](int dy) {
    if (o.state == ST_SPAWN) { o.state = ST_IDLE; o.b3 = 0; }
    else if (o.state != ST_WALK) {
      advance_tick();
      if (o.tick < 0 || o.tick > 5) { if (o.state != ST_WALK) set_state(o, ST_WALK, &o.ctr_walk); }
      else { o.state = ST_ATTACK_C; o.ctr_attackC = 1; }
    }
    if (o.state == ST_WALK) o.y += dy;
  };
  if (o.y < ty - 6)       begin_walk_step(+5);       // below target lane, walk toward it
  else if (o.y > ty + 6)  begin_walk_step(-5);
  else if (o.state == ST_IDLE || o.state == ST_WALK) {
    advance_tick();
    if (o.in_range_near[0] == 1 || o.in_range_near[1] == 1) set_state(o, ST_ATTACK_A, &o.ctr_attackA);
    else                                                    set_state(o, ST_ATTACK_B, &o.ctr_attackB);
  } else if (o.state != ST_SPAWN && o.state != ST_ATTACK_A && o.state != ST_ATTACK_B &&
             o.state != ST_ATTACK_C && o.state != ST_WALK) {
    set_state(o, ST_WALK, &o.ctr_walk);
  }
}

// 1750:0000, type 0: basic brawler. Only moves along the depth lane (Y step 3); X movement comes from the
// state-3 animation table. Aligned (|dy| <= 6) enemies count a pacing tick and attack (state 0xF) when the
// tick equals their slot index, which staggers attacks between enemies (period = tick_period, 12..17 in templates).
void ai_type0(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  const int py = g.player[o.target & 1].y;
  const bool near_any = o.in_range_near[0] == 1 || o.in_range_near[1] == 1;
  auto start_walk = [&] { o.state = ST_WALK; o.ctr_walk = 0; };
  if (py - 6 <= o.y && o.y <= py + 6) {
    if (o.state == ST_IDLE || o.state == ST_WALK) {
      o.tick++; if (o.tick >= o.tick_period) o.tick = 0;
      if (o.tick == slot) { o.state = ST_SPAWN; o.ctr_spawn = 0; }   // 0xF = melee attack
      else if (!near_any && o.state == ST_IDLE) start_walk();
    } else if (o.state != ST_SPAWN && !near_any && o.state != ST_WALK) {
      start_walk();
    }
  } else if (py > o.y + 5 || py < o.y - 5) {
    if (o.state != ST_SPAWN && o.state != ST_WALK) start_walk();
    if (o.state == ST_WALK) o.y += (py > o.y + 5) ? 3 : -3;
  }
}

// 1BAC:309B, type 99: entry marker. First call: state SPAWN, copy target's Y, play sound 8.
// Afterwards x is kept in [camera-100, camera+350].
void ai_type99(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  if (o.state == ST_IDLE) {
    o.state = ST_SPAWN; o.ctr_spawn = 0;
    o.y = g.player[o.target & 1].y;
    play_sound(8);
  }
  if (o.x > g.camera_x - 100) { if (o.x >= g.camera_x + 0x15E) o.x = g.camera_x + 0x15E; }
  else o.x = g.camera_x - 100;
}

// 1BAC:31A2, types 333/336/339: free the slot unless it is being hit.
void ai_release(GameState&, int, PgObject& o) {
  // Port fix: in the original the slot is freed here outside states 9/0xC; in the port the object stays until destroyed (HYPOTHESIS).
  o.facing = -1;   // original writes 0xFF
}


// ---- Ports of 1750:03DA (type 1), 1DA9 (type 2), 308C (type 5), 34A7 (type 6) -------------------------------
// Names follow the decompilation; "excl10" distinguishes type 5 (0x10 excluded from the fallback) from type 6.
static void set_walk(PgObject& o) { o.state = ST_WALK; o.ctr_walk = 0; }
static void set_idle(PgObject& o) { o.state = ST_IDLE; o.b3 = 0; }
static bool near_any(const PgObject& o) { return o.in_range_near[0] == 1 || o.in_range_near[1] == 1; }
static bool far_any(const PgObject& o) { return o.in_range_far[0] == 1 || o.in_range_far[1] == 1; }

void ai_type1_impl(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  const int py = g.player[o.target & 1].y;
  if (py - 6 < o.y && o.y < py + 6) {
    if ((o.state == ST_IDLE || o.state == ST_WALK) && near_any(o)) {
      o.tick++; if (o.tick >= o.tick_period) o.tick = 0;
      if (o.tick % 2 == 0) set_idle(o);
      else { o.state = ST_SPAWN; o.ctr_spawn = 0; }
    } else if (o.state != ST_SPAWN && o.state != ST_ATTACK_A && o.state != ST_ATTACK_B && o.state != ST_WALK) {
      set_walk(o);
    }
  } else if (o.y < py - 5 || o.y > py + 5) {
    if (o.state == ST_SPAWN) set_idle(o);
    else if (o.state != ST_WALK) set_walk(o);
    if (o.state == ST_WALK) o.y += (o.y < py - 5) ? 2 : -2;
  }
}

void ai_type2(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  const int py = g.player[o.target & 1].y, px = g.player[o.target & 1].x;
  auto step = [&](int dy) { if (o.state == ST_IDLE) set_walk(o); if (o.state == ST_WALK) o.y += dy; };
  if (std::abs(px - o.x) < 0x47) {
    if (o.state == ST_WALK) o.y += (o.y < py) ? 3 : -3;
    if (near_any(o)) { o.state = ST_SPAWN; o.ctr_spawn = 0; }
    else if (far_any(o)) { o.state = ST_ATTACK_B; o.ctr_attackB = 0; }
    else if (o.state == ST_IDLE) set_walk(o);
  }
  else if (o.y < py - 15) step(+3);
  else if (py - 10 < o.y && o.y < py - 1) step(-3);
  else if (o.y > py + 15) step(-3);
  else if (o.y < py + 10 && py + 1 < o.y) step(+3);
  else if (o.state == ST_IDLE) set_walk(o);
}

void ai_type5(GameState& g, int slot, bool excl10) {
  PgObject& o = g.obj[slot];
  const int py = g.player[o.target & 1].y;
  if (o.y < py - 6 || py + 6 < o.y) {
    if (o.state == ST_SPAWN) { o.state = ST_IDLE; o.b3 = 0; }
    else if (o.state != ST_WALK) set_walk(o);
    if (o.state == ST_WALK) o.y += (o.y < py - 6) ? 3 : -3;
  } else if ((o.state == ST_IDLE || o.state == ST_WALK) && near_any(o)) {
    o.tick++; if (o.tick >= o.tick_period) o.tick = 0;
    if (o.tick % 2 == 0) { o.state = ST_SPAWN; o.ctr_spawn = 0; }
    else set_idle(o);
  } else if (o.state != ST_SPAWN && o.state != ST_ATTACK_A && o.state != ST_WALK &&
             !(excl10 && o.state == ST_ATTACK_B)) {
    set_walk(o);
  }
}

void ai_type3(GameState&, int); void ai_type4(GameState&, int); void ai_type22(GameState&, int);
void ai_type23(GameState&, int); void ai_type24(GameState&, int); void ai_type44(GameState&, int);
void ai_type53(GameState&, int); void ai_type54(GameState&, int); void ai_type77(GameState&, int);
void ai_type100(GameState&, int); void ai_type400(GameState&, int); void ai_type500(GameState&, int);
void ai_type600(GameState&, int); void ai_type700(GameState&, int); void ai_type800(GameState&, int);
void ai_type900(GameState&, int);

// 1BAC:3214. Dispatcher. Legacy handlers are not translated yet.
void object_update(GameState& g, int slot) {
  PgObject& o = g.obj[slot];
  const uint8_t s = o.state;
  const bool skip = s == 0x0C || s == 0x0D || s == 0x0E || s == 0x65 || s == 9 || s == 0x0F || s == 0x10 ||
                    s == 0x11 || s == 0x14 || s == 0x15 || s == 0x16 || s == 4 || s == 0x17 || s == 0x32 || s == 0x33;
  update_object_geometry(g, slot);
  if (skip) return;
  {   // Port fix (not from the original): a fighter that is idle/walking must not stay stuck outside the hero's lane for long.
    static int stuck[8];
    const bool fighter = o.type == 0 || o.type == 1 || o.type == 2 || o.type == 3 || o.type == 4 || o.type == 5 || o.type == 6 ||
                         o.type == 7 || o.type == 13 || o.type == 22 || o.type == 23 || o.type == 24;
    const PgPlayer& tp = g.player[o.target & 1];
    const int ddy = tp.y - o.y;
    if (fighter && (o.state == 0 || o.state == 3) && std::abs(ddy) > 6 && std::abs(tp.x - o.x) < 0x90) {
      if (++stuck[slot & 7] >= 12) o.y += ddy > 0 ? 2 : -2;
    } else stuck[slot & 7] = 0;
  }
  switch (o.type) {
    case 0:   ai_type0(g, slot); break;
    case 1:   ai_type1_impl(g, slot); break;
    case 2:   ai_type2(g, slot); break;
    case 5:   ai_type5(g, slot, true); break;
    case 6:   ai_type5(g, slot, false); break;
    case 99:  ai_type99(g, slot); break;
    case 200: ai_type200(g, slot); break;
    case 333: case 336: case 339: ai_release(g, slot, o); break;
    case 3:   ai_type3(g, slot); break;
    case 4: case 7: case 13: ai_type4(g, slot); break;
    case 22:  ai_type22(g, slot); break;
    case 23:  ai_type23(g, slot); break;
    case 24:  ai_type24(g, slot); break;
    case 44:  ai_type44(g, slot); break;
    case 53:  ai_type53(g, slot); break;
    case 54:  ai_type54(g, slot); break;
    case 77:  ai_type77(g, slot); break;
    case 100: ai_type100(g, slot); break;
    case 400: ai_type400(g, slot); break;
    case 500: ai_type500(g, slot); break;
    case 600: ai_type600(g, slot); break;
    case 700: ai_type700(g, slot); break;
    case 800: ai_type800(g, slot); break;
    case 900: ai_type900(g, slot); break;
    default: break;   // no handler in the original dispatcher table (e.g. items 340..350)
  }
}
