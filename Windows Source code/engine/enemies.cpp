#include <chrono>
#include <cstdlib>
#include <cstdio>
#include "enemies.h"
#include "../src/pg_waves.h"
#include <cstring>
#include <algorithm>
#include <cstdio>

void clamp_playfield(const GameState& g, int& x, int& y);
void object_update(GameState& g, int slot);

namespace {
// State -> (counter offset, length offset, table base, step) per ENEMY_STATES.md
struct SA { int s, c, l, t, st; };
const SA SAT[] = {
    {0x00, 3, 5, 0x3C, 3}, {0x03, 6, 8, 0x3F, 3}, {0x04, 9, 0x0B, 0x57, 3}, {0x09, 0x15, 0x17, 0x24F, 3},
    {0x0C, 0x1B, 0x1D, 0x282, 3}, {0x0D, 0x1E, 0x20, 0x2BE, 3}, {0x0E, 0x21, 0x23, 0x2FA, 3},
    {0x0F, 0x0C, 0x0E, 0x6F, 6}, {0x10, 0x0F, 0x11, 0xE7, 6}, {0x11, 0x12, 0x14, 0x15F, 6},
    {0x14, 0x2A, 0x2C, 0x3BD, 6}, {0x15, 0x2D, 0x2F, 0x435, 6}, {0x16, 0x30, 0x32, 0x4AD, 6}, {0x17, 0x33, 0x35, 0x525, 6},
    {0x32, 0x36, 0x38, 0x372, 3}, {0x33, 0x39, 0x3B, 0x3AE, 3}, {0x65, 0x24, 0x26, 0x336, 3}};
const SA* find_sa(int s) { for (auto& a : SAT) if (a.s == s) return &a; return nullptr; }
inline uint8_t* raw(PgObject& o) { return reinterpret_cast<uint8_t*>(&o); }
inline const uint8_t* raw(const PgObject& o) { return reinterpret_cast<const uint8_t*>(&o); }
inline int16_t rd16(const uint8_t* p) { return (int16_t)(p[0] | p[1] << 8); }
struct Rec { int frame, dx, dy; };
Rec record(const PgObject& o, const SA& a, int k) {
    const uint8_t* p = raw(o) + a.t + a.st * k;
    if (a.st == 3) return {(int8_t)p[0], (int8_t)p[1], (int8_t)p[2]};
    return {rd16(p), rd16(p + 2), rd16(p + 4)};
}
void deactivate(PgObject& o) { o.active = 0; o.b3 = 0; }
}

bool EnemyWorld::load(const pg::Archive& data, const pg::Archive& fx4, int level_no) {
    level = level_no; tpl.clear();
    const int rec = 9 + level_no;                     // records 10..16 = levels 1..7
    const uint8_t* r = data.record(rec);
    size_t n = (data.record_size(rec) - 99) / 1507;
    for (size_t i = 0; i < n; i++) tpl.emplace_back(r + 99 + i * 1507, r + 99 + (i + 1) * 1507);
    // FX4 slots per level loader (blocks of 3047:000C calls in the EXE)
    static const int SETS[8][16] = {
        {},
        /*L1*/ {5, 14, -1, -1, 66, 3, 6, 22, 7, 12, 10, -1, -1, -1, -1, 38},
        /*L2*/ {47, -1, -1, -1, 68, 34, 35, 33, 1, 12, 16, 17, -1, -1, -1, 39},
        /*L3*/ {65, -1, -1, -1, 69, -1, -1, 22, 8, 12, 15, 19, -1, 0, -1, 40},
        /*L4*/ {47, -1, -1, -1, 70, 59, 60, 36, 9, 12, 15, 10, -1, -1, -1, 63},
        /*L5*/ {29, -1, -1, -1, 71, 4, 58, 37, 2, 12, 0, 48, -1, -1, -1, 74},
        /*L6*/ {55, -1, -1, -1, 72, 61, 62, 11, 28, 12, 64, -1, -1, -1, -1, 80},
        /*L7*/ {82, 83, -1, -1, 73, 45, 46, 75, 30, 12, 10, 76, -1, -1, -1, 81}};
    for (int i = 0; i < 16; i++) { slot[i] = pg::SpriteSet(); if (SETS[level_no][i] >= 0) pg::load_sprite_set(fx4, SETS[level_no][i], slot[i]); }
    g = GameState();
    g.level = (int16_t)level_no;
    for (auto& q : proj) q = EProj(); c66c = c670 = c66e = 0; bound = 0; end_wait = 0; level_done = false; hint = 0; scene_trigger = 0; frame = 0;
    return !tpl.empty();
}

