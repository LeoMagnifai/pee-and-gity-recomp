// Ports of the remaining 1750:* handlers (types 3, 4/7/13, 22, 23, 24, 44, 53, 54), translated by hand from
// the Ghidra output (pg/out/enemy_ai_raw.cpp). Offsets: +1 state, +2 facing, +3/+6/+9/+12/+15/+18 state counters,
// +1459 tick, +1461 period, +1463 x, +1465 y. Slot index plays the role of "param_1" in the original.
#include "pg_types.h"
#include <cstdlib>

namespace {
inline uint8_t* RAW(PgObject& o) { return reinterpret_cast<uint8_t*>(&o); }
inline void st(PgObject& o, int s, int ctr_off) { o.state = (uint8_t)s; RAW(o)[ctr_off] = 0; }
inline void idle(PgObject& o)   { st(o, 0, 3); }
inline void walk(PgObject& o)   { st(o, 3, 6); }
inline void guard(PgObject& o)  { st(o, 4, 9); }
inline void melee(PgObject& o)  { st(o, 0x0F, 12); }
inline void ranged(PgObject& o) { st(o, 0x10, 15); }
inline bool near_any(const PgObject& o) { return o.in_range_near[0] == 1 || o.in_range_near[1] == 1; }
inline bool far_any(const PgObject& o) { return o.in_range_far[0] == 1 || o.in_range_far[1] == 1; }
inline bool is(const PgObject& o, int a) { return o.state == a; }
inline bool is0or3(const PgObject& o) { return o.state == 0 || o.state == 3; }
// "step to the lane": F -> idle; not walking -> walk; walking -> move y by dy
inline void lane_step(PgObject& o, int dy) {
  if (o.state == 0x0F) idle(o);
  else if (o.state != 3) walk(o);
  if (o.state == 3) o.y += dy;
}
inline bool player_attacks(const PgPlayer& p) { return p.state == 0x0F || p.state == 5 || p.state == 1 || p.state == 7; }
}

// DS:0x3468 - vertical direction of the thrown object (read by the state 0x10 handler, not ported yet)
int16_t g_throw_dir = 0;

// 1750:234B, type 3: guards (state 4) when the player attacks while facing it, otherwise 0x10/0x0F.
void ai_type3(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const int dy = (o.y < p.y - 6) ? 3 : -3;
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) { o.tick++; walk(o); if (o.tick % 2 == 1) o.y += dy; }
    if (o.state == 3) o.y += dy;
  } else {
    if (is0or3(o)) {
      if (far_any(o)) {
        if (player_attacks(p) && p.dir != o.facing) guard(o); else ranged(o);
      }
      if (is0or3(o) && near_any(o)) {
        if (player_attacks(p) && p.dir != o.facing) guard(o); else melee(o);
      }
    }
    if (o.state != 0x0F && o.state != 0x10 && o.state != 4) {
      if (o.state != 3) walk(o);
      o.tick++;
    }
  }
}

// 1750:2A08 + 2EAC, types 4, 7, 13: melee/ranged only inside the camera window [cam-0x96, cam+0x140].
void ai_type4(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || o.y > p.y + 6) {      // 2EAC
    if (p.y - 6 < o.y) { if (p.y + 6 <= o.y) lane_step(o, -3); }
    else lane_step(o, +3);
    return;
  }
  const bool onscreen = g.camera_x - 0x96 <= o.x && o.x < g.camera_x + 0x140;
  if (is0or3(o)) {
    o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
    if (near_any(o)) {
      if (o.tick == slot) melee(o);
      else if (p.state == 0x0F || p.state == 5 || p.state == 7) guard(o);
      else if (o.tick == slot && onscreen) ranged(o);
    } else {
      o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
      if (o.x < g.camera_x - 0x96 || g.camera_x + 0x140 < o.x) o.state = 3;
      else if (o.tick < 1 || o.tick > 3) idle(o);
      else ranged(o);
    }
  } else if (o.state != 0x0F && o.state != 4 && o.state != 0x10 && o.state != 3) walk(o);
}

