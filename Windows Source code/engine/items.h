// Items and thrown weapons: port of 2260:3BCC (drop), 2260:38D8 (update and draw), 2260:384B (projectile), 2260:3CA6 (pickup and throw).
#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
#include "pg_data.h"
#include "../src/pg_items.h"

struct ItemPool { PgItem a[7]; int drop_slot = 0, drop_toggle = 0; };   // ground items shared by both players (DS:0978, DS:097A)
struct ItemWorld {
    ItemPool own; ItemPool* pool = &own;    // the second player's pool points to the first player's pool
    PgItem* it = own.a;
    void share(ItemWorld& master) { pool = master.pool; it = master.pool->a; }
    struct Proj { int active = 0, x = 0, y = 0, dir = 0, speed = 20, damage = 20, type = 6; } pr[3];   // held (G_3848) = hold, active (G_3842)
    int hold[3] = {0, 0, 0};
    int holding = 0;                        // +972
    int score = 0, energy_add = 0, charges = 0;
    int last_idx = -1;                      // index of the picked-up item (for the item panel, 3315:0204)

    bool load(const pg::Archive& data) {
        if (data.count() <= 32) return false;
        std::memcpy(it, data.record(32) + 99, 7 * sizeof(PgItem));
        for (int k = 0; k < 7; k++) it[k].state = 4;
        reset();
        return true;
    }
    void reset() { for (int k = 0; k < 7; k++) it[k].state = 4; for (int k = 0; k < 3; k++) { pr[k] = Proj(); hold[k] = 0; } holding = 0; pool->drop_slot = pool->drop_toggle = 0; }
    // 2260:3BCC: every second call releases an item from the next slot
    void drop(int x, int y, int dir) {
        if (!pool->drop_toggle) { pool->drop_toggle = 1; return; }
        pool->drop_toggle = 0;
        PgItem& p = it[pool->drop_slot];
        p.state = 0; p.arcStep = 1; p.dir = (int16_t)dir; p.x = (int16_t)x; p.y = (int16_t)y;
        if (++pool->drop_slot == 7) pool->drop_slot = 0;
    }
    // player hits on a combo tick: pickup. Returns true if picked up (the player enters state 8).
    // php - player energy (added and clamped to 100).
    static constexpr int PICK_MARGIN_X = 1, PICK_MARGIN_Y = 2;   // pickup zone margin, pixels (0 in the original)
    bool pickup(int px, int py, int pdir, int& php) {
        for (int k_ = 0; k_ < 7; k_++) { PgItem& p = it[k_];
            if (p.state != 1) continue;
            int yy = py + 70;
            if (yy < p.y + 0x41 - PICK_MARGIN_Y || yy > p.y + 0x55 + PICK_MARGIN_Y) continue;   // widened relative to the original (+-0 px) - items are easier to pick up
            int cx = p.x + 0x14;
            bool ok = pdir == -1 ? (px - PICK_MARGIN_X <= cx && cx <= px + 0x3C + PICK_MARGIN_X) : (px + 0x1E - PICK_MARGIN_X <= cx && cx <= px + 0x5A + PICK_MARGIN_X);
            if (!ok) continue;
            last_idx = k_;
            if (p.type == 0 || p.type == -3) { score += p.value; php = std::min(100, php + 5); p.state = 4; return true; }
            if (p.type == -1) { score += p.value; charges = std::min(6, charges + 1); p.state = 4; return true; }
            if (p.type == -2) { php = std::min(100, php + 0x28); p.state = 4; return true; }
            if (holding == 1) continue;          // weapon already in hand
            for (int k = 0; k < 3; k++) if (!hold[k]) { hold[k] = 1; pr[k].active = 0; pr[k].type = p.type; holding = 1; p.state = 4; return true; }
        }
        return false;
    }
    // weapon throw (state 0x13)
    bool throw_weapon(int px, int py, int pdir) {
        if (holding != 1) return false;
        for (int k = 0; k < 3; k++) if (hold[k] == 1) {
            hold[k] = 0; pr[k].active = 1; holding = 0;
            pr[k].dir = pdir; pr[k].x = px + 0x23; pr[k].y = py; pr[k].speed = 20; pr[k].damage = 20;
            return true;
        }
        return false;
    }
    // player knocked down: the weapon drops (branch 1D94)
    void lose_weapon(int px, int py) {
        if (holding != 1) return;
        holding = 0;
        for (int k = 0; k < 3; k++) if (hold[k] == 1) { hold[k] = 0; break; }
        for (int k_ = 0; k_ < 7; k_++) if (it[k_].state == 4) { PgItem& p = it[k_]; p.state = 3; p.x = (int16_t)px; p.y = (int16_t)py; p.raw[4] = 0; p.raw[5] = 0; break; }
    }
    static int rd16(const PgItem& p, int off) { const uint8_t* r = reinterpret_cast<const uint8_t*>(&p); return (int)(int16_t)(r[off] | r[off + 1] << 8); }
    // item step (2260:38D8, logic part)
    void step() {
        for (int k_ = 0; k_ < 7; k_++) { PgItem& p = it[k_];
            if (p.state == 0) {
                if (p.arcStep < rd16(p, 104)) {
                    p.arcStep++;
                    p.x = (int16_t)(p.x + rd16(p, 22 + 4 * p.arcStep) * p.dir);
                    if (p.x < 0x15) p.x = 0x14;
                } else p.state = 1;
            } else if (p.state == 3) {
                int c = rd16(p, 18);
                if (c < rd16(p, 116)) { c++; p.raw[4] = (uint8_t)c; p.raw[5] = (uint8_t)(c >> 8); }
                else p.state = 4;
            }
        }
    }
    bool draw_pool = true;     // for player 2, the shared item pool is drawn by player 1
    void draw(uint8_t* fb, int w, int h, int cam, const pg::SpriteSet& s15) const {
        auto put = [&](int x, int y, int fr, bool fl = false) { if (fr >= 0 && fr < (int)s15.s.size()) pg::blit(fb, w, h, s15.s[fr], x, y, fl); };
        for (int k_ = 0; draw_pool && k_ < 7; k_++) { PgItem& p = it[k_];
            if (p.state == 0) put(p.x - cam, rd16(p, 24 + 4 * p.arcStep) + p.y + 0x41, rd16(p, 102));
            else if (p.state == 1) put(p.x - cam, p.y + 0x46, rd16(p, 106));
            else if (p.state == 3) put(p.x - cam, rd16(p, 82 + 2 * rd16(p, 18)) + p.y + 0x46, 7);
        }
        for (auto& q : pr) if (q.active) put(q.x - cam, q.y, q.type, q.dir == 1);
    }
    // projectiles: movement and hits (hit(x0,x1,y,dy,dmg,dir) returns the number of hits)
    template <class F> void step_proj(F hit, int px) {
        // 2260:3CA6: x += speed*direction; the projectile disappears at x < -0x27 or x >= player X + 300
        for (auto& q : pr) {
            if (!q.active) continue;
            q.x += q.dir * q.speed;
            if (q.x < -0x27 || q.x >= px + 300) { q.active = 0; continue; }
            if (hit(q.x, q.y, q.damage, q.dir) > 0) q.active = 0;
        }
    }
};