void EnemyWorld::spawn(int t, int type, int x, int y, int hp, int state, int facing, int cam) {
    int i = 0; while (i < 7 && g.obj[i].active) i++;
    if (i == 7 || t < 0 || t >= (int)tpl.size()) return;
    PgObject& o = g.obj[i]; std::memcpy(&o, tpl[t].data(), 1507);
    uint8_t* p = raw(o);
    if (type) o.type = (int16_t)type;
    o.x = (int16_t)(cam + x); o.y = (int16_t)y;
    o.health = (int16_t)hp; p[0x5A7] = hp & 255; p[0x5A8] = (hp >> 8) & 255;
    o.state = (uint8_t)state; o.facing = (int8_t)facing;
    o.active = 1; o.target = 0;   // one player only
    if (type == 0x150 || type == 0x153) {       // item color variants: frame shift by +3 / +6
        int d = type == 0x150 ? 3 : 6;
        p[0x3C] = (uint8_t)d;
        for (int k = 0; k < 5; k++) p[0x24F + 3 * k] = (uint8_t)d;
        for (int k = 0; k < 20; k++) {
            if ((int8_t)p[0x282 + 3 * k] >= 0) { p[0x282 + 3 * k] += d; p[0x2FA + 3 * k] += d; }
        }
    }
}

void EnemyWorld::start_level(int cam) {
    const PgWave& w = PG_INIT[level - 1];
    for (int k = 0; k < w.n; k++) { auto& s = w.s[k]; spawn(s.tmpl, s.type, s.x, s.y, s.hp, s.state, s.facing, cam); }
}

int EnemyWorld::alive() const {
    int n = 0;
    for (auto& o : g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350)) n++;
    return n;
}

extern int16_t g_throw_dir;     // DS:0x3468, pg_ai2.cpp

static void end_state(PgObject& o, int level, int px, int py, int pdir) {
    uint8_t* p = raw(o);
    const SA* a = find_sa(o.state);
    switch (o.state) {
        case 0: case 3: if (a) p[a->c] = 0; break;
        case 0x0E: case 0x65: deactivate(o); break;
        case 0x33: o.state = 0x32; p[0x36] = 0; break;     // 125e:0007: still held after the hit
        case 0x0D: if (o.health <= 0) deactivate(o); else { o.state = 4; p[0x09] = 0; } break;
        case 0x10:   // 125e:357A: end of attack; for type 0 the row shifts by 3
            o.state = 0; p[3] = 0; p[0x0F] = 0;
            if (o.type == 0) o.y = (int16_t)(o.y + (o.facing == -1 ? -3 : 3));
            break;
        case 0x11:   // 125e:4076
            if (level == 1) {
                if (o.health < 0x14) { o.state = 0x15; p[0x2D] = 0; }
                else { p[0x12] = 0; o.state = 0x11; o.health--; }
            } else { o.state = 0; p[3] = 0; p[0x12] = 0; }
            break;
        case 0x14:
            if (level == 1 || level == 3) { o.state = 0x15; p[0x2D] = 0; } else { o.state = 0x0F; p[0x0C] = 0; }
            break;
        case 0x15:
            if (o.type == 77) {          // 125e:4CC3: the enemy appears next to the player
                o.state = 0x0F; p[0x0C] = 6;
                if (pdir == -1) { o.x = (int16_t)(px + 0x14); o.facing = -1; } else { o.x = (int16_t)(px - 0x32); o.facing = 1; }
                o.y = (int16_t)py;
            } else { o.state = 0; p[3] = 0; p[0x2D] = 0; }
            break;
        case 0x16: o.state = 0x11; p[0x12] = 0; break;
        default: o.state = 0; p[3] = 0; if (a) p[a->c] = 0; break;
    }
}

void EnemyWorld::hit_player(int dmg, bool back) {
    if (!pvuln || got_hit || atk_blocked) return;   // pvuln/got_hit - for the current target cur; PORT CHANGE: the hit sound does not play while the hero is blinking (invulnerable)
    if (getenv("PG_SNDLOG")) std::fprintf(stderr, "HITP vuln=%d\n", (int)pvuln);
    play_sound(0);
    if (getenv("PG_DBG")) std::fprintf(stderr, "hit f=%d dmg=%d back=%d\n", frame, dmg, (int)back);
    got_hit = true; pl[cur].got = true; dmg_p[cur] += dmg; back_p[cur] = back;
    add_fx(pl[cur].x + 0x35, pl[cur].y + 28, dmg >= 15);
}

static inline bool is_prop(const PgObject& o) { return o.type >= 333 && o.type <= 350; }   // destructible objects: wider hit zone (PORT CHANGE)
static long long now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
void EnemyWorld::add_fx(int x, int y, bool big) {   // hit spark (set 23, frames 0x34/0x35); position and duration are a hypothesis
    for (auto& f : fx) if (f.t0 < 0 || frame - f.t0 >= 6 || now_ms() - f.ms >= 250) { f = {x, y, big ? 0x35 : 0x34, frame, now_ms()}; return; }
}

int EnemyWorld::new_proj(int base, int len, int x, int y, int z, int dir, int speed) {
    for (int i = 0; i < 10; i++) if (!proj[i].active) {
        proj[i] = {1, 0, base, len, x, y, z, dir, speed};
        if (getenv("PG_DBG")) std::fprintf(stderr, "proj f=%d base=%d x=%d y=%d dir=%d\n", frame, base, x, y, dir);
        return i;
    }
    return -1;
}