// 1750:07F5, type 22: shooter that picks one of six throw angles (g_throw_dir) from the lane offset.
void ai_type22(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  const int dy = o.y - p.y;
  if (std::abs(dy) > 6) {
    if (std::abs(dy) > 0x1E) {
      if (o.y + 0x1D < p.y || p.y < o.y - 0x1D) {
        const int d = (o.y + 0x1D < p.y) ? 4 : -4;
        if (o.state != 0x0F && o.state != 0x10 && o.state != 3) walk(o);
        if (o.state == 3) o.y += d;
      }
    } else if (o.state == 0) {
      o.tick++; if (o.tick == o.tick_period) o.tick = 0;
      if (slot < o.tick) idle(o);
      else {
        ranged(o);
        if      (dy >= 0x14 && dy < 0x1E)  g_throw_dir = -3;
        else if (dy >= 10 && dy < 0x14)    g_throw_dir = -2;
        else if (dy >= 1 && dy < 10)       g_throw_dir = -1;
        else if (dy >= -10 && dy < 0)      g_throw_dir = 1;
        else if (dy >= -0x14 && dy < -10)  g_throw_dir = 2;
        else if (dy >= -0x1E && dy < -0x14) g_throw_dir = 3;
      }
    } else if (o.state != 0x0F && o.state != 0x10) idle(o);
  } else if (is0or3(o) && near_any(o)) {
    o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
    if (o.tick == 1 || o.tick == 9) melee(o);
    else if (p.state == 0x0F || p.state == 5 || p.state == 7) guard(o);
    else melee(o);
  } else if (is0or3(o) && far_any(o)) {
    ranged(o);
  } else if (o.state != 0x0F && o.state != 0x10 && o.state != 4) {
    if (slot < o.tick || g.level == 1) {
      if (o.state == 3) { /* original: inner test is always false */ }
      else walk(o);
    } else ranged(o);
  }
}

// 1750:1303, type 23: sniper, throws when |dy| < 11, keeps its distance when |dx| < 100.
void ai_type23(GameState& g, int slot) {
  (void)slot;
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  const int dy = o.y - p.y;
  if (std::abs(dy) > 6) {
    if (std::abs(dy) > 0x1E) {
      if (o.y + 0x1D < p.y || p.y < o.y - 0x1D) {
        const int d = (o.y + 0x1D < p.y) ? 4 : -4;
        if (o.state != 0x0F && o.state != 0x10 && o.state != 3) walk(o);
        if (o.state == 3) o.y += d;
      }
    } else if (is0or3(o)) {
      o.tick++; if (o.tick == o.tick_period) o.tick = 0;
      if (std::abs(p.y - o.y) < 11) { ranged(o); g_throw_dir = (o.y < p.y) ? 2 : -2; }
      else {
        if (o.state == 0) walk(o);
        if (std::abs(p.x - o.x) < 100 && o.state == 3) o.y += (p.y < o.y) ? -2 : 2;
      }
    } else if (o.state != 0x0F && o.state != 0x10 && o.state == 0) walk(o);
  } else if (near_any(o)) {
    o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
    melee(o);
  } else if (o.state != 0x0F && o.state != 0x10 && o.state != 4) {
    if (o.state == 3) {
      if (std::abs(p.x - o.x) >= 100) o.y += (o.y < p.y) ? -2 : 2;
    } else walk(o);
  }
}

// 1750:1A7F, type 24: keeps its distance; guards close up, accumulates tick to 15 and then throws.
void ai_type24(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (std::abs(p.y - o.y) < 11 && std::abs(p.x - o.x) < 101) {
    if (o.state == 0) guard(o);
    if (near_any(o)) melee(o);
  } else if (std::abs(p.y - o.y) < 20 || std::abs(p.x - o.x) < 150) {
    if (o.state == 0) {
      o.tick++;
      if (o.tick > 14) { o.tick = 0; ranged(o); g_throw_dir = (o.y < p.y) ? 2 : -2; }
    } else if (o.state == 3) { o.state = 0; RAW(o)[6] = 0; o.tick = 0; }
  } else if (o.state == 0) walk(o);
}

