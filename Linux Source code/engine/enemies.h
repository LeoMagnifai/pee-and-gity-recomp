// Enemies and waves: port of 1054:019E (spawn), 371E:0000 (waves), 125E:0007 (state tick), 1EFC:0B55 (rendering).
// Uses the structures and AI from ../src (pg_types.h, pg_ai.cpp).
#pragma once
#include <cstdint>
#include <vector>
#include <functional>
#include <initializer_list>
#include "pg_data.h"
#include "../src/pg_types.h"

struct EnemyWorld {
    GameState g;
    std::vector<std::vector<uint8_t>> tpl;      // level enemy templates (DATA.DAT records 10..16), 1507 bytes each
    pg::SpriteSet slot[16];                     // level FX4 sprite slots
    int level = 1;
    int c66c = 0, c670 = 0, c66e = 0;           // DS:C66C (wait), C670 (boss released), C66E (wave number)
    int bound = 0;                              // DS:26FA (right boundary)
    int end_wait = 0; bool level_done = false;
    int hint = 0;                               // GO hint blinking
    int scene_trigger = 0;                      // 1: the wave asks to start the cutscene DS:3463 (L1) or DS:09F8 (L7)
    int frame = 0; int lvl = 0; const int* tickc = nullptr;

    bool load(const pg::Archive& data, const pg::Archive& fx4, int level_no);
    void spawn(int tmpl, int type, int x, int y, int hp, int state, int facing, int cam);
    void start_level(int cam);                  // initial enemies (PG_INIT)
    int  alive() const;                         // living enemies, excluding items (type 333..350)
    // One logic step. px,py - player 1 position, pstate - player state (for range flags).
    struct PInfo { bool active = false; int x = 0, y = 0, dir = 1, state = 0; bool vuln = true, got = false; };
    PInfo pl[2]; int cur = 0;     // players and the current target of the enemy being processed
    void step(const PInfo in[2], int cam);
    void retarget(PgObject& o);   // 1EFC:000C
    int pdir = 1;   // player facing direction: +1 right, -1 left (for type 3)
    void draw(uint8_t* fb, int w, int h, int cam, const std::function<void(int)>& before = nullptr, const std::function<void()>& after_objs = nullptr) const;
    bool spr_ext(const PgObject& o, int& l, int& r) const;   // opaque columns of the enemy's current frame (world X)
    bool atk_blocked = false;
    // Player hit: interval [x0,x1] on X, |dy| <= dy_tol, damage dmg, light = light reaction (state 9) or knockdown (0xC). Returns the number of hits.
    const pg::SpriteSet* hudfx = nullptr; int fxdy = 0;   // set 23 for hit shout effects
  int  player_hit(int x0, int x1, int py, int dy_tol, int dmg, bool light, int dir = 0);
    // Damage to the player accumulated over the step (from enemy attacks)
    // Enemy projectiles (DS:0x3ED2, 10 of them, 0x12 bytes each), 2211:00D2/01E9
    struct EProj { int active = 0, ctr = 0, base = 0, len = 1, x = 0, y = 0, z = 0, dir = 0, speed = 0; } proj[10];
    bool pvuln = true;          // for the current target: the player can be hit
    bool got_hit = false;       // for the current target: already hit during this step
    int  dmg_p[2] = {0, 0}; bool back_p[2] = {false, false};   // damage to the players per step; hit from behind (state 0xD instead of 0xC)
    int  push_p[2] = {0, 0};    // players' displacement from the shockwave (type 200)
    int  shake = 0;             // screen shake flag (DS:26EA)
    std::function<void(const PgObject&)> on_kill;   // called when killed by a player hit (item drop)
    int  special_hit(int kind, int px, int py, int dir, int level, int& power, int& energy, int& score);
    int  proj_hit(int x, int y, int dmg, int dir, int& score);
    int  move_hit(int px, int py, int dir, bool mech, std::initializer_list<int> pl, std::initializer_list<int> pr, int dmg, int score_each, bool drop, bool, int level);
    bool grab_flag = false;     // player is in state 0x28/0x29/0x12 (set by main)
    int  grab_try(int px, int py, int dir);
    bool grab_active() const;
    int  grab_punch(int hits, int& score);
    int  finisher(int px, int py, int dir, int& power);
    void hit_player(int dmg, bool back);
    struct Fx { int x = 0, y = 0, fr = 0, t0 = -1; long long ms = 0; } fx[8];
    void add_fx(int x, int y, bool big);
    void attack_state(PgObject& o, int idx, int ctr, int px, int py, int cam);
    int  new_proj(int base, int len, int x, int y, int z, int dir, int speed);
    void proj_step(int px, int py, int cam);
    void draw_proj(uint8_t* fb, int w, int h, int cam) const;
    int  dmg_dir = 0;
};