// 2211:01E9 + 2211:0006 + 2211:00D2 (frame counter)
void EnemyWorld::proj_step(int px, int py, int cam) {
    for (auto& q : proj) {
        if (!q.active) continue;
        if (q.dir == -1 && q.x < 1) { q.active = 0; continue; }
        if (q.dir == 1 && q.x >= cam + 0x140) { q.active = 0; continue; }
        if (py - 6 <= q.y && q.y <= py + 6 && px <= q.x && q.x <= px + 0x23) hit_player(10, q.dir == pdir);
        if (q.dir != 3) q.x += q.dir * q.speed;
        if (q.ctr == q.len - 1) { if (q.dir == 3) { q.active = 0; continue; } q.ctr = -1; }
        q.ctr++;
    }
}

void EnemyWorld::draw_proj(uint8_t* fb, int w, int h, int cam) const {
    for (auto& q : proj) {
        if (!q.active) continue;
        int fr = q.ctr + q.base + 0x39;
        if (fr >= 0 && fr < (int)slot[7].s.size()) pg::blit(fb, w, h, slot[7].s[fr], q.x - cam, q.y + q.z, q.dir == 1);
    }
}

// Handlers for states 0x10, 0x11, 0x14, 0x15 (125e:23BE, 361F, 4372, 49ED). ctr - counter after increment.
void EnemyWorld::attack_state(PgObject& o, int idx, int ctr, int px, int py, int cam) {
    uint8_t* p = raw(o);
    const int f = o.facing == 0 ? -1 : o.facing;
    const bool back = (f == pdir);
    const int dmgB = rd16(p + 0x5AB), ez = rd16(p + 0x5DF), t = o.type;
    const bool far0 = o.in_range_far[0] == 1, near0 = o.in_range_near[0] == 1;
    auto spawn_at_player = [&]() {      // the enemy appears next to the player (0x14 on level 5)
        o.y = (int16_t)py;
        if (pdir == -1) { o.x = (int16_t)(px + 0x14); o.facing = -1; } else { o.x = (int16_t)(px - 0x32); o.facing = 1; }
    };
    if (ctr == 1 && getenv("PG_DBG")) std::fprintf(stderr, "state 0x%X type %d\n", o.state, t);
    if (o.state == 0x10) {
        switch (t) {
        case 2: case 53: case 54:
            o.y = (int16_t)(o.y + g_throw_dir);
            if (far0 && ctr >= 6 && ctr <= 9) hit_player(dmgB, back);
            break;
        case 3: case 22: case 23: case 24: case 900:
            if (far0 && ctr >= 6 && ctr <= 9) hit_player(dmgB, back);
            break;
        case 77:
            if (far0 && ctr >= 4 && ctr <= 8) hit_player(dmgB, back);
            break;
        case 4: case 200: case 400:
            if (ctr == 7) new_proj(t == 4 ? 4 : 0, 1, f == -1 ? o.x : o.x + 0x78, o.y, ez, f, 25);
            break;
        case 13:
            if (near0 && pvuln && !got_hit) { hit_player(10, back); o.state = 0; p[3] = 0; }
            break;
        case 44: case 500: case 700:
            if (ctr == 3) new_proj(t == 44 ? 5 : 0, t == 44 ? 3 : 2, (o.box_x1 + o.box_x2) / 2, o.y, ez, f, 25);
            break;
        case 300: case 600:
            if (ctr >= 6 && ctr <= 10 && std::abs(o.y - py) <= 8) {
                bool ok = f == -1 ? (o.box_x1 - 0x28 >= px + 10 && o.box_x1 - 0x28 <= px + 0x2D)
                                  : (o.box_x2 + 0x28 >= px - 10 && o.box_x2 + 0x28 <= px + 0x19);
                if (ok) hit_player(dmgB, back);
            }
            break;
        case 100:
            o.y = (int16_t)(o.y + g_throw_dir); o.x = (int16_t)(o.x + 5 * f);
            if (ctr == 9) {
                shake = 1;
                bool zone = o.x + 0x32 >= px && o.x + 0x32 <= px + 0x64 && std::abs(o.y - py) <= 8;
                hit_player(zone ? 15 : 7, back);
            }
            break;
        case 800:
            if (ctr >= 3 && ctr <= 10 && py - 12 < o.y && py + 12 > o.y && px + 0x32 > o.x && px + 0x32 < o.x + 0x64) hit_player(dmgB, false);
            break;
        }
    } else if (o.state == 0x11) {
        switch (t) {
        case 200:
            if (ctr == 6) for (int i = 0; i < 8; i++) proj[i] = {1, 0, 1, 2, f == -1 ? o.x - 0x14 : o.x + 0x64, 0x32 + 0x14 * i, 0, f, 20};
            if (ctr >= 5 && ctr <= 16) {
                if (f == -1) { if (px < o.x - 10) push_p[cur] -= 10; }
                else if (px > o.x + 0x64) push_p[cur] += 15;
                for (int k = 0; k < 7; k++) if (k != idx && g.obj[k].active == 1) {
                    PgObject& e = g.obj[k];
                    if (f == -1 && e.x < o.x - 10) e.x = (int16_t)(e.x - 15);
                    if (f == 1 && e.x > o.x + 0x64) e.x = (int16_t)(e.x + 15);
                }
            }
            break;
        case 300: case 600:
            if (ctr == 2) new_proj(0, 4, o.x + 0x5A, o.y, ez, f, 25);
            break;
        case 700:
            if (ctr == 7) new_proj(2, 3, px, py, ez, 3, 0);
            break;
        case 800: case 900:
            if (t == 800 && ctr >= 1 && ctr <= 5 && near0) hit_player(20, false);
            if (ctr >= 6 && ctr <= 13 && py >= o.y - 12 && py <= o.y + 12 && (f == -1 ? px <= o.x : px >= o.x)) hit_player(30, false);
            break;
        }
    } else if (o.state == 0x14) {
        if (level == 5) {
            if (ctr == 14) spawn_at_player();
        } else if (t == 100) {
            if (ctr == 5) { o.x = (int16_t)px; o.y = (int16_t)py; }
            else if (ctr == 11) {
                shake = 1;
                bool zone = o.x + 0x32 >= px && o.x + 0x32 <= px + 0x64 && std::abs(o.y - py) <= 10;
                hit_player(zone ? 15 : 7, false);
            }
        } else if (t == 900) {
            if (ctr >= 11 && ctr <= 15) (void)(proj[ctr - 10] = {1, 0, 2, 3, px, py, ez, 3, 0});
        }
    } else if (o.state == 0x15) {
        if (t == 500 && ctr == 11) for (int i = 0; i < 4; i++) proj[i] = {1, 0, 0, 2, cam + 0x140, 0x1E * i + 0x3C, 0, -1, 25};
        if (t == 500 && ctr >= 1 && ctr <= 16 && std::abs(py - o.y) > 6) o.y = (int16_t)(o.y + (py > o.y ? 3 : -3));   // PORT FIX: the boss jumps into the hero's row (otherwise it kept jumping in place, invulnerable)
        if (t == 800 && ctr >= 1 && ctr <= 8) {
            o.x = (int16_t)(o.x + (px > o.x ? 25 : -25));
            o.y = (int16_t)(o.y + (py > o.y ? 10 : -10));
            if (near0) hit_player(20, false);
        }
    }
}