// 1750:38AB, type 44: like type 5, but outside the near zone it throws at once.
void ai_type44(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    if (p.y - 6 < o.y) { if (p.y + 6 <= o.y) lane_step(o, -3); }
    else lane_step(o, +3);
  } else if (is0or3(o) && near_any(o)) {
    o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
    if (o.tick % 2 == 0) melee(o); else idle(o);
  } else if (is0or3(o)) ranged(o);
  else if (o.state != 0x0F && o.state != 4 && o.state != 0x10 && o.state != 3) walk(o);
}

// 1750:3D1D (type 53) and 1750:41AD (type 54): long-range throwers, lane tolerance +-5.
static void ai_thrower(GameState& g, int slot, bool melee_on_odd) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (p.y - 6 < o.y && o.y < p.y + 6) {
    if (is0or3(o) && far_any(o)) {
      o.tick++; if (o.tick_period <= o.tick) o.tick = 0;
      if (o.tick % 2 == 0) idle(o); else ranged(o);
    } else if (melee_on_odd && is0or3(o)) {
      if (o.tick % 2 != 0) melee(o);
    } else if (o.state != 0x0F && o.state != 4 && o.state != 0x10 && o.state != 3) walk(o);
  } else if (o.y < p.y - 5) {
    if (o.state == (melee_on_odd ? 0x0F : 0x10)) idle(o); else if (o.state != 3) walk(o);
    if (o.state == 3) o.y += 2;
  } else if (p.y + 5 < o.y) {
    if (o.state == (melee_on_odd ? 0x0F : 0x10)) idle(o); else if (o.state != 3) walk(o);
    if (o.state == 3) o.y -= 2;
  }
}
void ai_type53(GameState& g, int slot) { ai_thrower(g, slot, true); }
void ai_type54(GameState& g, int slot) { ai_thrower(g, slot, false); }

// ---- 1BAC group (bosses and heavy enemies): types 77, 400, 500, 600, 700, 800, 900 ----------------------------
namespace {
inline void tick_wrap(PgObject& o) { o.tick++; if (o.tick_period <= o.tick) o.tick = 0; }
inline void st2(PgObject& o, int s, int off, int v = 0) { o.state = (uint8_t)s; RAW(o)[off] = (uint8_t)v; }
// common fallback of the lane branch: not busy -> walk
inline void busy_fallback(PgObject& o, bool also11) {
  if (o.state != 0x0F && o.state != 4 && o.state != 0x10 && !(also11 && o.state == 0x11) && o.state != 3) walk(o);
}
// pattern "TK % 3 == 0 ? melee : idle" used by near zone
inline void near_every3(PgObject& o) { if (o.tick % 3 == 0) melee(o); else idle(o); }
}

// 1BAC:092B, type 77: off lane: tick 4..6 -> 0x15; in lane: near 0xF every 3rd tick, else 0x10.
void ai_type77(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const int d = (o.y < p.y - 6) ? +5 : -5;
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) { tick_wrap(o); if (o.tick < 4 || o.tick > 6) walk(o); else st2(o, 0x15, 45, 1); }
    if (o.state == 3) o.y += d;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o); else ranged(o);
  } else busy_fallback(o, true);
}

// 1BAC:0EEA, type 500: off lane: 0x15 when the lane offset is >= 12; in lane as type 77.
void ai_type500(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const bool below = o.y < p.y - 6;
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) {
      const bool close = below ? (p.y - 0xC < o.y) : (o.y < p.y + 0xC);
      if (close) walk(o); else st2(o, 0x15, 45, 1);
    }
    if (o.state == 3) o.y += below ? 3 : -3;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o); else ranged(o);
  } else busy_fallback(o, true);
}

// 1BAC:1423, type 600: step 6; in lane near 0xF every 3rd tick; tick 6..10 gives 0x11 (counter 0).
void ai_type600(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const int d = (o.y < p.y - 6) ? +6 : -6;
    if (o.state == 0x0F) idle(o); else if (o.state != 3) walk(o);
    if (o.state == 3) o.y += d;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o);
    else if (o.tick < 6 || o.tick > 10) { if (o.state != 3) walk(o); }
    else { o.tick++; st2(o, 0x11, 18, 0); }
  } else busy_fallback(o, true);
}