// 1EFC:000C: enemy target selection. With two players in the game - the nearest by |dx|+|dy|; otherwise whoever is present.
void EnemyWorld::retarget(PgObject& o) {
    if (pl[0].active && pl[1].active) {
        int d0 = std::abs(o.y - pl[0].y) + std::abs(o.x - pl[0].x), d1 = std::abs(o.y - pl[1].y) + std::abs(o.x - pl[1].x);
        o.target = d0 < d1 ? 0 : 1;
    } else o.target = pl[0].active ? 0 : 1;
}

void EnemyWorld::step(const PInfo in[2], int cam) {
    frame++;
    g.camera_x = (int16_t)cam;
    for (int k = 0; k < 2; k++) {
        pl[k].active = in[k].active; pl[k].x = in[k].x; pl[k].y = in[k].y; pl[k].dir = in[k].dir; pl[k].state = in[k].state; pl[k].vuln = in[k].vuln; pl[k].got = false;
        g.player[k].active = in[k].active; g.player[k].x = (int16_t)in[k].x; g.player[k].y = (int16_t)in[k].y; g.player[k].state = (uint8_t)in[k].state; g.player[k].dir = (int8_t)in[k].dir;
        dmg_p[k] = 0; back_p[k] = false; push_p[k] = 0;
    }
    shake = 0;
    int px = pl[0].active ? pl[0].x : pl[1].x;
    if (pl[0].active && pl[1].active) px = std::max(pl[0].x, pl[1].x);   // for waves: the lead player
    // waves (2A0B:0408, 2A0B:4401, 371E:0000)
    if (alive() == 0 && c66c == 0 && c670 == 0) { c66c = 1; bound += 320; hint = 12; }
    if (c66c == 1 && px >= bound) c66c = 2;
    if (c66c == 2) {
        for (auto& o : g.obj) deactivate(o);
        const PgWave& w = PG_WAVES[level - 1][c66e];
        for (int k = 0; k < w.n; k++) { auto& s = w.s[k]; spawn(s.tmpl, s.type, s.x, s.y, s.hp, s.state, s.facing, cam); }
        static const struct { int l, w, d; } ADJ[] = {{1, 0, 150}, {1, 6, -150}, {2, 6, -16}, {7, 4, -80}, {7, 6, 80}};
        for (auto& a : ADJ) if (a.l == level && a.w == c66e) bound += a.d;
        if ((level == 1 && c66e == 1) || (level == 7 && c66e == 5)) scene_trigger = 1;
        if (c66e == 6) c670 = 1;
        c66e++; c66c = 0;
    }
    if (c670 == 1 && alive() == 0 && !level_done) { if (++end_wait >= 10) level_done = true; /* was 20 (final-v2) */ }
    if (getenv("PG_TRACE")) for (auto& o : g.obj) if (o.active == 1 && o.type >= 100 && !(o.type >= 333 && o.type <= 350)) std::fprintf(stderr, "T%d t%d st=%02x x=%d y=%d hp=%d cam=%d px=%d\n", frame, o.type, o.state, o.x, o.y, o.health, cam, px);
    // AI and state tick
    for (int i = 0; i < 7; i++) {
        PgObject& o = g.obj[i];
        if (o.active != 1) continue;
        if (!pl[o.target & 1].active) retarget(o);
        object_update(g, i);
        cur = o.target & 1; if (!pl[cur].active) cur = pl[0].active ? 0 : 1;
        const int px = pl[cur].x, py = pl[cur].y;
        pdir = pl[cur].dir; pvuln = pl[cur].vuln; got_hit = pl[cur].got;
        if (const char* fs = getenv("PG_FORCE")) { int st = (int)strtol(fs, 0, 0); if (o.type >= 77 && frame % 70 == 5 && o.state != st && o.state < 0x0C) { o.state = (uint8_t)st; const SA* a = find_sa(st); if (a) raw(o)[a->c] = 0; } }
        // HYPOTHESIS: enemies do not leave the screen ([cam, cam+300]); in the original this is probably done by the state code or elsewhere
        if (o.active != 1) continue;
        const SA* a = find_sa(o.state);
        if (!a) continue;
        uint8_t* p = raw(o);
        int ctr = p[a->c], len = p[a->l];
        if (ctr >= len) {
            // attack 0xF/0x10 has already played out: transition
            end_state(o, level, px, py, pdir);
            if (o.active == 1) retarget(o);
            continue;
        }
        p[a->c] = (uint8_t)++ctr;
        Rec r = record(o, *a, ctr);
        int f = o.facing == 0 ? -1 : o.facing;
        o.x = (int16_t)(o.x + r.dx * f);
        if (o.state == 0x32 && !grab_flag) { o.state = 0; p[3] = 0; }       // the player stopped holding - the enemy is free
        { int l, r; atk_blocked = false;   // PORT CHANGE: an enemy that is less than half visible does not hit the hero (except the type 99 runner)
          if (o.type != 99 && spr_ext(o, l, r) && r > l) { int v = std::max(0, std::min(r, cam + 303) - std::max(l, cam + 16)); atk_blocked = v * 2 < (r - l); } }
        // enemy hits on the player: state 0xF - mid-animation, 0x10 - on frames 6-9 (hypothesis for 0xF)
        if (o.state == 0x0F) {
            if (ctr == (len + 1) / 2 && o.in_range_near[0] == 1) { hit_player(rd16(p + 0x5A9), f == pdir); dmg_dir = f; }
        } else if (o.state >= 0x10 && o.state <= 0x15) attack_state(o, i, ctr, px, py, cam);
        pl[cur].got = got_hit; atk_blocked = false;
    }
    for (int k = 0; k < 2; k++) if (pl[k].active) { cur = k; pdir = pl[k].dir; pvuln = pl[k].vuln; got_hit = pl[k].got; proj_step(pl[k].x, pl[k].y, cam); pl[k].got = got_hit; }
    // HYPOTHESIS: enemies do not leave the screen [cam, cam+300]; in the original other code does this
    // PORT CHANGE: an enemy does not hide behind the edge of the visible area (screen 16..303 from the camera). The knockback after a hit (0xC/0xD/0xE/0x65) is left alone,
    // after it and in the other states the enemy returns into frame by 12 px per tick until its sprite is fully visible.
    // An attack (0xF/0x10/0x11) started from beyond the edge is canceled for regular enemies - the enemy walks into frame.
    for (auto& o : g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350) && o.type != 99) {
        const int s = o.state;
        o.x = (int16_t)std::min(std::max((int)o.x, cam - 140), cam + 400);   // hard limit so the enemy does not get lost
        if (s == 0x0C || s == 0x0D || s == 0x0E || s == 0x65) continue;
        int l, r;
        if (!spr_ext(o, l, r)) { o.x = (int16_t)std::min(std::max((int)o.x, cam), cam + 260); continue; }
        if (r - l > 280) continue;
        int need = 0;
        if (l < cam + 16) need = cam + 16 - l; else if (r > cam + 303) need = cam + 303 - r;
        if (!need) continue;
        o.x = (int16_t)(o.x + std::max(-12, std::min(12, need)));
        if (o.type < 100 && std::abs(need) > 24 && (s == 0x0F || s == 0x10 || s == 0x11)) {
            uint8_t* p = raw(o); o.state = 3; p[6] = 0; o.facing = (int8_t)(need > 0 ? 1 : -1);
        }
    }
}

int EnemyWorld::player_hit(int x0, int x1, int py, int dy_tol, int dmg, bool light, int dir) {
    if (dir) pdir = dir;
    int n = 0;
    for (auto& o : g.obj) {
        if (o.active != 1) continue;
        int s = o.state;
        if (s == 0x0C || s == 0x0D || s == 0x0E || s == 0x14 || s == 0x15 || s == 0x16 || s == 0x17 || s == 0x65) continue;
        if (getenv("PG_SWEEP")) std::fprintf(stderr, "SW dy=%d (enemy y=%d hero py=%d) type=%d\n", o.y - py, o.y, py, o.type);
        if (std::abs(o.y - py) > dy_tol + (is_prop(o) ? 14 : 0)) continue;
        const int W = is_prop(o) ? 22 : 5;   // hit zone tolerance: was +15 px, narrowed at the player's request (hits looked contactless); 5 is a hypothesis
        if (!((o.box_x1 - W <= x0 && x0 <= o.box_x2 + W) || (o.box_x1 - W <= x1 && x1 <= o.box_x2 + W))) continue;   // x0, x1 - probe points
        o.health = (int16_t)(o.health - dmg);
        add_fx(std::min(std::max(x0, (int)o.box_x1), (int)o.box_x2), o.y + 28, !light || o.health < 1);
        uint8_t* p = raw(o);
        if (o.health < 1) { play_sound(o.type >= 0x12D && o.type <= 0x15D ? 7 : 5); o.state = 0x0E; p[0x21] = 0; o.facing = (int8_t)-pdir; if (on_kill) on_kill(o); }
        else if (light) { play_sound(0); o.state = 9; p[0x15] = 0; }
        else { play_sound(0); o.state = 0x0C; p[0x1B] = 0; }
        n++;
    }
    return n;
}