// 1BAC:1901, type 400: in lane near 0xF; outside [cam-0x96, cam+0x14A] walks; tick 9 gives 0x10.
void ai_type400(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const int d = (o.y < p.y - 6) ? +5 : -5;
    if (o.state == 0x0F) idle(o); else if (o.state != 3) walk(o);
    if (o.state == 3) o.y += d;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) melee(o);
    else if (o.x < g.camera_x - 0x96 || g.camera_x + 0x14A < o.x) o.state = 3;
    else if (o.tick == 9) ranged(o);
    else idle(o);
  } else busy_fallback(o, false);
}

// 1BAC:1D93, type 700: as 77 but 0x11 (counter 1) in the window tick 4..6; in lane near 0xF every 3rd tick else 0x10.
void ai_type700(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const int d = (o.y < p.y - 6) ? +5 : -5;
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) { tick_wrap(o); if (o.tick < 4 || o.tick > 6) walk(o); else st2(o, 0x11, 18, 1); }
    if (o.state == 3) o.y += d;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o); else ranged(o);
  } else busy_fallback(o, true);
}

// 1BAC:2352, type 800
void ai_type800(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    if (p.y - 0xC < o.y && o.y < p.y + 0xC && o.x < p.x + 0x32 && p.x + 0x32 < o.x + 100) { ranged(o); return; }
    const bool above = p.y - 6 < o.y;     // enemy lower on screen than the player lane
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) {
      tick_wrap(o);
      if (o.tick % 2 == 1) { st2(o, 0x15, 45, 0); if (!above) o.tick = 1; }
      else walk(o);
    }
    if (o.state == 3) o.y += above ? -3 : +3;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o); else st2(o, 0x11, 18, 0);
  } else busy_fallback(o, true);
}

// 1BAC:2A43, type 900
void ai_type900(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  if (o.y < p.y - 6 || p.y + 6 < o.y) {
    const bool above = p.y - 6 < o.y;
    if (o.state == 0x0F) idle(o);
    else if (o.state != 3) {
      tick_wrap(o);
      if (o.tick % 2 == 1) { st2(o, 0x14, 42, 0); if (!above) o.tick = 1; }
      else walk(o);
    }
    if (o.state == 3) o.y += above ? -4 : +4;
  } else if (is0or3(o)) {
    tick_wrap(o);
    if (near_any(o)) near_every3(o);
    else if (far_any(o)) { if (o.tick % 3 == 0) ranged(o); else idle(o); }
    else st2(o, 0x11, 18, 0);
  } else busy_fallback(o, true);
}

// 1BAC:0008, type 100 (level 1 boss). Not found by Ghidra; reconstructed from the disassembly (pg/out/ai100c.txt).
void ai_type100(GameState& g, int slot) {
  PgObject& o = g.obj[slot]; const PgPlayer& p = g.player[o.target & 1];
  const int ady = std::abs(p.y - o.y), adx = std::abs(p.x - o.x);
  if (ady <= 10 && adx <= 100) {
    if (o.state == 0) guard(o);
    if (near_any(o)) melee(o);
  } else if (ady >= 0x14 && adx >= 0x96) {
    if (o.state == 0) walk(o);
  } else if (o.state == 0) {
    o.tick++;
    if (o.tick >= 15) { o.tick = 0; ranged(o); g_throw_dir = (p.y > o.y) ? 3 : -3; }
  } else if (o.state == 3) { walk(o); o.state = 0; o.tick = 0; }
  // hp window 30..50: state 0x14 (wording of the original; effect of 0x14 for this boss is not ported)
  // Change relative to the original: in the original, 0x14 is started on every free tick of the health window, so the boss
  // jumps continuously and can hardly be hit. Here, between jumps it fights on the ground for 60 free ticks.
  static int cd[64];
  if (slot >= 0 && slot < 64) {
    if (o.health > 0x32) cd[slot] = 0;
    else if (cd[slot] > 0) cd[slot]--;
    if (o.health <= 0x32 && o.health >= 0x1E && cd[slot] == 0) { st2(o, 0x14, 42, 0); cd[slot] = 60; }
  }
}