// Grab (04DA): enemy in state 3, type < 100, no shield, |dy| 1..4, zone dir -1: +0x28/+0x1E, dir +1: +0x50/+0x46
int EnemyWorld::grab_try(int px, int py, int dir) {
    for (int i = 0; i < 7; i++) {
        PgObject& o = g.obj[i];
        if (o.active != 1 || o.state != 3 || o.type >= 100 || rd16(raw(o) + 1505) != 0) continue;
        int d = py - o.y; if (!((d >= -4 && d <= -1) || (d >= 1 && d <= 4))) continue;
        auto in = [&](int v) { return o.box_x1 <= v && v <= o.box_x2; };
        if (!(dir < 0 ? (in(px + 0x28) || in(px + 0x1E)) : (in(px + 0x50) || in(px + 0x46)))) continue;
        o.state = 0x32; raw(o)[0x36] = 0; o.facing = (int8_t)-dir;
        return i;
    }
    return -1;
}
bool EnemyWorld::grab_active() const { for (auto& o : g.obj) if (o.active == 1 && (o.state == 0x32 || o.state == 0x33)) return true; return false; }
// Hit on the held enemy (0x28 -> 0x29): health -5, score +5. Result: 0 no target, 1 enemy alive and stays (0x33), 2 enemy released (0xC) or killed (0xE).
int EnemyWorld::grab_punch(int hits, int& score) {
    for (auto& o : g.obj) {
        if (o.active != 1 || o.state != 0x32) continue;
        uint8_t* p = raw(o);
        o.health = (int16_t)(o.health - 5); score += 5;
        if (o.health < 1) { play_sound(5); o.state = 0x0E; p[0x21] = 0; return 2; }
        if (hits < 3) { o.state = 0x33; p[0x39] = 0; return 1; }
        o.state = 0x0C; p[0x1B] = 0; return 2;
    }
    return 0;
}
// Throw 0x12 (A on combo tick 4/8/13): enemy nearby (type < 100, no shield), |dy| <= 8; health -8 (-16 at power > 0x45); alive - 0xD, otherwise 0x65
int EnemyWorld::finisher(int px, int py, int dir, int& power) {
    for (auto& o : g.obj) {
        int s = o.state;
        if (o.active != 1 || o.type >= 100 || rd16(raw(o) + 1505) != 0) continue;
        if (s == 0x0C || s == 0x0D || s == 0x0E || s == 0x65 || s == 0x14 || s == 0x15 || s == 0x16) continue;
        if (std::abs(o.y - py) > 8) continue;
        auto in = [&](int v) { return o.box_x1 <= v && v <= o.box_x2; };
        if (!(dir < 0 ? (in(px) || in(px + 0x14)) : (in(px + 0x28) || in(px + 0x46)))) continue;
        uint8_t* p = raw(o);
        if (power > 0x45) { o.health = (int16_t)(o.health - 8); power++; }
        o.health = (int16_t)(o.health - 8);
        o.facing = (int8_t)dir;
        if (o.health > 0) { play_sound(0); o.state = 0x0D; p[0x1E] = 1; }
        else { play_sound(0); o.state = 0x65; p[0x24] = 1; }
        return 1;
    }
    return 0;
}

// Player projectile (2260:3CA6, beginning): enemy is active, |enemy_y - projectile_y| <= 6, box_x1 <= x+0xF <= box_x2; enemy states are not checked.
// Damage dmg, score dmg*B0, death: state 0xE (counter 0, no item dropped), otherwise 0xC; enemy facing = -projectile direction.
int EnemyWorld::proj_hit(int x, int y, int dmg, int dir, int& score) {
    int n = 0;
    for (auto& o : g.obj) {
        if (o.active != 1) continue;   // destructible objects (333..350) are hit like enemies
        const int pm = is_prop(o) ? 14 : 0;
        const int ey = 4, ex = 8;   // port change: the hit zone of a thrown item is slightly larger than the original (+-4 on Y, +-8 on X)
        if (o.y - 6 - pm - ey > y || y > o.y + 6 + pm + ey) continue;
        if (!(o.box_x1 - pm - ex <= x + 0xF && x + 0xF <= o.box_x2 + pm + ex)) continue;
        uint8_t* p = raw(o);
        o.health = (int16_t)(o.health - dmg); score += dmg;
        if (o.health < 1) { play_sound(o.type >= 0x12D && o.type <= 0x15D ? 7 : 5); o.state = 0x0E; p[0x21] = 0; }
        else { play_sound(0); o.state = 0x0C; p[0x1B] = 0; }
        o.facing = (int8_t)-dir;
        n++;
    }
    return n;
}

// Jump hits (7/0x1A) and running hits (2): zone points are needed for dir -1 (pl) and dir +1 (pr); |dy| <= 8 on the enemy's Y.
int EnemyWorld::move_hit(int px, int py, int dir, bool mech, std::initializer_list<int> pl, std::initializer_list<int> pr, int dmg, int, bool drop, bool, int) {
    int n = 0;
    for (auto& o : g.obj) {
        if (o.active != 1) continue;
        int s = o.state;
        if (s == 0x0C || s == 0x0D || s == 0x0E || s == 0x14 || s == 0x15 || s == 0x16) continue;
        if (std::abs(o.y - py) > 8 + (is_prop(o) ? 14 : 0)) continue;
        bool z = false; const int mm = is_prop(o) ? 22 : 5;
        for (int d : (dir < 0 ? pl : pr)) if (o.box_x1 - mm <= px + d && px + d <= o.box_x2 + mm) z = true;
        if (!z) continue;
        uint8_t* p = raw(o);
        o.health = (int16_t)(o.health - dmg);
        add_fx(std::min(std::max(px + *(dir < 0 ? pl : pr).begin(), (int)o.box_x1), (int)o.box_x2), o.y + 28, true);
        o.facing = (int8_t)-dir;
        if (o.health < 1) { play_sound(o.type >= 0x12D && o.type <= 0x15D ? 7 : 5); o.state = 0x0E; p[0x21] = 1; if (drop && on_kill) on_kill(o); }
        else { play_sound(0); o.state = 0x0C; p[0x1B] = 1; }
        n++;
    }
    return n;
}

// Player special hits 0x10/0x11 (2260:3CA6). kind: 0x10 or 0x11; returns the number of hits.
// power - the player's DS+1248 counter, energy - player energy, score - score.
int EnemyWorld::special_hit(int kind, int px, int py, int dir, int level, int& power, int& energy, int& score) {
    int n = 0;
    for (auto& o : g.obj) {
        if (o.active != 1) continue;
        int s = o.state;
        if (s == 0x0C || s == 0x0D || s == 0x0E || s == 0x14 || s == 0x15 || s == 0x16) continue;
        const int sm = is_prop(o) ? 20 : 0, sy = is_prop(o) ? 14 : 0;
        auto in = [&](int v) { return o.box_x1 - sm <= v && v <= o.box_x2 + sm; };
        uint8_t* p = raw(o);
        int face;
        if (kind == 0x10) {
            if (std::abs(o.y - py) > 0x0C + sy) continue;
            bool z = dir < 0 ? (in(px + 0x28) || in(px + 0x14)) : (in(px + 0x50) || in(px + 100));
            if (!z) continue;
            if ((level == 3 || level == 7 || level == 8) && rd16(p + 1505) == 1) { o.state = 0x14; p[42] = 1; energy -= 5; return n; }
            o.health = (int16_t)(o.health - (power < 0x46 ? 10 : 20));
            power += 2; energy -= 3; if (energy < 1) energy = 1;
            face = -dir;
        } else {
            if (std::abs(o.y - py) > 0x14 + sy) continue;
            bool l = in(px - 10) || in(px + 0x14) || in(px + 0x32), r = in(px + 0x50) || in(px + 0x6E);
            if (!l && !r) continue;
            o.health = (int16_t)(o.health - 20);
            power += 3;
            face = l ? 1 : -1;
        }
        score += 0x14;
        o.facing = (int8_t)face;
        if (o.health < 1) { play_sound(o.type >= 0x12D && o.type <= 0x15D ? 7 : 5); o.state = 0x0E; p[0x21] = 1; }     // no item drops (branch 3CA6 does not call it)
        else { play_sound(0); o.state = 0x0C; p[0x1B] = 1; }
        n++;
    }
    return n;
}


// Bounds of the opaque part of the enemy's current frame on X (world coordinates); same frame selection as in draw.
bool EnemyWorld::spr_ext(const PgObject& o, int& l, int& r) const {
    const SA* a = find_sa(o.state); if (!a) return false;
    const uint8_t* p = raw(o);
    int ctr = std::min<int>(p[a->c], p[a->l]);
    Rec rr = record(o, *a, ctr);
    int sl = rd16(p + 0x5AF), fr = rr.frame;
    if (o.type >= 100) { if (fr >= 13) { fr -= 13; sl++; } } else sl += 8;
    if (sl < 0 || sl > 15 || fr < 0 || fr >= (int)slot[sl].s.size()) return false;
    const pg::Sprite& sp = slot[sl].s[fr];
    int c0 = sp.w, c1 = -1;
    for (int j = 0; j < sp.h; j++) for (int i = 0; i < sp.w; i++) if (sp.mask[j * sp.w + i]) { c0 = std::min(c0, i); c1 = std::max(c1, i); }
    if (c1 < 0) return false;
    if (o.facing == 1) { int t = sp.w - 1 - c1; c1 = sp.w - 1 - c0; c0 = t; }
    l = o.x + c0; r = o.x + c1; return true;
}

void EnemyWorld::draw(uint8_t* fb, int w, int h, int cam, const std::function<void(int)>& before, const std::function<void()>& after_objs) const {
    int order[7], n = 0;
    for (int i = 0; i < 7; i++) if (g.obj[i].active == 1) order[n++] = i;
    for (int a = 1; a < n; a++) for (int b = a; b > 0 && g.obj[order[b]].y < g.obj[order[b - 1]].y; b--) std::swap(order[b], order[b - 1]);   // depth: farther (smaller Y) is drawn first
    for (int k = 0; k < n; k++) {
        const PgObject& o = g.obj[order[k]];
        if (before) before(o.y);   // heroes standing higher (farther) than this object are drawn before it and are overlapped by it
        const SA* a = find_sa(o.state); if (!a) continue;
        const uint8_t* p = raw(o);
        int ctr = std::min<int>(p[a->c], p[a->l]);
        Rec r = record(o, *a, ctr);
        int sl = rd16(p + 0x5AF), fr = r.frame;
        if (o.type >= 100) { if (fr >= 13) { fr -= 13; sl++; } } else sl += 8;
        if (sl < 0 || sl > 15 || fr < 0 || fr >= (int)slot[sl].s.size()) continue;
        int z = rd16(p + 0x5DF);
        if (getenv("PG_FEET")) std::fprintf(stderr, "SH dx=%d dy=%d f=%d ", rd16(p+0x5BF), rd16(p+0x5C1), o.facing), std::fprintf(stderr, "ENEMY type=%d st=%d y=%d z=%d dy=%d h=%d bottom=%d\n", o.type, o.state, o.y, z, r.dy, slot[sl].s[fr].h, o.y + z + r.dy + slot[sl].s[fr].h);
        pg::blit(fb, w, h, slot[sl].s[fr], o.x - cam, o.y + z + r.dy, o.facing == 1);
        if (getenv("PG_OFF")) { const auto& sp = slot[sl].s[fr]; int a0 = o.x - cam, a1 = a0 + sp.w, v0 = std::max(a0, 16), v1 = std::min(a1, 304); int vis = std::max(0, v1 - v0);
            std::fprintf(stderr, "OFF f=%d type=%d st=%02x scr=%d..%d vis=%d/%d box=%d..%d\n", frame, o.type, o.state, a0, a1, vis, sp.w, o.box_x1 - cam, o.box_x2 - cam); }
        // water splashes under the enemy (2260:0823 for the player; for enemies the position and states are a hypothesis)
        int sx = o.x + 0x14, tk = tickc ? *tickc : 0;
        if (slot[7].s.size() > 56 && ((lvl == 1 && sx > 0x62b && sx < 0x74a) || (lvl == 3 && sx > 0x40f && sx < 0x605)) && z + r.dy > -11) {
            int sf = o.state == 3 ? 0x33 + (tk & 3) : (o.state == 0xC || o.state == 0xD || o.state == 0xE) ? 0x37 + (tk & 1) : 0x36 + (tk & 1);
            pg::blit(fb, w, h, slot[7].s[sf], o.x + 10 - cam, o.y + 60, false);
        }
    }
    if (after_objs) after_objs();
    if (hudfx) for (auto& f : fx) if (f.t0 >= 0 && (getenv("PG_FXHOLD") || (frame - f.t0 < 6 && now_ms() - f.ms < 250)) && f.fr < (int)hudfx->s.size()) { const auto& sp = hudfx->s[f.fr]; pg::blit(fb, w, h, sp, f.x - sp.w / 2 - cam, f.y - sp.h / 2 + 8, false); }
    // shouts "AAAAK!" (drawn by the enemy draw loop, slot 1 = set 23, frames 0x36/0x37): death on tick 2 - large, ticks 3 of states 0xC/0xD/0xE - small
    if (hudfx) for (int k = 0; k < n; k++) {
        const PgObject& o = g.obj[order[k]];
        if (o.type >= 333 && o.type <= 350) continue;
        const uint8_t* p = raw(o);
        int fr = -1;
        if (o.state == 0x0E && p[0x21] == 2) fr = 0x36;
        else if ((o.state == 0x0C && p[0x1B] == 3) || (o.state == 0x0D && p[0x1E] == 3) || (o.state == 0x0E && p[0x21] == 3)) fr = 0x37;
        if (fr < 0 || fr >= (int)hudfx->s.size()) continue;
        int x = o.x - cam + (o.facing == -1 ? 0 : 0x1E);
        pg::blit(fb, w, h, hudfx->s[fr], x, o.y + 0x28 + fxdy, false);
    }
}
