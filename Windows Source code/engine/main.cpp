// P&G Special: port skeleton (SDL2). Shows the levels, camera scrolling, player 1 (idle and walking) and the music.
// Usage: pg_port <game folder> [--level N] [--dump file.ppm [--cam X] [--frames K]] [--no-audio]
// Keys: arrows left/right/up/down - walk, 1..7 - level, M - music on/off, F11 - fullscreen, Esc - quit.
#include <cctype>
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <mutex>
#include <algorithm>
#include "pg_data.h"
#include "pg_music_player.h"
#include "../src/pg_level.h"
#include "enemies.h"
#include "items.h"
void clamp_playfield(const GameState& g, int& x, int& y);

using namespace pg;

// Sounds: a single channel, a new sound cuts off the previous one; 8-bit PCM 8192 Hz from assets/sounds (348D:023C).
// Sound numbers 8 and above lock out all other sounds for 5 ticks (DS:137C).
#include <vector>
#include <unordered_map>
#include <cmath>
#include <type_traits>
static std::mutex g_mu;
struct Sfx {
    std::vector<uint8_t> d[11]; bool ok = false; int cur = -1; double pos = 0; int block = 0; bool enabled = false;
    bool load() {
        static const char* N[11] = {"00_1","01_pee01","02_3","03_gity02","04_pee04","05_dead01","06_item","07_title5","08_st6","09_st4","10_opendoor"};
        std::vector<std::string> roots = {"../assets/sounds/", "assets/sounds/", "./"};
        if (char* b = SDL_GetBasePath()) { roots.insert(roots.begin(), std::string(b) + "../assets/sounds/"); roots.insert(roots.begin(), std::string(b) + "assets/sounds/"); SDL_free(b); }
        for (auto& r : roots) {
            int cnt = 0;
            for (int i = 0; i < 11; i++) {
                FILE* f = std::fopen((r + N[i] + ".wav").c_str(), "rb"); if (!f) break;
                std::vector<uint8_t> b(1 << 20); size_t n = std::fread(b.data(), 1, b.size(), f); std::fclose(f); b.resize(n);
                size_t k = 12; while (k + 8 <= n) { uint32_t sz = b[k+4] | b[k+5] << 8 | b[k+6] << 16 | (uint32_t)b[k+7] << 24; if (!std::memcmp(&b[k], "data", 4)) { d[i].assign(b.begin() + k + 8, b.begin() + std::min<size_t>(n, k + 8 + sz)); cnt++; break; } k += 8 + sz + (sz & 1); }
            }
            if (cnt == 11) return ok = true;
        }
        return false;
    }
    void play(int n) { if (!enabled || !ok || n < 0 || n > 10 || block > 0) return; cur = n; pos = 0; if (n >= 8) block = 5; }
    void mix(int16_t* o, int frames, int rate) {
        if (cur < 0) return;
        double step = 8192.0 / rate;
        for (int i = 0; i < frames && cur >= 0; i++) {
            size_t k = (size_t)pos; if (k >= d[cur].size()) { cur = -1; break; }
            static const double SFX_ATT = 0.6309573444801932;   // -4 dB (sounds and character voice lines; by request)
            int v = (int)(((int)d[cur][k] - 128) * 160 * SFX_ATT);
            for (int c = 0; c < 2; c++) o[i*2+c] = (int16_t)std::max(-32768, std::min(32767, o[i*2+c] + v));
            pos += step;
        }
    }
} g_sfx;
int g_dbg_pinv = 0, g_dbg_down = 0;
// Pause (Enter in game): silence (music and sounds freeze in place), pause.wav (16-bit, stereo, 48 kHz; assets/sounds/pause.wav) plays once; the sound is cut off when leaving the pause
static bool g_paused = false;
static struct PauseSnd {   // pause sound - the item pickup sound (SFX 6), plays once and is cut off when leaving the pause
    bool playing = false; double pos = 0;
    void mix(int16_t* o, int frames) {   // 8-bit, mono, 8192 Hz -> 44.1 kHz, same volume (-4 dB) as the other sounds
        if (!playing) return;
        const double step = 8192.0 / 44100.0; static const double SFX_ATT = 0.6309573444801932;
        for (int i = 0; i < frames; i++) {
            size_t k = (size_t)pos; if (!g_sfx.ok || k >= g_sfx.d[6].size()) { playing = false; return; }
            int v = (int)(((int)g_sfx.d[6][k] - 128) * 160 * SFX_ATT); o[i*2] = o[i*2+1] = (int16_t)std::max(-32768, std::min(32767, v)); pos += step;
        }
    }
} g_psnd;
static void set_pause(bool p) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (p == g_paused) return;
    g_paused = p;
    if (p) { g_psnd.pos = 0; g_psnd.playing = g_sfx.ok && g_sfx.enabled; } else g_psnd.playing = false;
}
void play_sound(int n) { if (getenv("PG_SNDLOG")) std::fprintf(stderr, "SND %d pinv=%d down=%d\n", n, g_dbg_pinv, g_dbg_down); std::lock_guard<std::mutex> lk(g_mu); g_sfx.play(n); }

static const int SCREEN_W = 320, SCREEN_H = 200;
// Playfield in the buffer (per 1054:0F56): x 16..303, y 4..195 (288x192). The rest of the screen is the frame border.
static const int LEFT_MARGIN = 34;   // how many px left of the playfield edge the hero's px point may go (empty field of the frame)
static const int VIEW_X = 16, VIEW_Y = 4, VIEW_W = 288, VIEW_H = 192;
static double MOVE_BOOST = 1.16;   // speed-up of hero movement (walk, run, slide, jump), an experiment by request; 1.0 = as in the original (--boost X)
static double TICK_MS = 100.0;       // logic step, ms. Measured from a recording of the original in DOSBox: the full frame changes every 6-7 frames at 60 fps, i.e. about every 105 ms (about 9.5 steps per second); 100 ms (10 per second) was chosen, slightly faster than the original. Output runs at 60 fps with interpolation (--tick N changes the step)

#include <SDL.h>
// Key layout: [player][left, right, up, down, A, B, C] (SDL scancodes). Defaults are mine; the keys.cfg file stores changes.
static int g_keys[2][7] = {{SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C},
                           {SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_H}};
static void keys_save() { if (FILE* f = std::fopen("keys.cfg", "w")) { for (auto& p : g_keys) { for (int k : p) std::fprintf(f, "%d ", k); std::fprintf(f, "\n"); } std::fclose(f); } }
static void keys_load() { if (FILE* f = std::fopen("keys.cfg", "r")) { int t[2][7]; bool ok = true; for (auto& p : t) for (int& k : p) if (std::fscanf(f, "%d", &k) != 1 || k <= 0 || k >= SDL_NUM_SCANCODES) ok = false; if (ok) std::memcpy(g_keys, t, sizeof t); std::fclose(f); } }

// Intro subtitle language: 0 English (default), 1 한국어, 2 中文 (Taiwanese release). Stored in lang.cfg next to keys.cfg; chosen in OPTIONS.
static int g_lang = 0;
static std::vector<std::string> g_lang_roots = {"../assets/lang/", "assets/lang/"};
// Features unlocked "after beating Hard": g_unlocked - level select with keys 1-7 is unlocked, g_jump - whether it is enabled in OPTIONS. File extras.cfg ("unlocked jump")
static bool g_unlocked = false, g_jump = true;
static void extras_save() { if (FILE* f = std::fopen("extras.cfg", "w")) { std::fprintf(f, "%d %d\n", g_unlocked ? 1 : 0, g_jump ? 1 : 0); std::fclose(f); } }
static void extras_load() { int a, b; if (FILE* f = std::fopen("extras.cfg", "r")) { if (std::fscanf(f, "%d %d", &a, &b) == 2) { g_unlocked = a != 0; g_jump = b != 0; } std::fclose(f); } if (std::getenv("PG_UNLOCK")) g_unlocked = true; }
static void lang_save() { if (FILE* f = std::fopen("lang.cfg", "w")) { std::fprintf(f, "%d\n", g_lang); std::fclose(f); } }
static void lang_load() { int v; if (FILE* f = std::fopen("lang.cfg", "r")) { if (std::fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 2) g_lang = v; std::fclose(f); } if (const char* e = std::getenv("PG_LANG")) g_lang = std::atoi(e) % 3; }

// ---- interface localization (Korean / Chinese): strings in assets/lang/ui_<ko|zh>.txt ("KEY=text", the key is the English text), font assets/lang/ui_<ko|zh>.fnt (tools/mk_ui_font.py: 11 and 16 px glyphs) ----
struct CjGlyph { uint16_t r11[11], r16[16]; };
static std::unordered_map<uint32_t, CjGlyph> g_cj;
static std::unordered_map<std::string, std::string> g_ltab;
static void lang_apply() {
    g_cj.clear(); g_ltab.clear(); if (g_lang == 0) return;
    const char* lg = g_lang == 1 ? "ko" : "zh";
    for (auto& r : g_lang_roots) {
        std::vector<uint8_t> d, t; if (!read_file(r + "ui_" + lg + ".fnt", d) || !read_file(r + "ui_" + lg + ".txt", t) || d.size() < 8 || std::memcmp(d.data(), "PGUI", 4) != 0) continue;
        const uint32_t n = d[4] | d[5] << 8 | d[6] << 16 | (uint32_t)d[7] << 24;
        for (uint32_t i = 0; i < n && 8 + (size_t)(i + 1) * 60 <= d.size(); i++) {
            const uint8_t* e = &d[8 + (size_t)i * 60]; CjGlyph g; const uint32_t cp = e[0] | e[1] << 8 | e[2] << 16 | (uint32_t)e[3] << 24;
            for (int k = 0; k < 11; k++) g.r11[k] = e[6 + 2 * k] | e[7 + 2 * k] << 8;
            for (int k = 0; k < 16; k++) g.r16[k] = e[28 + 2 * k] | e[29 + 2 * k] << 8;
            g_cj[cp] = g;
        }
        std::string all((const char*)t.data(), t.size()), line; size_t p = 0;
        while (p <= all.size()) {
            size_t q = all.find('\n', p); if (q == std::string::npos) q = all.size();
            line = all.substr(p, q - p); p = q + 1; if (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t eq = line.find('='); if (eq != std::string::npos && eq > 0) g_ltab[line.substr(0, eq)] = line.substr(eq + 1);
            if (q >= all.size()) break;
        }
        return;
    }
}
#ifdef _WIN32
#define PG_OS "Windows"
#define PG_OS_UP "WINDOWS"
#else
#define PG_OS "Linux"
#define PG_OS_UP "LINUX"
#endif
static std::string tr(const std::string& key, const char* en = nullptr) {
    std::string r = (g_lang != 0 && g_ltab.count(key)) ? g_ltab[key] : (en ? en : key);
    for (const char* f : {"{OS_UP}", "{OS}"}) for (size_t p; (p = r.find(f)) != std::string::npos; ) r.replace(p, std::strlen(f), f[3] == '_' ? PG_OS_UP : PG_OS);   // release platform name in the credits
    return r;
}
static std::vector<std::pair<uint32_t, std::string>> utf8_split(const std::string& s) {
    std::vector<std::pair<uint32_t, std::string>> o;
    for (size_t i = 0; i < s.size();) {
        const uint8_t c = (uint8_t)s[i]; int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
        if (i + n > s.size()) n = 1;
        uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1)); for (int k = 1; k < n; k++) cp = cp << 6 | ((uint8_t)s[i + k] & 0x3F);
        o.push_back({cp, s.substr(i, n)}); i += n;
    }
    return o;
}
struct Cv { int w = 0, h = 0; std::vector<uint8_t> v; };   // text canvas: 1 - fill from above, 2 - fill from below, 3 - outline; the canvas origin is offset by (-1,-2) from the output point
static int w16(const std::string& s) { int w = 0; for (auto& c : utf8_split(s)) w += c.first < 128 ? 8 : 16; return w; }
static Cv cj_canvas(const std::string& s) {   // 11 px glyphs with an outline; ASCII is skipped (6 px step, the HUD font draws those)
    Cv c; int adv = 0; for (auto& e : utf8_split(s)) adv += e.first < 128 ? 6 : 12;
    c.w = adv + 2; c.h = 15; c.v.assign((size_t)c.w * c.h, 0); int x = 0;
    for (auto& e : utf8_split(s)) {
        if (e.first < 128) { x += 6; continue; }
        auto it = g_cj.find(e.first);
        if (it != g_cj.end()) for (int r = 0; r < 11; r++) for (int b = 0; b < 11; b++) if (it->second.r11[r] >> (10 - b) & 1) c.v[(size_t)(r + 2) * c.w + x + b + 1] = r < 5 ? 1 : 2;
        x += 12;
    }
    std::vector<uint8_t> o = c.v;
    for (int y = 0; y < c.h; y++) for (int xx = 0; xx < c.w; xx++) if (!c.v[y * c.w + xx]) {
        for (int k = 0; k < 4; k++) { const int a = xx + (k == 0) - (k == 1), b = y + (k == 2) - (k == 3); if (a >= 0 && b >= 0 && a < c.w && b < c.h && c.v[b * c.w + a] && c.v[b * c.w + a] != 3) { o[y * c.w + xx] = 3; break; } }
    }
    c.v.swap(o); return c;
}
static int g_diff = 1;   // DS:00B0: difficulty multiplier (1 NORMAL, 2 HARD)
struct Input { bool l = false, r = false, u = false, d = false, a = false, b = false, c = false; int lp = 0, rp = 0; };   // lp/rp - left/right presses between ticks (a short tap is not lost)

// One player: state, input and combat. Shared world data is passed by reference from Game. idx 0 = Pee (set 21/27), 1 = Gity (set 13/31).
struct Hero {
    Archive& data; int& level_no; EnemyWorld& ew; int& cam; int& frame_counter; int idx;
    SpriteSet hs, msets; ItemWorld items;
    int pk_timer = 0, pk_idx = 0;                  // picked-up item panel: 9 steps (DS:95E2/95E6), item number (DS:95E0/95E4)
    int ch = -1;                                    // character: 0 Pee, 1 Gity (-1: by seat number)
    int who() const { return ch < 0 ? idx : ch; }
    bool joined = false, active = false;            // joined - the player is participating; active - alive in this level
    int px = 140, py = 100; bool flip = false;
    bool walking = false; int animj = 1, animTick = 0;
    int ppick = 0, pthrow = 0, pdown_kind = 0xC;
    int pwait = 0; bool phit = false, pbuf = false;   // combo pauses: DS P24/P25
    int php = 100, patk = 0, pdown = 0, pinv = 0, dead_wait = 0;
    int pspec = 0, pspec_kind = 0, pxform = 0, pbreak = 0, power = 0, mtimer = 0; bool mech = false;
    int pjump = 0, pjkind = 0x05, pjatk = 0, pslide = 0, prun = 0, rundir = 0, tapL = 0, tapR = 0; bool pL = false, pR = false;
    int pfin = 0, pgrab = 0, pgpunch = 0, pghits = 0;
    bool pA = false, pB = false, pC = false, pmv = false;
    Hero(Archive& d, int& lv, EnemyWorld& e, int& c, int& fc, int i) : data(d), level_no(lv), ew(e), cam(c), frame_counter(fc), idx(i) {}

    void reset(int start_x, int start_y) {
        px = start_x; py = start_y; flip = false;
        pwait = 0; phit = false; php = 100; patk = pdown = pinv = dead_wait = 0;
        pspec = pxform = pbreak = power = mtimer = 0; mech = false; pjump = pjatk = pslide = prun = tapL = tapR = 0; pfin = pgrab = pgpunch = pghits = 0;
        ppick = pthrow = 0; walking = false; animj = 1; animTick = 0; pA = pB = pC = pL = pR = false;
        active = joined;
    }
    // before the camera: input, combat, movement, bounds
    int lives = 1;           // DS:0x96/0x98: lives reserve (shown in the HUD)
    double bx = 0, by = 0;   // accumulated fractional part of the speed-up
    void pre(const Input& in) {
        const int ox = px, oy = py;
        bool left = in.l, right = in.r, up = in.u, down = in.d, attack = in.a, kb = in.b, kc = in.c;
        const uint8_t* P = player_struct(data, level_no, who());
        bool aEdge = attack && !pA, bEdge = kb && !pB, cEdge = kc && !pC; pA = attack; pB = kb; pC = kc;
        // PORT FIX: during a combo pause (ticks 4, 8, 12: waiting for the next A press) the hero walks right away if movement is held; the combo is not interrupted,
        // a new A press continues the series. Attack ticks (1-3, 5-7, ...) do not change movement.
        pmv = patk > 0 && (patk == 4 || patk == 8 || patk == 12) && (left || right || up || down) && !aEdge && !pbuf && pdown == 0 && ppick == 0 && pthrow == 0 && pspec == 0 && pxform == 0 && pbreak == 0 && pjump == 0 && pslide == 0 && pfin == 0 && pgrab == 0 && pgpunch == 0 && prun == 0;
        if (pmv) { if (left && !right) flip = false; else if (right && !left) flip = true;   // turn to face the direction of movement (without it the hero walked backwards, "moonwalk")
            px += (right ? 8 : 0) - (left ? 8 : 0); py += (down ? 4 : 0) - (up ? 4 : 0); walking = true; }
        bool busy = patk > 0 || pdown > 0 || ppick > 0 || pthrow > 0 || pspec > 0 || pxform > 0 || pbreak > 0 || pjump > 0 || pslide > 0 || pfin > 0 || pgrab > 0 || pgpunch > 0;
        walking = pmv || (!busy && (left || right || up || down));
        // double press in the same direction within 5 ticks - run (state 1)
        if (tapL > 0) tapL--; if (tapR > 0) tapR--;
        if (in.lp >= 2 && tapL == 0) tapL = 1; if (in.rp >= 2 && tapR == 0) tapR = 1;   // double press within a single tick
        bool lEdge = (left && !pL) || in.lp > 0, rEdge = (right && !pR) || in.rp > 0; pL = left; pR = right;
        if (!busy) {
            if (lEdge) { if (tapL > 0) { prun = 1; rundir = -1; if (getenv("PG_DBG")) std::fprintf(stderr, "run\n"); } tapL = 5; }
            if (rEdge) { if (tapR > 0) { prun = 1; rundir = 1; if (getenv("PG_DBG")) std::fprintf(stderr, "run\n"); } tapR = 5; }
            if (prun > 0 && !((rundir < 0 && left) || (rundir > 0 && right))) prun = 0;
            if (left) flip = false;      // hero sprites are drawn facing left; right is mirrored (hypothesis, not verified in the game)
            if (right) flip = true;
            if (prun > 0) {
                flip = rundir > 0;
                AnimFrame rf = anim_frame(P, mech ? 632 : 71, prun);
                px += rf.dx * rundir; py += (down ? 4 : 0) - (up ? 4 : 0);
                if (++prun > 4) prun = 1;
            } else {
                int dx = (right ? 8 : 0) - (left ? 8 : 0), dy = (down ? 4 : 0) - (up ? 4 : 0);
                px += dx; py += dy;
            }
            if (((aEdge && kb) || (bEdge && attack)) && !mech && php >= 5) {      // A+B: 04DA, energy >= 5
                php -= 2; pspec = 1; pspec_kind = power < 70 ? 0x10 : 0x11; prun = 0; play_sound(who() ? 3 : 4);
            } else if (cEdge && !mech) {
                prun = 0;
                if (items.charges >= 6) { items.charges = 0; mech = true; mtimer = 100; pxform = 1; }   // suit
                else if (items.charges > 0) { items.charges--; pspec = 1; pspec_kind = 0x11; play_sound(who() ? 3 : 4); }          // charge -> 0x11
            } else if (bEdge && !attack) {                                                            // B: jump (from a run - 0x19)
                pjkind = prun > 0 ? 0x19 : 0x05; if (getenv("PG_DBG")) std::fprintf(stderr, "jump %x\n", pjkind); pjump = 1; pjatk = 0; play_sound(1);
            } else if (prun > 0 && aEdge) { if (getenv("PG_DBG")) std::fprintf(stderr, "slide\n"); pslide = 1; prun = 0; play_sound(1); }                       // A from a run: attack 2
            else if (attack) { if (prun > 0) prun = 0; patk = 1; pwait = 4; phit = false; pbuf = false; }
        }
        if (pjump > 0 && !pjatk && aEdge) { pjatk = 1; play_sound(1); }                                // A in a jump: 7 / 0x1A, the counter continues
        int dir = flip ? 1 : -1;
        // grab (04DA): step (state 3, not in the suit) into the adjacent row toward a walking enemy (Y difference 1..4)
        if (!busy && !mech && (left || right || up || down)) {
            int idx = ew.grab_try(px, py, dir);
            if (idx >= 0) {
                if (power > 0x45) power++;
                pgrab = 1; pghits = 0; prun = 0; patk = 0; pspec = 0; pjump = 0; pslide = 0; if (getenv("PG_DBG")) std::fprintf(stderr, "grab\n");
                px += anim_frame(P, 164, 1).dx * dir;            // in the original this is table 0x12 (0x3519)
            }
        }
        // A in 0x28: hit the held enemy (0x29), after 3 hits the enemy is released in 0xC
        if (getenv("PG_DBG2") && pgrab > 0) for (auto& o : ew.g.obj) if (o.active == 1) std::fprintf(stderr, "g%d: type=%d st=%d aEdge=%d\n", pgrab, o.type, o.state, (int)aEdge);
        if (pgrab > 0 && aEdge) {
            int r = ew.grab_punch(pghits + 1, items.score);
            if (r) { if (getenv("PG_DBG")) std::fprintf(stderr, "gpunch %d\n", r); pgpunch = 1; pghits = (r == 1) ? pghits + 1 : 0; if (r != 1) { pgrab = pgpunch = 0; } else pgrab = 0; play_sound(0); }
        }
        // A in combo 0x0F on ticks 4, 8, 13 with an enemy nearby: throw 0x12
        if (patk > 0 && aEdge && !mech && (patk == 4 || patk == 8 || patk == 13) && pfin == 0) {
            int r = ew.finisher(px, py, dir, power);
            if (r) { pfin = 1; patk = 0; play_sound(1); if (getenv("PG_DBG")) std::fprintf(stderr, "finisher\n"); }
        }
        if (pfin > 0) {
            if (pfin > 1 || true) { AnimFrame f = anim_frame(P, 164, pfin); px += f.dx * dir; }
            if (++pfin >= 5) pfin = 0;
        } else if (pgpunch > 0) {
            AnimFrame f = anim_frame(P, 1252, pgpunch); px += f.dx * dir;
            if (++pgpunch >= 5) { pgpunch = 0; if (pgrab == 0 && ew.grab_active()) pgrab = 1; }   // hypothesis: after the punch, holding resumes
        } else if (pgrab > 0) {
            AnimFrame f = anim_frame(P, 1267, pgrab); px += f.dx * dir;
            if (++pgrab >= 8) pgrab = 0;                                      // table length is 40 (hypothesis: end of the state)
        }
        if (pjump > 0) {
            int off = pjkind == 0x05 ? (pjatk ? (mech ? 755 : 320) : (mech ? 647 : 290)) : (pjatk ? (mech ? 707 : 380) : (mech ? 677 : 350));
            AnimFrame f = anim_frame(P, off, pjump);
            if (pjkind == 0x05) { if (!pjatk) px += (right ? 4 : 0) - (left ? 4 : 0); }
            else px += 8 * dir;                                                   // 0x19/0x1A: drift 8 (dx = 8 in the tables)
            if (pjatk) {
                int n = ew.move_hit(px, py, dir, mech, {0x28, 0x1E}, {0x50, 0x50 + (mech ? 30 : 0)}, mech ? 25 : (power > 0x45 ? 20 : 10), 10, true, true, level_no);
                if (n) { if (getenv("PG_DBG")) std::fprintf(stderr, "jumphit %x\n", pjkind); px -= dir * 10; if (!mech) power += n; items.score += 10 * n; }
            }
            (void)f;
            if (pjatk && ++pjatk > 5) pjatk = 0;                                   // attack 7/0x1A lasts 5 ticks, then a normal jump again (the counter position is kept)
            if (++pjump > 9) { pjump = 0; pjatk = 0; }
        } else if (pslide > 0) {
            AnimFrame f = anim_frame(P, mech ? 737 : 86, pslide);
            px += f.dx * dir;
            if (pslide <= 3) {
                int n = ew.move_hit(px, py, dir, mech, {0x28, 0x32}, {0x50, 0x50 + (mech ? 30 : 0)}, mech ? 25 : (power < 0x46 ? 10 : 15), 20, false, true, level_no);
                if (n) { if (getenv("PG_DBG")) std::fprintf(stderr, "slidehit\n"); if (!mech) power += n; items.score += 20 * n; }
            }
            if (++pslide > 6) pslide = 0;
        } else if (pxform > 0) { if (++pxform > 3) pxform = 0; }
        else if (pbreak > 0) { if (++pbreak > 3) { pbreak = 0; } }
        else if (pspec > 0) {
            AnimFrame f = anim_frame(P, pspec_kind == 0x10 ? 194 : 230, pspec);
            px += f.dx * dir;
            if (pspec == 6) play_sound(2);
            int lo = 4, hi = pspec_kind == 0x10 ? 8 : 7;
            if (pspec >= lo && pspec <= hi) {
                int n = ew.special_hit(pspec_kind, px, py, dir, level_no, power, php, items.score);
                if (n && getenv("PG_DBG")) std::fprintf(stderr, "special %x hit n=%d f=%d power=%d\n", pspec_kind, n, frame_counter, power);
            }
            if (++pspec > 12) pspec = 0;
        } else if (patk > 0 && !(attack && patk == 1 && false)) {
            // combo 0x0F: table from offset 104, ticks 1..19; hits on ticks 1,5,9,13,17,18 (PLAYER_CONTROL.md)
            AnimFrame f = anim_frame(P, mech ? 551 : 104, patk);
            px += f.dx * dir;
            static const int HIT[] = {1, 5, 9, 13, 17, 18};
            for (int h : HIT) if (h == patk) {
                if (!mech && items.pickup(px, py, dir, php)) { ppick = 1; patk = 0; pk_idx = items.last_idx; pk_timer = 9; play_sound(6); break; }
                if (!mech && items.holding == 1 && items.throw_weapon(px, py, dir)) { pthrow = 1; patk = 0; play_sound(1); if (getenv("PG_DBG")) std::fprintf(stderr, "throw f=%d\n", frame_counter); break; }
                // hit zone per 2260:3CA6: two probe points; forward px+0x28 (left) or px+0x50 (right) and px+0x46 (+0x1E in the suit)
                int x0 = dir > 0 ? px + 0x50 : px + 0x28, x1 = px + 0x46 + (mech ? 0x1E : 0);
                // damage 2260:3CA6: tick+2 (tick*2 in the suit); when power > 0x45 damage is doubled; power +1 (without the suit)
                int dmg = mech ? patk * 2 : patk + 2; if (!mech && power > 0x45) dmg *= 2;
                int n = ew.player_hit(x0, x1, py, 8, dmg, patk < 11, dir);
                items.score += n * patk * g_diff; if (!mech) power += n;
                if (n) phit = true;
            }
            // 04DA: the counter runs on ticks 1-3, 5-7, 9-11, 13-19; pause on 4, 8, 12. After that - on a new A press
            // (on 4 and 8 always, on 12 while pwait > 0) or automatically if the hit landed (P25); otherwise the combo ends when pwait runs out
            if (patk > 0) {
                bool pause = patk == 4 || patk == 8 || patk == 12;
                if (aEdge && !pause && patk > 1) pbuf = true;                                    // a press during an attack is remembered until the pause
                if (!pause) { if (++patk > 19) patk = 0; }
                else if ((aEdge || pbuf) && (patk != 12 || pwait > 0)) { patk++; phit = false; pbuf = false; pwait = 4; }
                else if (--pwait < 1) { pwait = 0; patk = 0; }                        // without a new press the combo ends
                if (patk == 0) pbuf = false;
            }
        } else if (ppick > 0) {
            AnimFrame f = anim_frame(P, 410, ppick); px += f.dx * dir;
            if (++ppick > 5) ppick = 0;
        } else if (pthrow > 0) {
            AnimFrame f = anim_frame(P, 179, pthrow); px += f.dx * dir;
            if (++pthrow > 5) pthrow = 0;
        } else if (pdown > 0) {
            AnimFrame f = anim_frame(P, pdown_kind == 0xD ? (mech ? 845 : 485) : (mech ? 815 : 455), pdown);
            px += f.dx * dir;
            if (++pdown > 10) { pdown = 0; pinv = 20; }
        }
        if (pinv > 0) pinv--;
        if (patk == 0 && pdown == 0 && pspec == 0 && pfin == 0 && pgrab == 0 && pgpunch == 0 && pxform == 0 && pbreak == 0 && ppick == 0 && pthrow == 0 && MOVE_BOOST != 1.0) {
            bx += (px - ox) * (MOVE_BOOST - 1.0); by += (py - oy) * (MOVE_BOOST - 1.0);
            int ex = (int)bx, ey = (int)by; bx -= ex; by -= ey; px += ex; py += ey;
        } else { bx = by = 0; }
        px = std::max(px, cam + 16 - LEFT_MARGIN);   // hero frames have about 38 px of empty field on the left: screen edge is set by the character itself (port fix)
        px = std::min(px, ew.bound + 260);   // to the right of the camera bound one can walk up to the screen edge (hypothesis)
        { int x = px, y = py; clamp_playfield(ew.g, x, y); px = x; py = y; }
    }
    // after ew.step: knockback, damage, animation
    void post(bool god) {
        px += ew.push_p[idx];
        if (ew.dmg_p[idx] > 0 && pinv == 0 && pdown == 0) {
            int dmg = ew.dmg_p[idx] * g_diff;
            if (mech) { mtimer -= dmg; if (mtimer < 1) { mech = false; mtimer = 0; pbreak = 1; pdown = 0; } }   // in the suit damage goes to the DS+957 timer
            else php -= dmg;       // difficulty multiplier W[0xB0] is not accounted for
            pspec = pxform = pjump = pjatk = pslide = prun = pfin = pgrab = pgpunch = 0; patk = ppick = pthrow = 0;
            if (pbreak == 1) {}        // suit broken: 0x1F first, no knockdown (hypothesis)
            else { pdown = 1; pdown_kind = ew.back_p[idx] ? 0xD : 0xC; items.lose_weapon(px, py); }
        }
        if (god) php = 100;
        if (++animTick >= (walking ? 1 : 4)) { animTick = 0; animj++; if (animj > (walking ? 6 : 5)) animj = 1; }
    }
    void knock() {   // cutscene: the player is knocked down
        if (pdown == 0) { pdown = 1; pdown_kind = 0xC; patk = ppick = pthrow = pspec = pjump = pslide = prun = 0; items.lose_weapon(px, py); }
    }
    const SpriteSet* splfx = nullptr;   // set 22 (slot 7): water splashes 51..56
    void draw(uint8_t* fb) const {
        const uint8_t* P = player_struct(data, level_no, who());
        bool ms = mech || pxform > 0 || pbreak > 0;
        const SpriteSet& HS = ms ? msets : hs;
        int mj = ((animj - 1) % 5) + 1;
        AnimFrame f = pxform > 0 ? anim_frame(P, 935, pxform) : pbreak > 0 ? anim_frame(P, 944, pbreak) : pspec > 0 ? anim_frame(P, pspec_kind == 0x10 ? 194 : 230, pspec)
            : ppick > 0 ? anim_frame(P, 410, ppick) : pthrow > 0 ? anim_frame(P, 179, pthrow) : (patk > 0 && !pmv) ? anim_frame(P, mech ? 551 : 104, patk)
            : pdown > 0 ? anim_frame(P, pdown_kind == 0xD ? (mech ? 845 : 485) : (mech ? 815 : 455), pdown)
            : pfin > 0 ? anim_frame(P, 164, pfin) : pgpunch > 0 ? anim_frame(P, 1252, pgpunch) : pgrab > 0 ? anim_frame(P, 1267, pgrab)
            : pjump > 0 ? anim_frame(P, pjkind == 0x05 ? (pjatk ? (mech ? 755 : 320) : (mech ? 647 : 290)) : (pjatk ? (mech ? 707 : 380) : (mech ? 677 : 350)), pjump)
            : pslide > 0 ? (mech ? AnimFrame{pslide == 1 ? 3 : 4, 0, 0} : anim_frame(P, 86, pslide))
            : prun > 0 ? anim_frame(P, mech ? 632 : 71, prun)
            : mech ? anim_frame(P, walking ? 611 : 545, walking ? mj : animj) : anim_frame(P, walking ? 50 : 32, animj);
        if (getenv("PG_FEET") && f.sprite < (int)HS.s.size()) std::fprintf(stderr, "HERO py=%d dy=%d h=%d bottom=%d\n", py, f.dy, HS.s[f.sprite].h, py + f.dy + HS.s[f.sprite].h);
        if (!(pinv > 0 && (frame_counter & 1) && pdown == 0) && f.sprite < (int)HS.s.size()) blit(fb, 320, 200, HS.s[f.sprite], px - cam, py + f.dy, flip);
        // water splashes (2260:0823): level 1, X 0x62C..0x749; level 3, X 0x410..0x604; slot 7 frames: walk/run/slide 0x33+(tick&3), fall 0x37+(tick&1), otherwise 0x36+(tick&1)
        int sx = px + 0x14;
        if (splfx && ((level_no == 1 && sx > 0x62b && sx < 0x74a) || (level_no == 3 && sx > 0x40f && sx < 0x605)) && f.dy > -11) {
            int fr = (walking || prun > 0 || pslide > 0) ? 0x33 + (frame_counter & 3) : pdown > 0 ? 0x37 + (frame_counter & 1) : 0x36 + (frame_counter & 1);
            if (fr < (int)splfx->s.size()) blit(fb, 320, 200, splfx->s[fr], sx - cam, py + 0x41, false);
        }
    }
};
// FLI cutscenes from DAC.DAT (3477:0007 plays a record by number): decoder for blocks 4, 11, 12, 13, 15, 16.
struct Fli {
    const uint8_t* d = nullptr; size_t size = 0, p = 128; int n = 0, frame = 0; double ms = 71;
    uint8_t scr[64000]; uint8_t pal[768];
    bool load(const Archive& a, int idx) {
        if (idx >= (int)a.count()) return false;
        d = a.record(idx); size = a.record_size(idx);
        int magic = d[4] | d[5] << 8; n = d[6] | d[7] << 8; int speed = d[16] | d[17] << 8;
        if (magic != 0xAF11) return false;
        ms = speed * 1000.0 / 70; if (ms < 20) ms = 20;
        std::memset(scr, 0, sizeof scr); std::memset(pal, 0, sizeof pal); p = 128; frame = 0; return true;
    }
    bool step() {   // next frame; false - the cutscene has ended
        if (frame >= n || p + 16 > size) return false;
        auto u16 = [&](size_t q) { return d[q] | d[q + 1] << 8; };
        auto u32 = [&](size_t q) { return (size_t)u16(q) | (size_t)u16(q + 2) << 16; };
        size_t fsize = u32(p); int nch = u16(p + 6); size_t q = p + 16;
        for (int c = 0; c < nch && q + 6 <= size; c++) {
            size_t cs = u32(q); int ct = u16(q + 4); size_t e = q + 6, end = q + cs;
            if (ct == 4 || ct == 11) {
                int npk = u16(e); e += 2; int idx = 0;
                for (int k = 0; k < npk; k++) {
                    idx += d[e]; int cnt = d[e + 1] ? d[e + 1] : 256; e += 2;
                    for (int j = 0; j < cnt; j++, idx++, e += 3) if (idx < 256) for (int t = 0; t < 3; t++) { int v = d[e + t]; pal[idx * 3 + t] = (uint8_t)(ct == 11 ? (v << 2) | (v >> 4) : v); }
                }
            } else if (ct == 15) {
                for (int y = 0; y < 200; y++) {
                    e++; int x = 0;
                    while (x < 320) {
                        int c8 = d[e++];
                        if (c8 < 128) { std::memset(scr + y * 320 + x, d[e++], std::min(c8, 320 - x)); x += c8; }
                        else { c8 = 256 - c8; std::memcpy(scr + y * 320 + x, d + e, std::min(c8, 320 - x)); e += c8; x += c8; }
                    }
                }
            } else if (ct == 12) {
                int y = u16(e), nl = u16(e + 2); e += 4;
                for (int l = 0; l < nl; l++, y++) {
                    int npk = d[e++]; int x = 0;
                    for (int k = 0; k < npk; k++) {
                        x += d[e]; int c8 = (int8_t)d[e + 1]; e += 2;
                        if (c8 >= 0) { for (int j = 0; j < c8; j++) if (x + j < 320 && y < 200) scr[y * 320 + x + j] = d[e + j]; e += c8; x += c8; }
                        else { c8 = -c8; for (int j = 0; j < c8; j++) if (x + j < 320 && y < 200) scr[y * 320 + x + j] = d[e]; e++; x += c8; }
                    }
                }
            } else if (ct == 13) std::memset(scr, 0, sizeof scr);
            else if (ct == 16) std::memcpy(scr, d + e, 64000);
            q = end;
        }
        p += fsize; frame++; return true;
    }
};

struct Game {
    std::string dir;
    Archive data, fx4;
    Level level; int level_no = 0;
    SpriteSet scene0, scene1;                         // scene0 = FX4 set of level slot 0 (scene objects)
    struct SceneObj { int x, y, base, cycle, active; };
    std::vector<SceneObj> scene_all;                // all 15 slots in order (special branches index them directly)
    std::vector<SceneObj> scene;
    int frame_counter = 0;
    int t3463 = 0, c09f8 = 0;                       // DS:3463 (timer) and DS:09F8 (cutscene counter); in the original the waves set them
    bool snd_pending[16] = {};                          // DS:96CE
    uint8_t pal[768];
    int cam = 0;
    bool god = false;
    uint8_t fb[SCREEN_W * SCREEN_H];
    EnemyWorld ew; SpriteSet empty_set;
    Hero H[2] = {Hero(data, level_no, ew, cam, frame_counter, 0), Hero(data, level_no, ew, cam, frame_counter, 1)};   // H[1] - Gity (player 2)
    int done_wait = 0; bool scene_knock = false;
    bool clear_on = false; uint32_t clear_t0 = 0; int clear_ms = -1;   // "STAGE CLEAR" after the boss (except level 7): appears from bottom to top; clear_ms >= 0 - fixed time for debugging
    int nearest(int r, int g_, int b) const { int best = 0, bd = 1 << 30; for (int i = 0; i < 256; i++) { int d = (pal[i*3]-r)*(pal[i*3]-r) + (pal[i*3+1]-g_)*(pal[i*3+1]-g_) + (pal[i*3+2]-b)*(pal[i*3+2]-b); if (d < bd) { bd = d; best = i; } } return best; }

    int lvl_sc[2] = {0, 0}, lvl_ch[2] = {0, 0}, lvl_pw[2] = {0, 0};
    bool not_all_hard = false;   // whether any part of the run was not on Hard (difficulty can be changed in the in-game menu)
    bool fresh_game = true;   // new game: score, orbs and power start from zero
    bool load_level(int n) {
        Level L;
        if (!pg::load_level(dir, n, L)) return false;
        level = std::move(L); level_no = n;
        if (!load_palette(dir, PALETTE_BASE + n, pal)) return false;
        load_sprite_set(fx4, 23, hudset); ew.hudfx = &hudset; ew.lvl = n; ew.tickc = &frame_counter; for (auto& h : H) { h.splfx = &ew.slot[7]; load_sprite_set(fx4, h.who() ? 13 : 21, h.hs); load_sprite_set(fx4, h.who() ? 31 : 27, h.msets); }
        // slot 0 per levels 1..7 (loaders 0x271F.. in the EXE, FX4 sets): 5, 0x2F, 0x41, 0x2F, 0x1D, 0x37, 0x52
        static const int SLOT0[8] = {0, 5, 0x2F, 0x41, 0x2F, 0x1D, 0x37, 0x52};
        load_sprite_set(fx4, SLOT0[n], scene0);
        // scene object arrays are in the level record: player 1 structure + 1032, 7 arrays of 15 words
        static const int SLOT1[8] = {0, 14, 0, 0, 0, 0, 0, 83};   // slot 1: level 1 (set 14), level 7 (set 83)
        scene1 = SpriteSet(); if (SLOT1[n]) load_sprite_set(fx4, SLOT1[n], scene1);
        scene.clear(); frame_counter = 0; t341d = 4000; t3463 = c09f8 = 0; scene_all.clear();
        const uint8_t* P = player_struct(data, n, 0);
        auto w = [&](int arr, int i) { const uint8_t* p = P + 1032 + 30 * arr + 2 * i; return (int)(int16_t)(p[0] | p[1] << 8); };
        for (int i = 0; i < 15; i++) { scene_all.push_back({w(1, i), w(2, i), w(5, i), w(6, i), w(0, i)}); if (w(0, i)) scene.push_back({w(1, i), w(2, i), w(5, i), w(6, i), 1}); }
        cam = 0; done_wait = 0; scene_knock = false; clear_on = false;
        int sv_sc[2], sv_ch[2], sv_pw[2]; for (int i = 0; i < 2; i++) { sv_sc[i] = H[i].items.score; sv_ch[i] = H[i].items.charges; sv_pw[i] = H[i].power; }
        H[0].reset(cam + 0x8C, 100); H[1].reset(cam + 0x50, 112);   // initial X = cam + 0x8C, Y = 100 (2260:75BE); player 2 position is a hypothesis
        if (!ew.load(data, fx4, n)) return false;
        H[0].items.load(data); H[1].items.share(H[0].items); H[1].items.draw_pool = false; H[1].items.reset();
        for (int i = 0; i < 2; i++) {   // score, orbs (charges) and the power counter carry over to the next level; reset only when a new game starts (same in the original: 1054:0F56 zeroes them before the level loop)
            Hero& h = H[i];
            if (fresh_game) { h.items.score = 0; h.items.charges = getenv("PG_CHG") ? 6 : 0; }
            else { h.items.score = sv_sc[i]; h.items.charges = sv_ch[i]; h.power = sv_pw[i]; }
        }
        for (int i = 0; i < 2; i++) { lvl_sc[i] = H[i].items.score; lvl_ch[i] = H[i].items.charges; lvl_pw[i] = H[i].power; }   // score at level start: this is what goes into the save (otherwise one could gain score and reload)
        fresh_game = false; if (g_diff != 2) not_all_hard = true;
        ew.on_kill = [this](const PgObject& o) { if (o.type >= 333 && o.type <= 350) H[0].items.pool->drop_toggle = 1; H[0].items.drop(o.x, o.y, o.facing); };
        ew.start_level(cam);
        snap(prevv); snap(curv);   // otherwise interpolation of the frame after a level load would return positions from the old level's snapshot
        return true;
    }
    // counter step 2E89:0019 (in the original they change right during drawing, order preserved)
    void scene_step() {
        if (level_no == 1) {
            if (t3463 > 0) t3463++;
            if (t3463 == 10 && c09f8 == 0) { c09f8 = 1; snd_pending[7] = true; play_sound(7); }   // sound 7
            if (c09f8 > 0) c09f8++;
            if (c09f8 == 2) scene_knock = true;           // on the 2nd cutscene frame all players and enemies are knocked down
            if (c09f8 == 12) { scene_all[0].active = 0; scene_all[1].active = 0; }   // c09f8 keeps growing, as in the original
        } else if (level_no == 3) {
            if (cam > 0x75B && c09f8 == 0) c09f8 = 1;
            for (int i = 0; i < 5; i++) if (scene_all[i].active == 1 && c09f8 > 0) { c09f8++; if (c09f8 > 4) c09f8 = 5; }
        } else if (level_no == 7) {
            if (c09f8 > 0) { if (c09f8 == 1) { snd_pending[10] = true; play_sound(10); } c09f8 += 10; if (c09f8 > 199) scene_all[4].active = 0; }
        }
        frame_counter++;
        // level timer (3315:0ab8, TIME OVER) removed by request: the counter does not run and is not drawn
    }
    void tick(const Input in[2]) {
        if (mode != 2) return;
        // logic of one step (20 Hz)
        { std::lock_guard<std::mutex> lk(g_mu); if (g_sfx.block > 0) g_sfx.block--; }
        if (ovl == 3) {   // CONTINUE screen: countdown 9..0, the attack button continues the game for a credit
            bool press = false; for (auto& h : H) if (h.joined && in[h.idx].a) press = true;
            if (press && ovl_wait < 85 && !getenv("PG_NOCONT")) {
                credits_left--; t341d = 4000; ovl = 0;
                for (auto& h : H) if (h.joined) { h.active = true; h.php = 100; h.pdown = 0; h.dead_wait = 0; h.pinv = 40; h.patk = h.pspec = 0; h.lives = 1; }
                return;
            }
            if (--ovl_wait <= 0) { ovl = 2; ovl_wait = 160; want_song = 1; }   // GAME OVER: song 1 (3315.. 2a0b:4401 == 0 -> 3533:0007(1))
            return;
        }
        if (ovl) { if (--ovl_wait <= 0) { if (ovl == 2) { for (auto& h : H) h.lives = 1; ovl = 0; enter_title(); return; } ovl = 0; } return; }
        scene_step();
        if (!H[1].joined && in[1].a && !p2a_prev && credits_left > 0 && H[0].active) {   // PUSH START for player 2
            credits_left--; H[1].joined = true; H[1].lives = 1; H[1].items.score = 0; H[1].reset(H[0].px - 40, H[0].py + 12);
        }
        p2a_prev = in[1].a;
        for (auto& h : H) if (h.active) h.pre(in[h.idx]);
        int lead = -1; for (auto& h : H) if (h.active) lead = std::max(lead, h.px);
        if (lead >= 0 && lead - cam > 200) cam = std::min(lead - 200, std::max(cam, ew.bound));
        int maxcam = level.cols * TILE - 320;
        if (cam > maxcam) cam = maxcam;
        // enemies and waves
        H[0].items.step();
        for (auto& h : H) if (h.active)
            h.items.step_proj([&](int x, int y, int dmg, int d) { int n = ew.proj_hit(x, y, dmg, d, h.items.score); if (n && getenv("PG_DBG")) std::fprintf(stderr, "proj hit f=%d\n", frame_counter); return n; }, h.px);
        EnemyWorld::PInfo pi[2];
        ew.grab_flag = false;
        for (auto& h : H) {
            pi[h.idx].active = h.active; pi[h.idx].x = h.px; pi[h.idx].y = h.py; pi[h.idx].dir = h.flip ? 1 : -1;
            pi[h.idx].state = h.patk > 0 ? 0x0F : h.pdown > 0 ? 0x0C : 0; pi[h.idx].vuln = (h.pinv == 0 && h.pdown == 0 && h.pjump == 0);   // the hero is invulnerable while jumping (change from the original at the user's request)
            if (h.active && (h.pgrab > 0 || h.pgpunch > 0 || h.pfin > 0)) ew.grab_flag = true;
        }
        g_dbg_pinv = H[0].pinv; g_dbg_down = H[0].pdown;
        ew.step(pi, cam);
        for (auto& h : H) if (h.active) h.post(god);
        for (int p = 0; p < 2; p++) { if (ptimer[p] > 0) { ptimer[p]--; H[p].pk_timer = 0; } else if (H[p].pk_timer > 0) H[p].pk_timer--; }   // the item panel is shown while there is no enemy panel (3315: order as in the original)
        for (int i = 0; i < 7; i++) {   // hit on an enemy: show the panel at the nearest player (hypothesis: the original knows the exact attacker)
            const PgObject& o = ew.g.obj[i]; bool act = o.active == 1 && !(o.type >= 333 && o.type <= 350);
            if (act && prevact[i] && prevtype[i] == o.type && o.health < prevhp[i]) {
                int best = -1, bd = 1 << 30;
                for (auto& h : H) if (h.active) { int d = std::abs(h.px - o.x); if (d < bd) { bd = d; best = h.idx; } }
                if (best >= 0) { ptimer[best] = 9; ptarget[best] = i; }
            }
            prevact[i] = act; prevtype[i] = o.type; prevhp[i] = o.health;
        }
        if (ew.scene_trigger) { ew.scene_trigger = 0; if (level_no == 1) t3463 = 1; else if (level_no == 7) c09f8 = 1; }
        if (scene_knock) {
            scene_knock = false;
            for (auto& o : ew.g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350)) { o.state = 0x0C; reinterpret_cast<uint8_t*>(&o)[0x1B] = 0; }
            for (auto& h : H) if (h.active) h.knock();
        }
        // death: the player drops out; if no one is left alive - the level restarts
        for (auto& h : H) if (h.active && h.php <= 0 && ++h.dead_wait > 30) {
            bool other = false; for (auto& o : H) if (&o != &h && o.active && o.php > 0) other = true;
            if (h.lives > 0) { h.lives--; h.php = 100; h.pdown = 0; h.dead_wait = 0; h.pinv = 40; h.patk = h.pspec = 0; continue; }
            if (other) h.active = false; else if (credits_left > 0) { ovl = 3; ovl_wait = 90; return; } else { ovl = 2; ovl_wait = 160; want_song = 1; return; }
        }
        if (ew.level_done && level_no < 7 && !clear_on) { clear_on = true; clear_t0 = SDL_GetTicks(); want_song = 16; }   // Stage Clear music (assets/music/song16.ogg)
        if (ew.level_done && ++done_wait > (level_no < 7 ? 62 : 19)) {   // until the end of the music (6.4 s)   // after the boss: 10 ticks (enemies.cpp, end_wait) + 20 ticks = 3 s (was 20 + 40 = 6 s + animation, about 7 s)
            int nx = level_no < 7 ? level_no + 1 : 1;
            if (level_no == 5 && play_movie(2, false, 0xD, 1, nx)) return;
            if (level_no == 6 && play_movie(1, false, 0xD, 1, nx)) return;
            if (level_no == 7) { win_begin(); return; }
            stage_begin(nx);
        }
    }
    void tick(bool left, bool right, bool up, bool down, bool attack = false, bool kb = false, bool kc = false) {
        Input in[2]; in[0] = {left, right, up, down, attack, kb, kc}; tick(in);
    }
    void put(const SpriteSet& set, int fr, int x, int y) { if (fr >= 0 && fr < (int)set.s.size()) blit(fb, SCREEN_W, SCREEN_H, set.s[fr], x, y, false); }
    // scene objects, 2E89:0019 (frame = base + counter % cycle; special branches of levels 1, 3, 4, 7). The counter is already incremented one step earlier than in the original (one frame difference, not verified).
    void draw_scene() {
        const int c = frame_counter - 1;   // value of DS:96CE at the time of drawing
        auto& O = scene_all;
        auto plain = [&](int i) { put(scene0, O[i].base + (O[i].cycle > 0 ? c % O[i].cycle : 0), O[i].x - cam, O[i].y); };
        if (level_no == 1) {
            if (cam < O[2].x && c % 30 < 6) put(scene1, c % 30 / 2 + 4, O[2].x - cam, O[2].y);    // flash glint, slot 1, frames 4-6
            for (int i = 0; i < 2; i++) if (O[i].active == 1) {
                int k = c09f8, x = O[i].x - cam, y = O[i].y;
                if (k < 1) put(scene0, i, x, y);
                else {
                    if (k > 0 && k < 4) put(scene0, i + 2, x, y - k * 8);
                    if (k > 4 && k < 8) put(scene1, i, x, y - k * 8);
                    if (k > 8 && k < 12) put(scene1, i + 2, x, y - k * 8);
                }
            }
        } else if (level_no == 3) {
            for (int i = 0; i < 5; i++) if (O[i].active == 1 && c09f8 > 0) put(scene0, 0, O[i].x - cam, O[i].y + c09f8 * 0x28);
        } else if (level_no == 4) {
            for (int i = 0; i < 2; i++) {
                int u = c % 50;
                if (O[i].active == 1 && cam <= O[i].x && O[i].x + 100 <= cam + 0x140 && u < 6) put(scene0, O[i].base + u / 2, O[i].x - cam, O[i].y);
                // at u == 6 the original overwrites the VGA palette from working buffers and plays sound 9 (not implemented here)
            }
            for (int i = 2; i < 15; i++) if (O[i].active == 1) plain(i);
        } else if (level_no == 7) {
            for (int i = 0; i < 4; i++) if (O[i].active == 1) {
                if (i == 1) put(scene0, O[1].base + (c & 7) / 2, O[1].x - cam, O[1].y);
                else plain(i);
            }
            put(scene0, O[4].base, O[4].x - cam, O[4].y - (c09f8 > 0 ? c09f8 : 0));   // rising panel, drawn regardless of the active flag
        } else {
            for (int i = 0; i < 15; i++) if (O[i].active == 1) plain(i);
        }
    }
    // HUD (layout chosen by me, not from the original - hypothesis): energy, score, charges 0..6, suit timer
    void rect(int x, int y, int w, int h, uint8_t c) { for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) if (xx >= 0 && xx < SCREEN_W && yy >= 0 && yy < SCREEN_H) fb[yy * SCREEN_W + xx] = c; }
    void digits(int x, int y, long v, uint8_t c) {
        static const uint16_t F[10] = {0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};   // 3x5, 15 bits
        std::string s = std::to_string(v < 0 ? 0 : v);
        for (char ch : s) { uint16_t g = F[ch - '0']; for (int r = 0; r < 5; r++) for (int q = 0; q < 3; q++) if (g >> (14 - r * 3 - q) & 1) rect(x + q * 2, y + r * 2, 2, 2, c); x += 8; }
    }
    // original HUD (3315:053f): FX4 set 23 (slot 1), large digits/letters - set 22 (slot 7)
    SpriteSet hudset; int t341d = 4000;
    int credits_left = 2, cont_cd = 0; bool p2a_prev = true;   // credits: hypothesis - continuing and player 2 joining each cost one
    // movies (DAC.DAT): 0 Family Pro logo, 6 title intro, 5 logo at startup, 2 and 1 after levels 5 and 6, 4 and 3 ending
    Archive dac; Fli fli; bool movies = false;
    int mv_idx = -1, mv_after = 0, mv_arg = 0; bool mv_skip = false; double mv_acc = 0, mv_hold = 0;
    // End of the game after the level 7 boss (1054:0F56 after the level loop): 2FE8:0342 - the palette smoothly desaturates (64 steps of 20 ms: each channel moves by 1 toward gray (3R+5G+2B)/10),
    // then 2FE8:0532 - the frame is squeezed vertically toward the middle line (50 steps, 2FE8:0483), then movie 4. The squeeze step duration (30 ms) is a HYPOTHESIS, the code has no delay.
    bool win_hard = false;
    uint8_t wscr[64000], wcur[64000], wpal[768]; int wmode_ph = 0, wstep = 0; double wacc = 0; int wtarget[256];
    void win_begin() {
        draw(); std::memcpy(wscr, fb, 64000); std::memcpy(wcur, fb, 64000); std::memcpy(wpal, pal, 768);
        for (int i = 0; i < 256; i++) { int r = wpal[i*3] >> 2, g2 = wpal[i*3+1] >> 2, b = wpal[i*3+2] >> 2; wtarget[i] = (r * 3 + g2 * 5 + b * 2) / 10; }
        for (int i = 0; i < 768; i++) wpal[i] &= 0xFC;
        mode = 8; wmode_ph = 0; wstep = 0; wacc = 0; fade_ph = 0; fade_k = 1; want_song = -2;
        win_hard = g_diff == 2 && !not_all_hard; if (win_hard && !g_unlocked) { g_unlocked = true; g_jump = true; extras_save(); }   // Hard cleared: level jump via keys 1-7 unlocked
    }
    void win_step() {
        if (wmode_ph == 0) {
            for (int i = 0; i < 256; i++) for (int c = 0; c < 3; c++) { int v = wpal[i*3+c] >> 2; if (v > wtarget[i]) v--; else if (v < wtarget[i]) v++; wpal[i*3+c] = (uint8_t)(v << 2); }
            if (++wstep >= 64) { wmode_ph = 1; wstep = 0; }
        } else if (wmode_ph == 1) {
            int k = 1 + 2 * wstep, y0 = k, y1 = 199 - k; std::memset(wcur, 0, 64000);
            for (int y = 0; y < 200; y++) {
                unsigned d = (unsigned)(y1 - y0), a = d / 199, b = ((((d % 199) * 100) / 199) * (unsigned)y & 0xffff) / 100;
                int row = (int)(a * y + b) + y0; if (row >= 0 && row < 200) std::memcpy(wcur + row * 320, wscr + y * 320, 320);
            }
            if (++wstep >= 50) { wmode_ph = 2; wstep = 0; std::memset(wcur, 0, 64000); }
        } else {
            mode = 0; if (!play_movie(4, false, 0, 3)) { mode = 2; stage_begin(1); }
        }
    }
    void win_update(double dt) {
        if (mode != 8) return;
        wacc += dt; const double D = wmode_ph == 1 ? 30 : 20;
        while (wacc >= D && mode == 8) { wacc -= D; win_step(); if (mode != 8) break; }
    }
    bool play_movie(int idx, bool skippable, int song, int after, int arg = 0) {
        bool keep = in_intro && idx == 6; uint8_t keep_scr[64000], keep_pal[768];
        if (keep) { std::memcpy(keep_scr, fli.scr, 64000); std::memcpy(keep_pal, fli.pal, 768); }
        if (!movies || (dac.count() == 0 && !dac.load(dir, "DAC")) || !fli.load(dac, idx)) return false;
        if (idx == 6 && keep) { std::memcpy(fli.scr, keep_scr, 64000); std::memcpy(fli.pal, keep_pal, 768); }   // no black screen between the walking scene and the movie
        if (idx == 5 || idx == 6) fli.ms = 100;   // per the original's video (DOSBox): ~100 ms per frame for movies 5 and 6
        mv_idx = idx; mv_skip = skippable; mv_after = after; mv_arg = arg; mv_acc = fli.ms; mv_hold = 0; mode = 4; want_song = song; ovl = 0;
        return true;
    }
    void movie_end() {
        int a = mv_after, arg = mv_arg; mv_idx = -1; mode = 0;
        if (a == 5) { intro_dialog_begin(); return; }
        if (a == 4) { in_intro = false; enter_title_menu(); }
        else if (a == 0) credits_begin();                     // after the logo - the port credit text (mode 9), then the title
        else if (a == 1) { mode = 2; if (arg == 99) { endnotes_begin(); return; } stage_begin(arg); }   // after a level movie - the next level
        else if (a == 2) { mode = 2; for (auto& h : H) h.lives = 1; start_game_now(arg != 0); }   // after the start logo - the game
        else if (a == 3) { if (!play_movie(3, false, 0, 1, 99)) { mode = 2; enter_title(); } }    // ending: after 4 comes the credits (3)
        menu_phase = 0;
    }
    // ---- full intro (33dc:0002): Gity and Pee walking (FX4 87/88 over FBK 6) -> movie 6 -> dialogue (FBK 7, VISUAL1/2) -> movie 5 -> menu ----
    // timings taken from the original's video under DOSBox, not from the code (hypothesis): walking step 50 ms, dialogue frame 180 ms
    bool in_scene = false, in_intro = false; int in_ph = 0, in_i = 0; double in_acc = 0, in_hold = 0;
    int in_lang = 2; SpriteSet isl[4]; uint8_t ibg[64000]; uint8_t ipal[768]; Archive fbk; std::vector<uint8_t> vis; size_t vp = 0;
    bool load_bg(int rec, int palidx) {
        if (fbk.count() == 0 && !fbk.load(dir, "FBK")) return false;
        const uint8_t* p = fbk.record(rec) + 30; size_t end = fbk.record_size(rec) - 30, q = 0;
        for (int y = 0; y < 200; y++) { int x = 0; while (x < 320 && q < end) { uint8_t b = p[q++]; if ((b & 0xC0) == 0xC0 && q < end) { int n = b & 0x3F; uint8_t c = p[q++]; while (n-- && x < 320) ibg[y * 320 + x++] = c; } else ibg[y * 320 + x++] = b; } }
        return load_palette(dir, palidx, ipal);
    }
    void isl_put(int slot, int fr, int x, int y) { SpriteSet& st = isl[slot - 8]; if (fr >= 0 && fr < (int)st.s.size()) blit(fli.scr, 320, 200, st.s[fr], x, y, false); }
    void in_bg() { std::memcpy(fli.scr, ibg, 64000); }
    void in_show() { std::memcpy(fli.pal, ipal, 768); }
    bool intro_begin() {
        if (!movies || !load_sprite_set(fx4, 87, isl[0]) || !load_sprite_set(fx4, 88, isl[1]) || !load_bg(6, 37)) return false;
        in_scene = in_intro = true; in_ph = 0; in_i = 0; in_acc = 0; in_hold = 0; mode = 4; mv_idx = -2; mv_skip = true; want_song = 3; ovl = 0;   // song during the intro: hypothesis (in the video the music plays until the menu)
        in_bg(); in_show(); return true;
    }
    // clothing animation (frames 0/1) runs continuously: n is the number of 50 ms steps since Pee started coming out
    static int wind_g(int n) { return (((149 + n) / 2) & 1) ? 0 : 1; }
    static int wind_p(int n) { return ((n / 2) & 1) ? 1 : 0; }
    // over movie 6 (frames before the legs start moving) we keep the clothing animation going: only pixels where frames 0 and 1 differ are replaced
    void wind_overlay() {
        static std::vector<uint8_t> A, B, C; static std::vector<char> mask;
        auto render = [&](std::vector<uint8_t>& o, int g, int p) { o.assign(ibg, ibg + 64000); SpriteSet& sg = isl[0]; SpriteSet& sp = isl[1];
            if (g < (int)sg.s.size()) blit(o.data(), 320, 200, sg.s[g], 60, 20, false); if (p < (int)sp.s.size()) blit(o.data(), 320, 200, sp.s[p], 153, 20, false); };
        if (mask.empty()) { render(A, 0, 0); render(B, 1, 1); mask.assign(64000, 0); for (int i = 0; i < 64000; i++) mask[i] = A[i] != B[i]; }
        int n = 208 + 2 * fli.frame; render(C, wind_g(n), wind_p(n));
        for (int y = 0; y < 200; y++) for (int x = 0; x < 320; x++) { if (x >= 100 && x <= 135 && y >= 35 && y <= 61) continue; if (mask[y * 320 + x]) fli.scr[y * 320 + x] = C[y * 320 + x]; }
    }
    // ---- intro subtitle language ----
    bool ko_ok = false; SpriteSet ko_set[2]; uint8_t ko_pal[48]; std::vector<uint8_t> efnt;
    bool ko_load() {   // lines of the Korean release (FX4 sets 85/86 + colors 0x4B..0x5A of palette 38), dumped to assets/lang/ko_dialog.bin (engine/mk_lang.cpp)
        if (ko_ok) return true;
        for (auto& r : g_lang_roots) {
            std::vector<uint8_t> d; if (!read_file(r + "ko_dialog.bin", d) || d.size() < 52 || std::memcmp(d.data(), "PGKO", 4) != 0) continue;
            std::memcpy(ko_pal, &d[4], 48); size_t q = 52; bool ok = true;
            for (int t = 0; t < 2 && ok; t++) {
                if (q >= d.size()) { ok = false; break; }
                int n = d[q++]; ko_set[t].s.assign(n, Sprite());
                for (auto& sp : ko_set[t].s) {
                    if (q + 2 > d.size()) { ok = false; break; }
                    sp.w = d[q]; sp.h = d[q + 1]; q += 2; size_t m = (size_t)sp.w * sp.h;
                    if (q + 2 * m > d.size()) { ok = false; break; }
                    sp.px.assign(d.begin() + q, d.begin() + q + m); q += m; sp.mask.assign(d.begin() + q, d.begin() + q + m); q += m;
                }
            }
            if (ok) return ko_ok = true;
        }
        return false;
    }
    void lang_palette(uint8_t* ipal) {   // English and Korean lines use colors 0x4B..0x5A (yellow -> orange); the Taiwanese palette 38 doesn't have them
        for (int i = 0; i < 16; i++) for (int k = 0; k < 3; k++) {
            if (ko_ok) ipal[(0x4B + i) * 3 + k] = ko_pal[i * 3 + k];
            else { static const int a[3] = {255, 255, 238}, b[3] = {255, 133, 16}; ipal[(0x4B + i) * 3 + k] = (uint8_t)(a[k] + (b[k] - a[k]) * i / 15); }
        }
    }
    void eng_text(const char* t, int x, int y, uint8_t* buf = nullptr) {
        if (!buf) buf = fli.scr;   // ENGLISH.FNT 8x16, ENGLISH.FNT 8x16, vertical gradient of colors 0x4C..0x5A as in the Korean lines
        if (efnt.size() < 4096) return;
        for (int i = 0; t[i]; i++) for (int r = 0; r < 16; r++) {
            const uint8_t bits = efnt[(uint8_t)t[i] * 16 + r]; if (!bits) continue;
            const int idx = std::min(0x5A, 0x4C + std::max(0, r - 3) * 14 / 10), yy = y + 2 + r;
            for (int b = 0; b < 8; b++) { const int xx = x + i * 8 + b; if ((bits >> (7 - b) & 1) && xx >= 0 && xx < 320 && yy >= 0 && yy < 200) buf[yy * 320 + xx] = (uint8_t)idx; }
        }
    }
    // English translation based on the Korean original: for each chunk of words of the VISUAL1/2 script (view, frame) - text and position; chunks without an entry are not shown
    bool eng_item(int kind, int fr) {
        struct E { int kind, fr; const char* t; int x, y; };
        static const E tab[] = {
            {1, 0, "Pee:", 20, 160}, {1, 1, "What's", 68, 160}, {1, 2, "going on?", 124, 160},
            {1, 3, "Gity:", 20, 160}, {1, 4, "?!", 68, 160},
            {1, 8, "Pee:", 20, 160}, {1, 9, "All the", 68, 160}, {1, 10, "villagers", 132, 160}, {1, 11, "are", 212, 160}, {1, 12, "gone...", 68, 176},
            {1, 14, "Gity:", 20, 160}, {1, 15, "Hey, look over there!", 68, 160},
            // final line: three lines centered (center 152), chunks go in order of appearance
            {2, 0, "Now", 20, 58}, {2, 1, "then,", 52, 58}, {2, 2, "let's", 100, 58}, {2, 3, "help", 148, 58}, {2, 4, "Pee", 188, 58}, {2, 5, "and Gity", 220, 58},
            {2, 6, "rescue", 28, 74}, {2, 7, "the villagers", 84, 74}, {2, 8, "and", 196, 74}, {2, 9, "defeat", 228, 74},
            {2, 10, "the", 64, 90}, {2, 11, "Demon", 96, 90}, {2, 12, "King", 144, 90}, {2, 13, "Herusu!", 184, 90},
        };
        for (const E& e : tab) if (e.kind == kind && e.fr == fr) { eng_text(e.t, e.x, e.y); return true; }
        return false;
    }
    void intro_dialog_begin() {
        mode = 4; mv_idx = -2;
        if (!load_sprite_set(fx4, 89, isl[0]) || !load_sprite_set(fx4, 90, isl[1]) || !load_sprite_set(fx4, 85, isl[2]) || !load_sprite_set(fx4, 86, isl[3]) || !load_bg(7, 38)) { play_movie(5, true, -2, 4); return; }
        int lang = g_lang;   // 0 English (ENGLISH.FNT), 1 한국어 (Korean release sets), 2 中文 (Taiwanese release sets from FX4)
        if (lang == 1 && !ko_load()) lang = 0;
        if (lang == 0 && efnt.empty()) { std::string ef = find_file(dir, "ENGLISH.FNT"); if (ef.empty() || !read_file(ef, efnt)) lang = 2; }
        if (lang == 0) ko_load();
        if (lang == 1) { isl[2] = ko_set[0]; isl[3] = ko_set[1]; }
        if (lang != 2) lang_palette(ipal);
        in_lang = lang;
        std::string f1 = find_file(dir, "VISUAL1.DAT"), f2 = find_file(dir, "VISUAL2.DAT"); std::vector<uint8_t> a, b;
        if (f1.empty() || f2.empty() || !read_file(f1, a) || !read_file(f2, b)) { play_movie(5, true, -2, 4); return; }
        vis = a; vis.insert(vis.end(), b.begin(), b.end());
        // the first script ends with 0xFF, and so does the second: we find the boundary by parsing
        size_t i = 0; while (i < a.size() && a[i] != 0xFF) i += 1 + 7 * a[i];
        vp = 0; in_scene = true; in_ph = 10; in_i = 0; in_acc = 0; in_hold = 0; in_bg(); in_show();
    }
    void intro_draw_slide() {
        int i = in_i; in_bg();
        isl_put(9, 6, 0x13E - 2 * i, 0x28); isl_put(9, 1, 0xAA, 0x46); isl_put(8, 0, -9 + i, 0x28);
    }
    bool intro_item_frame() {   // draws the next frame of the dialogue script; false - the scripts are exhausted
        for (;;) {
            if (vp >= vis.size() || vis[vp] == 0xFF) {
                if (in_ph == 11) { in_ph = 12; vp++; if (vp >= vis.size()) return false; continue; }   // VISUAL1 -> VISUAL2
                return false;
            }
            break;
        }
        int n = vis[vp++]; in_bg();
        for (int k = 0; k < n && vp + 7 <= vis.size(); k++, vp += 7) {
            const uint8_t* it = &vis[vp]; int kind = it[0], fr = it[1], x = it[2] | it[3] << 8, y = it[4] | it[5] << 8;
            if (x >= 0x8000) x -= 0x10000;
            if (kind == 0) { if (fr > 3) isl_put(9, fr - 4, x, y); else isl_put(8, fr, x, y); } else if (in_lang == 0) eng_item(kind, fr); else isl_put(kind + 9, fr, x, y);
        }
        return true;
    }
    void intro_update(double dt) {
        in_acc += dt;
        if (in_hold > 0) { in_hold -= dt; if (in_hold > 0) return; in_acc = 0; in_hold = 0; if (in_ph == 2) { in_scene = false; play_movie(6, true, -2, 5); } return; }
        while (in_scene) {
            double step = in_ph <= 2 ? 50 : in_ph == 10 ? 40 : 180;
            if (in_acc < step) break;
            in_acc -= step;
            if (in_ph == 0) {   // Gity Gity walks from the left: x from -90 to 59, the frame changes every 2 steps (starting at 1)
                int x = -90 + in_i; in_bg(); isl_put(8, ((in_i / 2) & 1) ? 0 : 1, x, 20); in_i++;
                if (in_i >= 150) { in_ph = 1; in_i = 0; }
            } else if (in_ph == 1) {   // Pee Pee walks from the right: x from 320 to 153
                int x = 320 - in_i; in_bg(); isl_put(8, wind_g(in_i), 60, 20); isl_put(9, wind_p(in_i), x, 20); in_i++;
                if (in_i >= 168) { in_scene = false; if (play_movie(6, true, -2, 5)) { fli.step(); } break; }   // straight to movie 6, static frames 1-8 are not skipped (Gity's blinking is frames 2-8): Gity's blinking and the leg movement
            } else if (in_ph == 2) {   // both figures stand in the center, the animation (clothing swaying) continues for ~2 s more before movie 6
                in_bg(); isl_put(8, wind_g(in_i), 60, 20); isl_put(9, wind_p(in_i), 153, 20); in_i++;
                if (in_i >= 168 + 40) { in_scene = false; play_movie(6, true, -2, 5); break; }
            } else if (in_ph == 10) {
                intro_draw_slide(); in_i++;
                if (in_i >= 30) { in_i = 29; in_bg(); isl_put(9, 6, 0x13E - 2 * 29, 0x28); std::memcpy(ibg, fli.scr, 64000); in_ph = 11; in_i = 0; in_acc = 0; if (!intro_item_frame()) { in_scene = false; play_movie(5, true, -2, 4); break; } }   // we draw the first dialogue frame immediately: previously an empty room without characters was shown for 180 ms (fixed, music-v8)
            } else {
                if (!intro_item_frame()) { in_scene = false; play_movie(5, true, -2, 4); break; }
            }
        }
    }
    void movie_update(double dt) {
        if (mode != 4) return;
        if (in_scene) { intro_update(dt); return; }
        if (mv_hold > 0) { mv_hold -= dt; return; }
        mv_acc += dt;
        while (mv_acc >= fli.ms && mode == 4) {
            mv_acc -= fli.ms;
            if (!fli.step()) { movie_end(); return; }
            if (mv_idx == 3 && (fli.frame == 0x28 || fli.frame == 100 || fli.frame == 0xaf || fli.frame == 0xbb)) { mv_hold = 3000; return; }   // 3cc2:0002(3): 3cc2:0002(3): 3 s pause on the credit pages
        }
    }
    bool movie_skip() {
        if (mode == 4 && in_intro && mv_idx != 5) { in_scene = false; in_intro = false; mv_idx = -1; enter_title_menu(); return true; }   // any key skips the whole intro
        if (mode == 4 && mv_skip) { in_intro = false; movie_end(); return true; } return false; }
    // ---- port credit text after the logo (mode 9; not in the original): black screen, fade-in 1 s -> display 4 s -> fade-out 1 s; any key skips ----
    double cr_t = 0;
    bool cr_end = false; int cr_page = 0; std::vector<std::vector<std::string>> cr_pages;   // pages after the game credits: English font ENGLISH.FNT
    void credits_begin() {
        cr_end = false;
        if (!load_sprite_set(fx4, 23, hudset) || !load_palette(dir, 34, pal)) { enter_title(); return; }
        pal[0] = pal[1] = pal[2] = 0; mode = 9; cr_t = 0; fade_ph = 0; fade_k = 0; ovl = 0;
    }
    void credits_end() { fade_k = 1; cr_end = false; mode = 0; enter_title(); }
    void credits_update(double dt) {
        if (mode != 9) return;
        cr_t += dt; const double F = 750; double S = 2500;
        if (cr_end) { size_t n = 0; for (auto& l : cr_pages[cr_page]) n += utf8_split(l).size(); S = 2000 + 40.0 * n; }
        fade_k = cr_t < F ? cr_t / F : cr_t < F + S ? 1.0 : std::max(0.0, 1 - (cr_t - F - S) / F);
        if (cr_t >= 2 * F + S) cr_next();
    }
    void cr_next() { if (cr_end && cr_page + 1 < (int)cr_pages.size()) { cr_page++; cr_t = 0; fade_k = 0; } else credits_end(); }
    void credits_skip() { if (mode != 9) return; if (!cr_end) credits_end(); else if (cr_t > 750) cr_next(); }   // pages after the credits cannot be skipped before their fade-in ends
    static std::vector<std::string> wrap_text(const std::string& t, size_t w) {
        std::vector<std::string> L; std::string cur, word;
        for (size_t i = 0; i <= t.size(); i++) {
            if (i == t.size() || t[i] == ' ') { if (!word.empty()) { if (!cur.empty() && cur.size() + 1 + word.size() > w) { L.push_back(cur); cur.clear(); } cur += (cur.empty() ? "" : " ") + word; word.clear(); } }
            else word += t[i];
        }
        if (!cur.empty()) L.push_back(cur); return L;
    }
    void endnotes_begin() {   // after the credits: release info, and for those who beat the game on Hard - a message about the unlocked level jump
        if (efnt.empty()) { std::string ef = find_file(dir, "ENGLISH.FNT"); if (ef.empty() || !read_file(ef, efnt)) { win_hard = false; enter_title(); return; } }
        ko_load();
        cr_pages.clear();
        auto page = [&](const char* key, const char* en, size_t w) { return g_lang == 0 ? wrap_text(tr(key, en), w) : wrap_px(tr(key, en), 296); };
        cr_pages.push_back(page("ENDNOTES1", "This {OS} release was created by Vladimir Rustamov and developed on the Claude platform in 2026. The models used: Sonnet 5.5 and Opus 5.5.", 30));
        if (win_hard) cr_pages.push_back(page("ENDNOTES2", "Congratulations on beating the game on Hard difficulty! You can now jump directly to any of the 7 levels. This feature can be enabled or disabled in the options. To jump to a specific level, simply press the corresponding number key (1-7) on your keyboard.", 36));
        win_hard = false;
        std::memset(pal, 0, sizeof pal); lang_palette(pal);
        mode = 9; cr_end = true; cr_page = 0; cr_t = 0; fade_ph = 0; fade_k = 0; ovl = 0;
    }
    void ctext(const std::string& t, int y) { ltext(t, (SCREEN_W - (lwidth(t) + 3)) / 2, y); }   // port credit line centered (quotes and glyphs are handled in ltext)
    void draw_credits() {
        std::memset(fb, 0, sizeof fb);
        if (cr_end) {
            const auto& L = cr_pages[cr_page]; const int lh = 18, y0 = (200 - (int)L.size() * lh) / 2;
            for (size_t i = 0; i < L.size(); i++) eng_textu(L[i], (320 - w16(L[i])) / 2, y0 + (int)i * lh, fb);
            return;
        }
        ctext(tr("CREDIT1", "{OS_UP} RELEASE BY VLADIMIR RUSTAMOV"), 78);
        ctext(tr("CREDIT2", "OF \"UNTAMED HEART\"."), 92);
        ctext(tr("CREDIT3", "DEVELOPED WITH CLAUDE."), 114);
    }
    int ovl = 0, ovl_wait = 0;                 // 1 - TIME OVER, 2 - GAME OVER
    int ptimer[2] = {0, 0}, ptarget[2] = {0, 0}; int16_t prevhp[7] = {}; int16_t prevtype[7] = {}; bool prevact[7] = {};
    void ovl_text(const char* t, int y) {
        const SpriteSet& s7 = ew.slot[7];
        for (int i = 0; t[i]; i++) if (t[i] != ' ' && t[i] - 'A' < (int)s7.s.size()) blit(fb, SCREEN_W, SCREEN_H, s7.s[t[i] - 'A'], i * 12 + 100, y, false);
    }
    // enemy panel (3315:092f): portrait slot 15, name, health bar
    // item panel (3315:0204): after pickup, for 9 steps - the icon (slot 15, frame from the item record +0x7A) and the name (+0x7C) under the health bar
    void draw_item_panel(int p) {
        const Hero& h = H[p]; if (h.pk_timer <= 0 || h.pk_idx < 0 || h.pk_idx >= 7) return;
        const PgItem& it = h.items.it[h.pk_idx]; const uint8_t* r = reinterpret_cast<const uint8_t*>(&it);
        const SpriteSet& s15 = ew.slot[15]; const int fr = (int16_t)(r[0x7A] | r[0x7B] << 8);
        if (fr >= 0 && fr < (int)s15.s.size()) blit(fb, SCREEN_W, SCREEN_H, s15.s[fr], p ? 0xb4 : 0x12, 0x25, false);
        std::string nm; for (int i = 0; i < 20 && r[0x7C + i]; i++) nm += (char)std::toupper(r[0x7C + i]);
        htext(nm, p ? 200 : 0x26, 0x31);
    }
    void draw_enemy_panel(int p) {
        if (ptimer[p] <= 0) { draw_item_panel(p); return; }
        const PgObject& o = ew.g.obj[ptarget[p]]; if (o.active != 1) return;
        const uint8_t* r = reinterpret_cast<const uint8_t*>(&o);
        int port = (int16_t)(r[1455] | r[1456] << 8); if (port > 4) port = 5;
        int mx = (int16_t)(r[1447] | r[1448] << 8), x = p ? 0xb4 : 0x12;
        const SpriteSet& s15 = ew.slot[15];
        if (port + 13 < (int)s15.s.size()) blit(fb, SCREEN_W, SCREEN_H, s15.s[port + 13], x, 0x25, false);
        std::string nm; for (int i = 0; i < 16 && r[1483 + i]; i++) nm += (char)std::toupper(r[1483 + i]);
        htext(nm, p ? 0xcb : 0x28, 0x26);
        hbar(p ? 200 : 0x26, 0x31, o.health, mx, false);
    }
    void hput(int fr, int x, int y) { put(hudset, fr, x, y); }
    void draw_pause_label() { htext("PAUSE", (SCREEN_W - 33) / 2, 92); }
    void htext(const std::string& t, int x, int y) { for (char ch : t) { int f = ch >= 'A' && ch <= 'Z' ? ch - 0x37 : ch >= '0' && ch <= '9' ? ch - '0' : -1; if (f >= 0) hput(f, x, y); x += 6; } }
    void hbar(int x, int y, int hp, int mx, bool mech) {
        hp = std::max(0, hp); mx = std::min(mx, 100);
        uint8_t brd = 0xa0, a, b; int fill;
        if (mech) { a = 0xd3; b = 0xad; fill = std::min(hp, mx); }
        else if (hp > 100) { a = 0xd3; b = 0xad; fill = std::min(hp - 100, mx); }
        else { a = 0xad; b = 0xbd; fill = std::min(hp, mx); }
        rect(x + 1, y, mx, 1, brd); rect(x + 1, y + 7, mx, 1, brd);
        for (int r = 1; r <= 6; r++) { rect(x, y + r, 1, 1, brd); rect(x + 1, y + r, fill, 1, a); rect(x + 1 + fill, y + r, mx - fill, 1, b); rect(x + mx + 1, y + r, 1, 1, brd); }
    }
    void draw_hud(const Hero& h) {
        int p = h.idx, x1 = p ? 0xb4 : 0x12;
        int w = h.who();   // portrait and name by character, screen position by player number
        hput(0x28 + w, x1, 6);
        hput(std::min(9, std::max(0, h.lives)), x1 + 0x12 + p, 6);
        htext(w ? "GITY" : "PEE", p ? 0xcb : 0x28, 0x11);
        htext(std::to_string(std::max(0, h.items.score)) + "00", p ? 0xd3 : 0x30, 6);
        hput(0x2a + w, x1, 0x10);
        if (h.mech) hbar(p ? 200 : 0x26, 0x1b, h.mtimer, 100, true); else hbar(p ? 200 : 0x26, 0x1b, h.php, 100, false);
        int n = std::min(h.items.charges, 6);
        for (int i = 0; i < 6; i++) hput(i < n ? 0x2c + (frame_counter & 1) : 0x2e, (p ? 249 : 86) + 9 * i, 0x12);
        int c = frame_counter; bool bl = h.power < 0x1f ? (c % 6) < 3 : h.power < 0x46 ? (c & 3) < 2 : (c & 1) == 0;
        const SpriteSet& s7 = ew.slot[7]; int px = p ? 0xa5 : 0xf;
        auto p7 = [&](int fr) { if (fr < (int)s7.s.size()) blit(fb, SCREEN_W, SCREEN_H, s7.s[fr], px, 0xb4, false); };
        p7(0x2d + 2 * p + (bl ? 1 : 0)); if (h.power > 0x45 && bl) p7(0x31 + p);
    }
    void draw_hud_common() {
        htext("HIGH", 0x5e, 6);
        long hi = 10000; for (auto& h : H) if (h.joined) hi = std::max<long>(hi, h.items.score);
        htext(std::to_string(hi) + "00", 0x81, 6);
        for (int i = 0; i < 2; i++) if (!H[i].joined) htext("PUSH START", i ? 0xdb : 0x18, 13);
    }
    // Smooth output: the logic runs in infrequent steps, while the camera and object positions are interpolated between the last two steps when rendering
    std::vector<int> prevv, curv;
    template<class F> void for_pos(F f) {
        f(cam);
        for (auto& h : H) { f(h.px); f(h.py); for (auto& p : h.items.pr) { f(p.x); f(p.y); } }
        for (auto& o : ew.g.obj) { f(o.x); f(o.y); }
        for (auto& p : ew.proj) { f(p.x); f(p.y); }
        for (auto& it : H[0].items.pool->a) { f(it.x); f(it.y); }
    }
    void snap(std::vector<int>& v) { v.clear(); for_pos([&](auto& r) { v.push_back((int)r); }); }
    // ---- title menu and the OPTION screen (31cd:0968, 31cd:0360); palette 17, FX4 set 25 in slot 15 ----
    bool dbg = false;
    int mode = 2;                               // 0 - 0 - title, 1 - OPTION, 2 - game
    int nsel = 0; int msel = 0, osel = 0, menu_phase = 0, kplayer = 0, ksel = 0, kcap = -1;   // KEY CHANGE: KEY CHANGE: player, row, waiting for a key
    int speed = 1, difficulty = 1, credits = 2, musictest = 0;   // DS:0CB2, DS:00B0, DS:00AE, DS:0CEC (default values from the EXE)
    int want_song = -2, want_quit = 0;           // requests to the main loop: -2 none, -1 stop, >=0 play
    SpriteSet titleset; Sprite copyrt;
    void enter_title() { set_pause(false); if (!intro_begin()) enter_title_menu(); }   // 33dc:0002: 33dc:0002: the intro movie 6 comes first
    void title_sprites() {
        load_palette(dir, 17, pal);
        load_sprite_set(fx4, 25, titleset); load_sprite_set(fx4, 23, hudset);
        // «OPTION» -> «OPTIONS» in the menu item: the label is drawn in sprite 3 (starting at 73,121), the letter S is copied from the word PLAYERS
        if (titleset.s.size() > 3) {
            Sprite& sp = titleset.s[3]; const int ox = 73, oy = 121, sx = 136 - ox, sy = 135 - oy, dx = 214 - ox, dy = 123 - oy;
            if (sp.w >= dx + 5 && sp.h >= sy + 7 && sp.px.size() >= (size_t)sp.w * sp.h && sp.mask.size() >= (size_t)sp.w * sp.h)
                for (int y = 0; y < 7; y++) for (int x = 0; x < 5; x++) { sp.px[(dy + y) * sp.w + dx + x] = sp.px[(sy + y) * sp.w + sx + x]; sp.mask[(dy + y) * sp.w + dx + x] = sp.mask[(sy + y) * sp.w + sx + x]; }
            if (sp.w >= dx + 8 && sp.h >= dy + 10) {   // full outline of the letter S (0x68 by the 4 neighbors of the fill): copying 5x7 lost the outline pixels on the right and bottom
                auto fillp = [&](int x, int y) { return x >= 0 && y >= 0 && x < sp.w && y < sp.h && sp.mask[y * sp.w + x] && sp.px[y * sp.w + x] != 0x68; };
                std::vector<int> add;
                for (int y = dy - 1; y <= dy + 7; y++) for (int x = dx - 1; x <= dx + 5; x++) {
                    if (y < 0 || fillp(x, y)) continue;
                    bool nb = false; for (int k = 0; k < 4; k++) { const int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3); if (xx >= dx && xx < dx + 5 && yy >= dy && yy < dy + 7 && fillp(xx, yy)) nb = true; }
                    if (nb) add.push_back(y * sp.w + x);
                }
                for (int i : add) { sp.px[i] = 0x68; sp.mask[i] = 1; }
            }
        }
        // «EXIT TO DOS» -> «EXIT TO DESKTOP»: the label is drawn in the same sprite (rows 13..21, from x=100); the letters are taken from the image itself, K is drawn in; the sprite is widened to 200 px
        if (titleset.s.size() > 3 && titleset.s[3].w == 179 && titleset.s[3].h >= 22) {
            static const char* EX[9] = {
                ".......###.....#....##...###.........###...##.........##.....###....##..#..#...###...##..###........",
                "......#aaa##..#a####aa###aaa#......##aaa#.#aa#.......#aa#...#aaa#..#aa##a##a###aaa#.#aa##aaa#.......",
                ".....#a####a##a##aaa###aaa##......#aaa##.#a##a#......#a#a#.#a###..#a##.#a#a##aaa##.#a##a#a##a#......",
                ".....#a##..#a#a#.##a#..##a#........##a#..#a##a#......#a##a##a##..#a##..#aa#..##a#..#a##a#a##a#......",
                "....#aaab##s#a#...#b#...#b#.........#b#.#a#.#b#.....#a#.#b#aaab#..#bb##aa#....#b#.#a#.#ba###b#......",
                "....#b###..#bb#.##b#...#b#.........#b#..#b#.#b#.....#b#.#b#b###....##b#b#b#..#b#..#b#.#bbbbb#.......",
                "....#b#####b##b#s#b###.#b#.........#b#..#b###b#.....#b##bb#b####.####b#b##b#.#b#..#b###bb###........",
                "....#bbbbb#b#.#b#bbbbb##b#.........#b#...#bbb#......#bbb###bbbbb#bbbb##b#.#b##b#...#bbb#b#..........",
                ".....#####.#...#.#####..#...........#.....###........###...#####.####..#...#..#.....###.#..........."};
            Sprite& sp = titleset.s[3]; const int nw = 200; std::vector<uint8_t> np((size_t)nw * sp.h, 0), nm((size_t)nw * sp.h, 0);
            for (int y = 0; y < sp.h; y++) for (int x = 0; x < sp.w; x++) { np[y * nw + x] = sp.px[y * sp.w + x]; nm[y * nw + x] = sp.mask[y * sp.w + x]; }
            for (int r = 0; r < 9; r++) for (int i = 0; i < 100; i++) {
                const char c = EX[r][i]; const int o = (13 + r) * nw + 100 + i;
                nm[o] = c != '.'; np[o] = c == '#' ? 0x68 : c == 'a' ? 0x29 : c == 'b' ? 0x21 : c == 's' ? 0x04 : 0;
            }
            sp.px.swap(np); sp.mask.swap(nm); sp.w = nw;
        }
        // «ONE PLAYER / TWO PLAYERS» -> «START NEW GAME / LOAD GAME»: the left column of the label is redrawn with letters from the same image (5x7, from samples O,N,E,T,W,S,A,L,R,D; G and M are drawn in the same style); copyrt - an image with only the copyright (for the player and slot selection screens)
        if (titleset.s.size() > 3 && titleset.s[3].w >= 100 && titleset.s[3].h >= 30 && titleset.s[3].mask.size() >= (size_t)titleset.s[3].w * titleset.s[3].h) {
            static const char* NT[22] = {
                "....................................................................................................",
                "......##...###....#...###....###...........#...###.....#.........##.....#...#.#....###..............",
                ".....#aa###aaa#..#a#.#aaa#.##aaa#.......#.#a#.#aaa#.#.#a#.......#aa#...#a#.#a#a#..#aaa#.............",
                "....#a###aaa##..#aaa##a##a#aaa##.......#a##a##a###.#a##a#......#a##a#.#aaa##aaaa##a###..............",
                "...#a##..##a#..#aa#a##a##b###a#........#a##a##a##.#a###a#......#a#.#.#aa#a##a#aa##a##...............",
                "....#bb#..#b#..#a##a#a###b#.#b#.......#a#b#b#aaab##a#a#b#.....#a#.##.#a##a#a#b#b#aaab#..............",
                ".....##b##b#..#ab##b#bbbb#.#b#........#b##bb#b###.#b#b#b#.....#b##bb#ab##b#b###b#b###...............",
                "...####b##b#..#b#bbb#b##b#.#b#........#b##bb#b#####bb#b#......#b###b#b#bbb#b#.#b#b####..............",
                "..#bbbb#.#b#..#b###b#b#.#b##b#........#b#.#b#bbbbb#b##b#.......#bbb##b###b#b#.#b#bbbbb#.............",
                "...####...#....#...#.#...#..#..........#...#.#####.#..#.........###..#...#.#...#.#####..............",
                "....................................................................................................",
                "....................................................................................................",
                "....................................................................................................",
                ".....#.....##.....#...##...........##.....#...#.#....###............................................",
                "....#a#...#aa#...#a#.#aa#.........#aa#...#a#.#a#a#..#aaa#...........................................",
                "...#a#...#a##a#.#aaa##a#a#.......#a##a#.#aaa##aaaa##a###............................................",
                "...#a#...#a##a##aa#a##a##a#......#a#.#.#aa#a##a#aa##a##.............................................",
                "...#b#..#a#.#b##a##a#a#.#b#.....#a#.##.#a##a#a#b#b#aaab#............................................",
                "..#b#...#b#.#b#ab##b#b#.#b#.....#b##bb#ab##b#b###b#b###.............................................",
                "..#b#####b###b#b#bbb#b##bb#.....#b###b#b#bbb#b#.#b#b####............................................",
                "..#bbbbb##bbb##b###b#bbb##.......#bbb##b###b#b#.#b#bbbbb#...........................................",
                "...#####..###..#...#.###..........###..#...#.#...#.#####............................................"};
            Sprite& sp = titleset.s[3];
            for (int y = 0; y < 22; y++) for (int x = 0; x < 100; x++) { const char c = NT[y][x]; const int o = y * sp.w + x; sp.mask[o] = c != '.'; sp.px[o] = c == '#' ? 0x68 : c == 'a' ? 0x29 : 0x21; }
            copyrt = sp; for (int y = 0; y < 30; y++) for (int x = 0; x < sp.w; x++) copyrt.mask[y * sp.w + x] = 0;
        }
        if (g_lang != 0 && !g_cj.empty() && titleset.s.size() > 3) title_cjk_items();
    }
    void enter_title_menu() {
        title_sprites();
        mode = 0; msel = 0; ovl = 0; want_song = -1;   // the original menu has no music (confirmed by video)
    }
    // main menu items in Korean/Chinese: drawn with 11 px glyphs (outline 0x68, fill 0x29 on top and 0x21 on the bottom) instead of the image; the sprite is widened to 260 px
    void title_cjk_items() {
        Sprite& sp = titleset.s[3]; if (sp.w < 100 || sp.h < 30 || sp.mask.size() < (size_t)sp.w * sp.h) return;
        const int nw = 260; std::vector<uint8_t> np((size_t)nw * sp.h, 0), nm((size_t)nw * sp.h, 0);
        for (int y = 30; y < sp.h; y++) for (int x = 0; x < sp.w && x < nw; x++) { np[y * nw + x] = sp.px[y * sp.w + x]; nm[y * nw + x] = sp.mask[y * sp.w + x]; }
        auto item = [&](const std::string& t, int x, int y) {
            const Cv c = cj_canvas(t);
            for (int cy = 0; cy < c.h; cy++) for (int cx = 0; cx < c.w; cx++) {
                const uint8_t v = c.v[cy * c.w + cx]; const int sx = x - 1 + cx, sy = y - 2 + cy; if (!v || sx < 0 || sx >= nw || sy < 0 || sy >= sp.h) continue;
                nm[sy * nw + sx] = 1; np[sy * nw + sx] = v == 3 ? 0x68 : v == 1 ? 0x29 : 0x21;
            }
        };
        item(tr("START NEW GAME"), 3, 1); item(tr("LOAD GAME"), 3, 14); item(tr("OPTIONS"), 105, 1); item(tr("EXIT TO DESKTOP"), 105, 14);
        sp.px.swap(np); sp.mask.swap(nm); sp.w = nw;
    }
    // SELECT PLAYER screen (FBK 0 - Pee selected, FBK 1 - Gity selected; palette 33): no call found in the disassembled code, layout taken from a screenshot of the original
    uint8_t sbg[2][64000]; int sel_ch = 0; bool sel_two = false;
    void start_game(bool two) {
        if (!load_bg(0, 33)) { start_game_now(two); return; }
        std::memcpy(sbg[0], ibg, 64000);
        if (!load_bg(1, 33)) { start_game_now(two); return; }
        std::memcpy(sbg[1], ibg, 64000);
        sel_two = two; sel_ch = 0; fade_ph = 1; fade_t = 0;   // first the menu fades out, then the selection screen appears from black
    }
    // transition menu -> SELECT PLAYER: fade out and fade in (500 ms per half - by eye, not from the code)
    int fade_ph = 0; double fade_t = 0, fade_k = 1;
    void fade_update(double dt) {
        if (fade_ph == 0) return;
        fade_t += dt; const double D = 500;
        if (fade_ph == 1) {
            fade_k = std::max(0.0, 1 - fade_t / D);
            if (fade_t >= D) { mode = 5; want_song = 2; ovl = 0; fade_ph = 2; fade_t = 0; fade_k = 0; }   // selection screen music: song 2 (hypothesis, marked as menu in the song table)
        } else if (fade_ph == 3) {   // fade-out of the selection screen, then the STAGE screen
            fade_k = std::max(0.0, 1 - fade_t / D);
            if (fade_t >= D) { fade_ph = 0; start_game_now(sel_two); }
        } else { fade_k = std::min(1.0, fade_t / D); if (fade_t >= D) { fade_ph = 0; fade_k = 1; } }
    }
    // STAGE N screen (FBK 2 - Pee for odd stages, FBK 3 - Gity for even ones; palette 35; label slot 7: 3315:0a49 - letters x=0xB4+12*i, digit x=0xFA, y=0x50)
    // durations (fade 500 ms, display 2 s) and silence on this screen are hypotheses, not taken from the code
    SpriteSet stset; uint8_t sstage[64000]; int stage_n = 1, stage_ph = 0; double stage_t = 0;
    void stage_begin(int n) {
        if (!load_bg(n % 2 ? 2 : 3, 35) || !load_sprite_set(fx4, 22, stset)) { mode = 2; load_level(n); want_song = level_song(n); return; }
        std::memcpy(sstage, ibg, 64000);
        const char* t = "STAGE";
        auto blt = [&](int fr, int x, int y) { if (fr >= 0 && fr < (int)stset.s.size()) blit(sstage, 320, 200, stset.s[fr], x, y, false); };
        for (int i = 0; i < 5; i++) blt(t[i] - 'A', 0xB4 + 12 * i, 0x50);
        blt(n + 0x1A, 0xFA, 0x50);
        stage_n = n; stage_ph = 0; stage_t = 0; mode = 6; fade_ph = 0; fade_k = 0; want_song = -1; ovl = 0;
    }
    void stage_update(double dt) {
        if (mode != 6) return;
        stage_t += dt; const double D = 500, H = 2000;
        if (stage_ph == 0) { fade_k = std::min(1.0, stage_t / D); if (stage_t >= D) { stage_ph = 1; stage_t = 0; fade_k = 1; } }
        else if (stage_ph == 1) { if (stage_t >= H) { stage_ph = 2; stage_t = 0; } }
        else { fade_k = std::max(0.0, 1 - stage_t / D); if (stage_t >= D) { fade_k = 1; mode = 2; load_level(stage_n); want_song = level_song(stage_n); } }
    }
    void start_game_now(bool two) {
        H[0].ch = sel_ch; H[1].ch = 1 - sel_ch;
        H[0].joined = true; H[1].joined = two; g_diff = difficulty; credits_left = credits; cont_cd = 0;
        for (auto& h : H) h.lives = 1;
        t341d = 4000; fresh_game = true; not_all_hard = false; stage_begin(1);
    }
    void menu_key(int k) {   // 0 left,1 right,2 up,3 down,4 enter,5 back
        if (mode == 6 || mode == 8) return;
        if (mode == 7) { gm_key(k); return; }
        if (mode == 5 || fade_ph) {
            if (fade_ph == 1 || fade_ph == 3) return;
            if (k == 0) sel_ch = 0; else if (k == 1) sel_ch = 1;
            else if (k == 4) { fade_ph = 3; fade_t = 0; play_sound(sel_ch == 0 ? 4 : 3); }   // the selected hero's voice: PEE04 / GITY02 (HYPOTHESIS: the selection screen code was not found, the heroes' shouts were used)
            else if (k == 5) { fade_ph = 0; fade_k = 1; enter_title_menu(); }
            return;
        }
        if (mode == 0) {
            if (k == 0 || k == 1) msel ^= 1; else if (k == 2 || k == 3) msel ^= 2;
            else if (k == 4) { if (msel == 0) { mode = 10; nsel = 0; gm_palette(); } else if (msel == 2) { mode = 11; gm_sel = 0; slots_read(); gm_palette(); } else if (msel == 1) { mode = 1; osel = 0; load_palette(dir, 34, pal); } else want_quit = 1; }
            else if (k == 5) want_quit = 1;
        } else if (mode == 10) {   // after START NEW GAME: one or two players
            if (k == 2 || k == 3 || k == 0 || k == 1) nsel ^= 1;
            else if (k == 5) { mode = 0; load_palette(dir, 17, pal); }
            else if (k == 4) start_game(nsel == 1);   // the window stays on screen during the fade (fade_ph 1), then fade_update switches to hero selection
        } else if (mode == 11) {   // LOAD GAME: LOAD GAME: save slots
            if (k == 2) gm_sel = (gm_sel + 2) % 3; else if (k == 3) gm_sel = (gm_sel + 1) % 3;
            else if (k == 5) { mode = 0; load_palette(dir, 17, pal); }
            else if (k == 4 && slots[gm_sel].ok) gm_load(gm_sel);
        } else if (mode == 3) {   // KEY CHANGE: KEY CHANGE: row 0 EXIT, 1 PLAYER, 2..8 actions
            if (kcap >= 0) { if (k == 5) kcap = -1; return; }
            if (k == 2) ksel = (ksel + 8) % 9; else if (k == 3) ksel = (ksel + 1) % 9;
            else if (k == 5 || (k == 4 && ksel == 0)) { mode = 1; osel = 5; keys_save(); }
            else if (ksel == 1 && (k == 0 || k == 1 || k == 4)) kplayer ^= 1;
            else if (ksel >= 2 && k == 4) kcap = ksel - 2;
        } else if (mode == 1) {
            { const int nr = g_unlocked ? 8 : 7; if (k == 2) { osel = (osel + nr - 1) % nr; if (opt_game && osel == 1) osel = 0; } else if (k == 3) { osel = (osel + 1) % nr; if (opt_game && osel == 1) osel = 2; } }
            if (k == 2 || k == 3) {}
            else if (k == 5 || (k == 4 && osel == 0)) { const bool og = opt_game; if (title_dirty) { title_sprites(); title_dirty = false; } mode = og ? 7 : 0; opt_game = false; if (og) gm_palette(); else load_palette(dir, 17, pal); want_song = -1; }
            else if (k == 4 && osel == 5) { mode = 3; ksel = 0; kcap = -1; }
            else if (k == 0 || k == 1 || k == 4) {
                int d = k == 0 ? -1 : 1;
                if (osel == 1) { if (!opt_game) difficulty = difficulty == 1 ? 2 : 1; }
                else if (osel == 2) speed = std::max(0, std::min(3, speed + d));
                else if (osel == 3) { musictest = (musictest + d + 16) % 16; want_song = musictest; }
                else if (osel == 4) credits = std::max(0, std::min(9, credits + d));
                else if (osel == 6) { g_lang = (g_lang + d + 3) % 3; lang_save(); lang_apply(); title_dirty = true; }
                else if (osel == 7) { g_jump = !g_jump; extras_save(); }
            }
        }
    }

    // ---- in-game menu (mode 7): Esc during play. Background - the main menu animation without the logo and copyright ----
    struct SaveSlot { int ok = 0, level = 1, diff = 1, two = 0, ch = 0, credits = 0, allhard = 0, lives[2] = {1, 1}, score[2] = {0, 0}, charges[2] = {0, 0}, power[2] = {0, 0}; };
    SaveSlot slots[3]; int gm_sel = 0, gm_sub = 0, gm_yes = 0; bool opt_game = false; uint32_t gm_msg_until = 0; uint8_t gm_pal[768];
    static std::string slot_file(int i) { return "save" + std::to_string(i + 1) + ".dat"; }
    void slots_read() {
        for (int i = 0; i < 3; i++) {
            SaveSlot s; FILE* f = std::fopen(slot_file(i).c_str(), "r");
            if (f) {
                int v = 0;
                if (std::fscanf(f, "%d %d %d %d %d %d %d", &v, &s.level, &s.diff, &s.two, &s.ch, &s.credits, &s.allhard) == 7 && v == 1 && s.level >= 1 && s.level <= 7) {
                    bool ok = true; for (int k = 0; k < 2; k++) if (std::fscanf(f, "%d %d %d %d", &s.lives[k], &s.score[k], &s.charges[k], &s.power[k]) != 4) ok = false;
                    s.ok = ok;
                }
                std::fclose(f);
            }
            slots[i] = s;
        }
    }
    bool slot_write(int i) {
        FILE* f = std::fopen(slot_file(i).c_str(), "w"); if (!f) return false;
        std::fprintf(f, "1 %d %d %d %d %d %d\n", level_no, g_diff, H[1].joined ? 1 : 0, H[0].ch, credits_left, not_all_hard ? 0 : 1);
        for (int k = 0; k < 2; k++) std::fprintf(f, "%d %d %d %d\n", H[k].lives, lvl_sc[k], lvl_ch[k], lvl_pw[k]);
        std::fclose(f); return true;
    }
    void gm_palette() {   // title palette 17 + HUD font colors (0x90..0xFD) from palette 34
        uint8_t p34[768]; load_palette(dir, 17, pal);
        if (load_palette(dir, 34, p34)) std::memcpy(pal + 0x90 * 3, p34 + 0x90 * 3, (0xFE - 0x90) * 3);
    }
    void gm_open() {
        std::memcpy(gm_pal, pal, sizeof pal); set_pause(false);
        if (titleset.s.empty()) enter_title_menu();
        gm_palette(); mode = 7; gm_sel = 0; gm_sub = 0; opt_game = false; want_song = -1; gm_msg_until = 0; slots_read();
    }
    void gm_close() { std::memcpy(pal, gm_pal, sizeof pal); mode = 2; want_song = level_song(level_no); }
    void gm_load(int i) {
        const SaveSlot& s = slots[i];
        H[0].ch = s.ch < 0 ? 0 : s.ch; H[1].ch = 1 - H[0].ch; H[0].joined = true; H[1].joined = s.two != 0; g_diff = s.diff; credits_left = s.credits; cont_cd = 0; t341d = 4000;
        for (int k = 0; k < 2; k++) { H[k].lives = s.lives[k]; H[k].items.score = s.score[k]; H[k].items.charges = s.charges[k]; H[k].power = s.power[k]; }
        fresh_game = false; not_all_hard = !s.allhard; ovl = 0; stage_begin(s.level);
    }
    void gm_key(int k) {   // 0 left,1 right,2 up,3 down,4 enter,5 back
        if (gm_sub == 0) {
            if (k == 2) gm_sel = (gm_sel + 4) % 5; else if (k == 3) gm_sel = (gm_sel + 1) % 5;
            else if (k == 5) gm_close();
            else if (k == 4) {
                if (gm_sel == 0) gm_close();
                else if (gm_sel == 1 || gm_sel == 2) { gm_sub = gm_sel; gm_sel = 0; }
                else if (gm_sel == 3) { mode = 1; osel = 0; opt_game = true; load_palette(dir, 34, pal); }
                else { gm_sub = 3; gm_yes = 0; }
            }
        } else if (gm_sub == 1 || gm_sub == 2) {
            if (k == 2) gm_sel = (gm_sel + 2) % 3; else if (k == 3) gm_sel = (gm_sel + 1) % 3;
            else if (k == 5) { gm_sel = gm_sub; gm_sub = 0; }
            else if (k == 4) {
                if (gm_sub == 1) { if (slot_write(gm_sel)) { slots_read(); gm_msg_until = SDL_GetTicks() + 1500; play_sound(6); } }
                else if (slots[gm_sel].ok) gm_load(gm_sel);
            }
        } else {
            if (k == 2 || k == 3 || k == 0 || k == 1) gm_yes ^= 1;
            else if (k == 5 || (k == 4 && !gm_yes)) { gm_sub = 0; gm_sel = 4; }
            else if (k == 4) { enter_title_menu(); }
        }
    }
    std::string slot_text(int i) {
        std::string t = tr("SLOT") + " " + std::to_string(i + 1) + "  ";
        if (slots[i].ok) t += tr("LEVEL") + " " + std::to_string(slots[i].level) + "  " + tr(slots[i].diff == 2 ? "HARD" : "NORMAL") + (slots[i].two ? "  2P" : ""); else t += tr("EMPTY");
        return t;
    }
    void draw_gmenu() {
        auto ctr = [&](const std::string& t, int y) { ltext(t, 160 - lwidth(t) / 2, y); };
        if (gm_sub == 0) {
            const std::string it[5] = {tr("RESUME"), tr("SAVE GAME"), tr("LOAD GAME"), tr("OPTIONS"), tr("EXIT TO MAIN MENU")};
            ctr(tr("GAME MENU"), 40);
            for (int i = 0; i < 5; i++) ctr(it[i], 65 + 14 * i);
            put(titleset, 4, 160 - lwidth(it[gm_sel]) / 2 - 12, 65 + 14 * gm_sel);
        } else if (gm_sub == 1 || gm_sub == 2) {
            ctr(tr(gm_sub == 1 ? "SAVE GAME" : "LOAD GAME"), 40);
            for (int i = 0; i < 3; i++) ltext(slot_text(i), 70, 70 + 16 * i);
            put(titleset, 4, 56, 70 + 16 * gm_sel);
            if (gm_sub == 1 && SDL_GetTicks() < gm_msg_until) ctr(tr("SAVED!"), 130);
        } else {
            ctr(tr("EXIT TO MAIN MENU?"), 55); ctr(tr("ANY UNSAVED PROGRESS WILL BE LOST"), 70);
            const std::string no = tr("NO"), yes = tr("YES");
            ctr(no, 95); ctr(yes, 109);
            put(titleset, 4, 160 - lwidth(gm_yes ? yes : no) / 2 - 12, gm_yes ? 109 : 95);
        }
    }
    // interface text: ASCII in the HUD font (only A-Z, 0-9, . ! ?; space and unknown characters give a 6 px gap; quotes are drawn in), the rest with 11 px glyphs
    int lwidth(const std::string& s) const { int w = 0; for (auto& e : utf8_split(s)) w += e.first == '"' ? 8 : e.first < 128 ? 6 : 12; return w; }
    void ltext(const std::string& s, int x, int y) {
        bool cj = false; for (unsigned char ch : s) if (ch >= 0x80) cj = true;
        if (cj) {
            const Cv c = cj_canvas(s);
            for (int cy = 0; cy < c.h; cy++) for (int cx = 0; cx < c.w; cx++) {
                const uint8_t v = c.v[cy * c.w + cx]; const int sx = x - 1 + cx, sy = y - 3 + cy; if (!v || sx < 0 || sx >= SCREEN_W || sy < 0 || sy >= SCREEN_H) continue;
                fb[sy * SCREEN_W + sx] = v == 3 ? 0xfa : v == 1 ? 0xad : 0xb7;
            }
        }
        for (auto& e : utf8_split(s)) {
            const uint32_t ch = e.first;
            if (ch >= 128) { x += 12; continue; }
            if (ch == '"') {
                static const char* Q[5] = {"ff.", "fAf", "fAf", "fBf", ".f."};
                for (int k = 0; k < 2; k++) for (int r = 0; r < 5; r++) for (int cc = 0; cc < 3; cc++) {
                    const char q = Q[r][cc]; if (q == '.') continue;
                    const int sx = x + 1 + k * 4 + cc, sy = y + r; if (sx >= 0 && sx < SCREEN_W && sy >= 0 && sy < SCREEN_H) fb[sy * SCREEN_W + sx] = q == 'f' ? 0xfa : q == 'A' ? 0xad : 0xb7;
                }
                x += 8; continue;
            }
            const int u = std::toupper((int)ch);
            const int f = u >= 'A' && u <= 'Z' ? u - 0x37 : u >= '0' && u <= '9' ? u - '0' : u == '.' ? 36 : u == '!' ? 38 : u == '?' ? 39 : -1;
            if (f >= 0) hput(f, x, y);
            x += 6;
        }
    }
    int rowy(int r) const { return 25 + r * (g_lang ? 13 : 10); }   // rows of the OPTIONS and KEY CHANGE screens (Korean and Chinese use a larger pitch: 11 px glyphs)
    bool title_dirty = false;
    // ENGLISH.FNT text (8x16) and 16 px glyphs; gradient as in the subtitles
    void eng_textu(const std::string& t, int x, int y, uint8_t* buf) {
        if (efnt.size() < 4096) return;
        for (auto& e : utf8_split(t)) {
            const int cp = (int)e.first;
            for (int r = 0; r < 16; r++) {
                const int idx = std::min(0x5A, 0x4C + std::max(0, r - 3) * 14 / 10), yy = y + 2 + r; if (yy < 0 || yy >= 200) continue;
                if (cp < 128) {
                    const uint8_t bits = efnt[(uint8_t)cp * 16 + r];
                    for (int b = 0; b < 8; b++) { const int xx = x + b; if ((bits >> (7 - b) & 1) && xx >= 0 && xx < 320) buf[yy * 320 + xx] = (uint8_t)idx; }
                } else {
                    auto it = g_cj.find((uint32_t)cp); if (it == g_cj.end()) continue;
                    for (int b = 0; b < 16; b++) { const int xx = x + b; if ((it->second.r16[r] >> (15 - b) & 1) && xx >= 0 && xx < 320) buf[yy * 320 + xx] = (uint8_t)idx; }
                }
            }
            x += cp < 128 ? 8 : 16;
        }
    }
    static std::vector<std::string> wrap_px(const std::string& t, int maxw) {   // wrapping by width: spaces and any boundaries between ideographs; closing marks don't move to a new line
        std::vector<std::string> L; std::string cur; int cw = 0;
        static const std::string noStart = "，。！？：；、．）」』";
        for (auto& e : utf8_split(t)) {
            const int w = e.first < 128 ? 8 : 16;
            if (e.first == ' ' && cur.empty()) continue;
            if (cw + w > maxw && e.first != ' ' && !(e.first >= 128 && noStart.find(e.second) != std::string::npos)) {
                const size_t sp = (e.first < 128 || g_lang == 1) ? cur.rfind(' ') : std::string::npos;
                if (sp != std::string::npos) { L.push_back(cur.substr(0, sp)); cur = cur.substr(sp + 1); cw = w16(cur); } else { L.push_back(cur); cur.clear(); cw = 0; }
            }
            cur += e.second; cw += w;
        }
        if (!cur.empty()) L.push_back(cur); return L;
    }
    // language names (한국어, 中文) cannot be typeset in the HUD font: draw them as ready-made 9 px images in the HUD style (outline 0xFA, fill 0xAD on top and 0xB7 on the bottom)
    void cjk_name(int lang, int x, int y) {
        static const char* KO[9] = {
            "..#...#..######........#",
            "#####.#.......#...###..#",
            "......#.......#...#.##.#",
            ".###..##......#..##..###",
            ".#..#.#.########..#..#.#",
            ".###..#.....#.....#.##.#",
            "..#...#..######...###..#",
            "..#...........#........#",
            "..#####.......#........#"};
        static const char* ZH[9] = {
            "...#........#....",
            "...#........#....",
            "#######.#########",
            "#..#..#...#...#..",
            "#..#..#...##.##..",
            "#######....#.#...",
            "#..#..#.....#....",
            "...#......##.##..",
            "...#....###...##."};
        const char* const* R = lang == 1 ? KO : ZH; const int w = (int)std::strlen(R[0]);
        auto fill = [&](int px, int py) { return px >= 0 && py >= 0 && px < w && py < 9 && R[py][px] == '#'; };
        for (int py = -1; py <= 9; py++) for (int px = -1; px <= w; px++) {
            const int sx = x + px, sy = y + py; if (sx < 0 || sx >= SCREEN_W || sy < 0 || sy >= 200) continue;
            if (fill(px, py)) fb[sy * SCREEN_W + sx] = py < 4 ? 0xad : 0xb7;
            else if (fill(px - 1, py) || fill(px + 1, py) || fill(px, py - 1) || fill(px, py + 1)) fb[sy * SCREEN_W + sx] = 0xfa;
        }
    }
    void draw_menu() {
        std::memset(fb, 0xfe, sizeof fb);
        static const int tx[18] = {-27,129,285,-105,51,207,-27,129,285,-105,51,207,-27,129,285,-105,51,207}, ty[18] = {-13,-13,-13,39,39,39,91,91,91,143,143,143,195,195,195,247,247,247};
        int k = menu_phase % 26;
        for (int i = 0; i < 18; i++) put(titleset, 2, tx[i] + 3 * k, ty[i] - 2 * k);
        if (mode != 7) { put(titleset, 0, 26, 18); put(titleset, 1, 163, 18); }
        if (mode == 7) draw_gmenu();
        else if (mode == 10 || mode == 11) {   // windows after START NEW GAME / LOAD GAME: in place of the menu labels, the copyright stays
            blit(fb, SCREEN_W, SCREEN_H, copyrt, 73, 121, false);
            if (mode == 10) { ltext(tr("ONE PLAYER"), 73, 121); ltext(tr("TWO PLAYERS"), 73, 134); put(titleset, 4, 59, nsel ? 134 : 121); }
            else {
                for (int i = 0; i < 3; i++) ltext(slot_text(i), 73, 116 + 13 * i);
                put(titleset, 4, 59, 116 + 13 * gm_sel);
            }
        }
        else if (mode == 0) {
            put(titleset, 3, 73, 121);
            static const int cx[4] = {59, 160, 59, 160}, cy[4] = {121, 121, 134, 134};
            put(titleset, 4, cx[msel], cy[msel]);
        } else if (mode == 1) {
            const std::string title = tr("OPTIONS"); ltext(title, 168 - lwidth(title) / 2, 10);   // in the original «OPTION» (a bug); title centered
            ltext(tr("KEY CHANGE"), 100, rowy(5));
            ltext(tr("EXIT"), 100, rowy(0)); if (!opt_game) ltext(tr("OPT_LEVEL", "LEVEL"), 100, rowy(1)); ltext(tr("SPEED"), 100, rowy(2)); ltext(tr("MUSIC TEST"), 100, rowy(3)); ltext(tr("CONTINUE"), 100, rowy(4));
            ltext(tr("LANGUAGE"), 100, rowy(6));
            if (g_lang == 0) htext("ENGLISH", 200, rowy(6)); else cjk_name(g_lang, 200, rowy(6));
            if (g_unlocked) { ltext(tr("LEVEL JUMP"), 100, rowy(7)); ltext(tr(g_jump ? "ON" : "OFF"), 200, rowy(7)); }   // the row appears after beating the game on Hard
            if (!opt_game) ltext(tr(difficulty == 1 ? "NORMAL" : "HARD"), 200, rowy(1));
            static const char* sp[4] = {"SLOW", "NORMAL", "FAST", "VERY FAST"};
            ltext(tr(sp[speed]), 200, rowy(2));
            char b[8]; std::snprintf(b, sizeof b, "%02d", musictest); htext(b, 200, rowy(3));
            std::snprintf(b, sizeof b, "%02d", credits); htext(b, 200, rowy(4));
            put(titleset, 4, 90, rowy(osel));
        }
        if (mode == 3) {
            static const char* an[7] = {"LEFT", "RIGHT", "UP", "DOWN", "ATTACK", "JUMP", "SPECIAL"};
            const std::string title = tr("KEY CHANGE"); ltext(title, 170 - lwidth(title) / 2, 10); ltext(tr("EXIT"), 100, rowy(0)); ltext(tr("PLAYER") + (kplayer ? " 2" : " 1"), 100, rowy(1));
            for (int i = 0; i < 7; i++) {
                ltext(tr(an[i]), 100, rowy(2 + i));
                if (kcap == i) { ltext(tr("PRESS KEY"), 170, rowy(2 + i)); continue; }
                std::string nm = SDL_GetScancodeName((SDL_Scancode)g_keys[kplayer][i]);
                std::string u; for (char ch : nm) u += (char)std::toupper((unsigned char)ch);
                htext(u.substr(0, 11), 170, rowy(2 + i));
            }
            put(titleset, 4, 90, rowy(ksel));
        }
    }
    void draw_interp(double alpha) {
        if (mode == 8) { std::memcpy(fb, wcur, sizeof fb); std::memcpy(pal, wpal, sizeof pal); return; }
        if (mode == 4) { std::memcpy(fb, fli.scr, sizeof fb); std::memcpy(pal, fli.pal, sizeof pal); return; }
        if (mode == 5) { std::memcpy(fb, sbg[sel_ch], sizeof fb); std::memcpy(pal, ipal, sizeof pal); return; }
        if (mode == 6) { std::memcpy(fb, sstage, sizeof fb); std::memcpy(pal, ipal, sizeof pal); return; }
        if (mode == 9) { draw_credits(); return; }
        if (mode != 2) { draw_menu(); return; }
        if (prevv.size() != curv.size() || curv.empty()) { draw(); return; }
        size_t i = 0;
        for_pos([&](auto& r) { int p = prevv[i], c = curv[i]; i++; r = (std::abs(c - p) > 48 || c == p) ? c : (int)std::lround(p + (c - p) * alpha); });
        draw();
        i = 0; for_pos([&](auto& r) { r = (std::remove_reference_t<decltype(r)>)curv[i++]; });
    }
    void draw() {
        if (mode == 8) { std::memcpy(fb, wcur, sizeof fb); std::memcpy(pal, wpal, sizeof pal); return; }
        if (mode == 4) { std::memcpy(fb, fli.scr, sizeof fb); std::memcpy(pal, fli.pal, sizeof pal); return; }
        if (mode == 5) { std::memcpy(fb, sbg[sel_ch], sizeof fb); std::memcpy(pal, ipal, sizeof pal); return; }
        if (mode == 6) { std::memcpy(fb, sstage, sizeof fb); std::memcpy(pal, ipal, sizeof pal); return; }
        if (mode == 9) { draw_credits(); return; }
        if (mode != 2) { draw_menu(); return; }
        std::memset(fb, 0, sizeof fb);
        int c0 = cam / TILE, off = cam % TILE;
        for (int r = 0; r < level.rows; r++)
            for (int i = 1; i < 20; i++) {
                int c = c0 + i; if (c >= level.cols) continue;
                const auto& t = level.tiles[std::min<size_t>(level.at(c, r), level.tiles.size() - 1)];
                int x0 = i * TILE - off, y0 = 4 + r * TILE;
                for (int y = 0; y < TILE; y++) for (int x = 0; x < TILE; x++) {
                    int xx = x0 + x, yy = y0 + y;
                    if (xx >= 0 && xx < SCREEN_W && yy >= 0 && yy < SCREEN_H) fb[yy * SCREEN_W + xx] = t[y * TILE + x];
                }
            }
        draw_scene();
        // player and enemies in depth order (Y); the player is drawn after enemies with a smaller Y
        for (auto& h : H) if (h.joined) h.items.draw(fb, SCREEN_W, SCREEN_H, cam, ew.slot[15]);
        // shadows (2E89:0A37): set 23 frame 0x33; player x+38 (in costume +75), y+70; enemy x+28, y+65 (offsets from fields +0x5BF/+0x5C1 of the enemy record)
        if (hudset.s.size() > 0x33) {
            const Sprite& sh = hudset.s[0x33];
            for (auto& o : ew.g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350)) blit(fb, SCREEN_W, SCREEN_H, sh, o.x + 28 - cam, o.y + 65, o.facing == 1);
            for (auto& h : H) if (h.joined && h.active) blit(fb, SCREEN_W, SCREEN_H, sh, h.px + (h.mech ? 75 : 38) - cam, h.py + 70, h.flip);
        }
        {   // depth order: a hero above an object in Y is drawn first and is overlapped by it (hero ground line py+78, enemy y+77)
            const Hero* o[2] = {&H[0], &H[1]}; if (H[1].py < H[0].py) std::swap(o[0], o[1]);
            bool done[2] = {false, false};
            ew.draw(fb, SCREEN_W, SCREEN_H, cam,
                [&](int oy) { for (int k = 0; k < 2; k++) if (!done[k] && o[k]->active && o[k]->py + 1 < oy) { o[k]->draw(fb); done[k] = true; } },
                [&]() { for (int k = 0; k < 2; k++) if (!done[k] && o[k]->active) { o[k]->draw(fb); done[k] = true; } });
            ew.draw_proj(fb, SCREEN_W, SCREEN_H, cam);
        }
        // GO hint while waiting for the next wave (frame 19 of slot 15; position tuned by eye, hypothesis)
        if (ew.c66c == 1 && (frame_counter / 6) % 2 == 0 && ew.slot[15].s.size() > 19) blit(fb, SCREEN_W, SCREEN_H, ew.slot[15].s[19], 0xd2, 0x5a, false);
        for (auto& h : H) if (h.joined) draw_hud(h);
        draw_hud_common();
        for (int p = 0; p < 2; p++) draw_enemy_panel(p);
        if (dbg) {   // F3: «ground» lines (Y+78) of the hero and enemies; enemy line color by |dy| to the nearest hero: <=6 green, <=8 yellow, otherwise red
            for (auto& h : H) if (h.active) rect(h.px - cam, h.py + 78, 110, 1, 0xd3);
            for (auto& o : ew.g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350)) {
                int best = 999, sg = 0; for (auto& h : H) if (h.active && std::abs(o.y - h.py) < best) { best = std::abs(o.y - h.py); sg = o.y - h.py; }
                rect(o.x - cam, o.y + 77, 90, 1, best <= 6 ? 0xd3 : best <= 8 ? 0xad : 0xbd);
                htext(std::string(sg < 0 ? "U" : "D") + std::to_string(best), o.x - cam + 30, o.y + 66);
            }
        }
        if (ovl == 3) {
            ovl_text("CONTINUE", 0x4c); int sec = std::max(0, ovl_wait - 1) / 10; const SpriteSet& s7 = ew.slot[7];
            if (0x1a + sec < (int)s7.s.size()) blit(fb, SCREEN_W, SCREEN_H, s7.s[0x1a + sec], 150, 0x68, false);
            char b[24]; std::snprintf(b, sizeof b, "CREDIT %02d", credits_left); htext(b, 130, 0x90);
        }
        if (ovl == 1) ovl_text("TIME OVER", 0x4c); else if (ovl == 2) ovl_text("GAME OVER", 0x56);
        if (clear_on) draw_clear();
    }
    // «STAGE CLEAR» in the large font of slot 7 (like GAME OVER): the text rises from bottom to top over 1.6 s and simultaneously «materializes» out of thin air (ordered dithering by transparency)
    void draw_clear() {
        const int ms = clear_ms >= 0 ? clear_ms : (int)(SDL_GetTicks() - clear_t0);
        const double p = std::min(1.0, ms / 1600.0), e = 1 - (1 - p) * (1 - p) * (1 - p);   // ease-out toward the end
        const double alpha = std::min(1.0, p * 1.4);
        const int y0 = VIEW_Y + VIEW_H, y1 = 0x56, y = y0 + (int)((y1 - y0) * e + (e < 1 ? 0.5 : 0));
        static const int B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
        const char* t = "STAGE CLEAR"; const SpriteSet& s7 = ew.slot[7]; const int x0 = (SCREEN_W - 11 * 12) / 2;
        for (int i = 0; t[i]; i++) {
            if (t[i] == ' ' || t[i] - 'A' >= (int)s7.s.size()) continue;
            const Sprite& sp = s7.s[t[i] - 'A'];
            for (int yy = 0; yy < sp.h; yy++) for (int xx = 0; xx < sp.w; xx++) {
                if (!sp.mask[yy * sp.w + xx]) continue;
                const int sx = x0 + i * 12 + xx, sy = y + yy; if (sx < VIEW_X || sx >= VIEW_X + VIEW_W || sy < VIEW_Y || sy >= VIEW_Y + VIEW_H) continue;
                if (B[(sy & 3) * 4 + (sx & 3)] >= alpha * 16 + 0.001 && alpha < 1) continue;
                fb[sy * SCREEN_W + sx] = sp.px[yy * sp.w + xx];
            }
        }
    }
    // renders the playfield into a 320x200 RGBA buffer; black outside the field
    void to_rgba(uint32_t* out) const {
        for (int y = 0; y < SCREEN_H; y++) for (int x = 0; x < SCREEN_W; x++) {
            bool in = mode != 2 || (x >= VIEW_X && x < VIEW_X + VIEW_W && y >= VIEW_Y && y < VIEW_Y + VIEW_H);
            uint8_t i = in ? fb[y * SCREEN_W + x] : 0;
            out[y * SCREEN_W + x] = in ? (0xFF000000u | (unsigned)(pal[i * 3] * fade_k) << 16 | (unsigned)(pal[i * 3 + 1] * fade_k) << 8 | (unsigned)(pal[i * 3 + 2] * fade_k)) : 0xFF000000u;
        }
    }
};

static MusicPlayer g_music;
static void audio_cb(void*, Uint8* stream, int len) {
    int frames = len / 4; int16_t* o = (int16_t*)stream;
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_paused) { std::memset(o, 0, (size_t)frames * 4); g_psnd.mix(o, frames); return; }   // pause: silence, only the pause sound
    g_music.render(o, frames);
    static const double MUSIC_ATT = std::pow(10.0, -4.0 / 20.0);   // overall music attenuation of 4 dB (by request; sound effects are unaffected)
    const double gm = g_music.gain() * MUSIC_ATT;   // volume normalization per song (no clipping); soft limiting only for rare peaks above 0.9 of full scale
    for (int i = 0; i < frames * 2; i++) {
        double v = o[i] * gm / 32768.0, a = std::fabs(v);
        if (a > 0.9) a = 0.9 + 0.1 * std::tanh((a - 0.9) / 0.1);
        o[i] = (int16_t)(std::copysign(a, v) * 32767.0);
    }
    g_sfx.mix(o, frames, 44100);
}


// simple bot for windowless testing: walks to the nearest enemy and hits; with no enemies - walks right
static Input bot_input(Game& g, Hero& h) {
    int tx = -1, ty = 0, bd = 1 << 30;
    for (auto& o : g.ew.g.obj) if (o.active == 1 && !(o.type >= 333 && o.type <= 350) && std::abs(o.x - h.px) < bd) { bd = std::abs(o.x - h.px); tx = o.x; ty = o.y; }
    for (int k = 0; k < 7; k++) { auto& p = h.items.it[k]; if (p.state == 1 && !(p.type == 6 && h.items.holding == 1) && (tx < 0 || bd > 120) && std::abs(p.x - h.px) < 200) { tx = p.x + 0x14 - 0x28; ty = p.y; bd = 0; } }
    bool l = false, r = false, u = false, d = false, a = false;
    if (tx < 0) { r = true; d = h.idx == 0; u = h.idx == 1; } else {
        if (h.py < ty - 4) d = true; else if (h.py > ty + 4) u = true;
        int gap = tx - h.px;
        if (gap > 70) r = true; else if (gap < -40) l = true;
        else { a = true; if (gap > 0 && !h.flip) r = true; if (gap <= 0 && h.flip) l = true; }
    }
    if (h.pgrab > 0) a = g.frame_counter % 2 == 0;
    if (getenv("PG_MOVE")) { int ph = g.frame_counter % 50; if (r) { int q = g.frame_counter % 10; if (h.prun == 0) r = !(q == 1 || q == 4); }
        if (ph == 10) { a = false; } else if (ph == 12) a = false; if (h.prun > 0) a = g.frame_counter % 2 == 0; }
    bool jb = getenv("PG_MOVE") && g.frame_counter % 50 == 10;
    bool bb = jb || a && (g.frame_counter % 30 == 7 || (getenv("PG_SPEC") && g.frame_counter % 4 == 0)), cc = h.items.charges > 0 && g.frame_counter % 25 == 3;
    return {l, r, u, d, a, bb, cc};
}

int main(int argc, char** argv) {
    keys_load(); lang_load(); lang_apply(); extras_load();
    Game g;
    int first = 2;
    if (argc >= 2 && argv[1][0] != '-') g.dir = argv[1];
    else {                                                    // game folder not specified: look next to the program
        first = 1; std::vector<std::string> c;
        if (char* b = SDL_GetBasePath()) { std::string s = b; c.push_back(s + "game/"); c.push_back(s); c.push_back(s + "../"); }
        c.push_back("game/"); c.push_back("./");
        for (auto& d : c) { FILE* f = std::fopen((d + "DATA.DAT").c_str(), "rb"); if (f) { std::fclose(f); g.dir = d; break; } }
        if (g.dir.empty()) { std::fprintf(stderr, "Game folder (DATA.DAT) not found. Put the game files in the game folder next to the program.\n"); SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "P&G Special", "Game files (DATA.DAT) not found.\nPut them in the game folder next to the program.", nullptr); return 2; }
    }
    int level = 1, dumpCam = -1, frames = 0; const char* dump = nullptr; bool audio = true, trig = false, bot = false, two = false, title = true, ttl_dump = false; int wave = -1, movie_test = -1, intro_ms = -1; bool no_movies = false;
    for (int i = first; i < argc; i++) {
        if (!std::strcmp(argv[i], "--level") && i + 1 < argc) { level = std::atoi(argv[++i]); title = false; }
        else if (!std::strcmp(argv[i], "--title")) ttl_dump = true;
        else if (!std::strcmp(argv[i], "--stage") && i + 1 < argc) { ttl_dump = true; g.mode = 6; g.stage_n = std::atoi(argv[++i]); }
        else if (!std::strcmp(argv[i], "--select")) { ttl_dump = true; g.mode = 5; }
        else if (!std::strcmp(argv[i], "--option")) { ttl_dump = true; g.mode = 1; }
        else if (!std::strcmp(argv[i], "--dump") && i + 1 < argc) dump = argv[++i];
        else if (!std::strcmp(argv[i], "--cam") && i + 1 < argc) dumpCam = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--frames") && i + 1 < argc) frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--trigger")) trig = true;
        else if (!std::strcmp(argv[i], "--bot")) bot = true;
        else if (!std::strcmp(argv[i], "--two")) two = true;
        else if (!std::strcmp(argv[i], "--boost") && i + 1 < argc) MOVE_BOOST = std::atof(argv[++i]);
        else if (!std::strcmp(argv[i], "--tick") && i + 1 < argc) TICK_MS = std::atof(argv[++i]);   // logic step in ms (for tuning the speed)
        else if (!std::strcmp(argv[i], "--wave") && i + 1 < argc) wave = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--god")) g.god = true;
        else if (!std::strcmp(argv[i], "--movie") && i + 1 < argc) { movie_test = std::atoi(argv[++i]); }
        else if (!std::strcmp(argv[i], "--no-movies")) no_movies = true;
        else if (!std::strcmp(argv[i], "--intro") && i + 1 < argc) { intro_ms = std::atoi(argv[++i]); }
        else if (!std::strcmp(argv[i], "--no-audio")) audio = false;
    }
    if (!g.data.load(g.dir, "DATA") || !g.fx4.load(g.dir, "FX4")) { std::fprintf(stderr, "Not found: DATA.DAT/IND or FX4.DAT/IND in %s\n", argv[1]); return 1; }
    if (!g.load_level(level)) { std::fprintf(stderr, "Failed to load level %d\n", level); return 1; }
    g.H[0].joined = true; g.H[1].joined = two; g.load_level(level);
    if (getenv("PG_OVL")) g.dbg = true;
    if (title || ttl_dump) { int m = g.mode; g.enter_title(); if (ttl_dump && m == 6) { int n = g.stage_n; g.stage_begin(n); for (int t = 0; t < (getenv("PG_FADE") ? atoi(getenv("PG_FADE")) : 1000); t += 10) g.stage_update(10); }
    if (ttl_dump && m == 5) { g.start_game(false); if (getenv("PG_FADE")) { for (int t = 0; t < atoi(getenv("PG_FADE")); t += 10) g.fade_update(10); } else { g.fade_update(600); g.fade_update(600); } if (getenv("PG_G")) g.sel_ch = 1; } if (ttl_dump && m == 1) { g.mode = 1; load_palette(g.dir, 34, g.pal); } if (ttl_dump && getenv("PG_KC")) { g.mode = 3; g.ksel = 3; g.kcap = 4; load_palette(g.dir, 34, g.pal); } }
    if (getenv("PG_ENDNOTES")) { g.win_hard = atoi(getenv("PG_ENDNOTES")) > 1; g.endnotes_begin(); g.cr_page = std::min(g.cr_page, (int)g.cr_pages.size() - 1); if (atoi(getenv("PG_ENDNOTES")) > 1) g.cr_page = 1; g.cr_t = 1500; g.fade_k = 1; }
    if (getenv("PG_CREDITS")) { g.credits_begin(); g.credits_update(atof(getenv("PG_CREDITS"))); }
    g.movies = !dump && !no_movies && title && !ttl_dump;   // movies only in a normal launch from the title
    if (intro_ms >= 0) { g.movies = true; g.intro_begin(); }
    else if (movie_test >= 0) { g.movies = true; g.play_movie(movie_test, true, -2, 0); }
    else if (g.movies) { g.mode = 0; if (!g.play_movie(0, false, 0xF, 0)) g.enter_title(); }
    if (wave >= 0) { g.ew.c66e = wave; g.ew.c66c = 2; }   // debug: call wave N right away

    if (dump) {   // no window: run the logic and save a frame
        if (dumpCam >= 0) { g.cam = dumpCam; g.H[0].px = g.cam + 0x8C; }
        if (trig) { if (g.level_no == 1) g.t3463 = 1; else if (g.level_no == 7) g.c09f8 = 1; }
        if (getenv("PG_TS")) { g.stage_begin(atoi(getenv("PG_TS"))); for (int t = 0; t < 3600; t += 10) g.stage_update(10); }
    g.menu_phase = frames;
        if (intro_ms >= 0) { for (int t = 0; t < intro_ms; t += 10) { g.movie_update(10); if (getenv("PG_BLK") && g.mode == 4) { long sm = 0; for (int i = 0; i < 64000; i++) sm += g.fli.scr[i]; std::fprintf(stderr, "t=%d mode=%d mv=%d ph=%d i=%d sum=%ld pal0=%d\n", t, g.mode, g.mv_idx, g.in_ph, g.in_i, sm, g.fli.pal[3]); } } }
        else if (movie_test >= 0) { for (int i = 0; i < frames; i++) g.movie_update(g.fli.ms); }
        else for (int i = 0; i < frames; i++) {
            Input in[2];
            if (getenv("PG_ATKMASH")) { in[0].r = i >= 8; in[0].a = (i >= 8 && (i % 3 == 0)); if (i >= 8 && i < 40) std::fprintf(stderr, "M i=%d px=%d patk=%d\n", i, g.H[0].px, g.H[0].patk); } else if (getenv("PG_ATKTEST")) { int T0 = atoi(getenv("PG_ATKTEST")); in[0].a = (i == T0); in[0].r = i >= T0 + 1; if (i >= T0 - 1 && i < T0 + 12) { auto& h = g.H[0]; std::fprintf(stderr, "AT i=%d px=%d patk=%d pick=%d thr=%d down=%d spec=%d fin=%d grab=%d gp=%d sl=%d j=%d run=%d\n", i, h.px, h.patk, h.ppick, h.pthrow, h.pdown, h.pspec, h.pfin, h.pgrab, h.pgpunch, h.pslide, h.pjump, h.prun); } } else
            if (getenv("PG_STILL")) { if (getenv("PG_DIR")) { in[0].d = std::strcmp(getenv("PG_DIR"), "d") == 0 && i < atoi(getenv("PG_N")); in[0].u = std::strcmp(getenv("PG_DIR"), "u") == 0 && i < atoi(getenv("PG_N"));  in[0].l = std::strcmp(getenv("PG_DIR"), "l") == 0 && i < atoi(getenv("PG_N")); } } else if (!bot) in[0].r = true;
            else for (auto& h : g.H) if (h.active) in[h.idx] = bot_input(g, h);
            if (i >= 20 && getenv("PG_HX")) { int hx = atoi(getenv("PG_HX")); g.cam = hx - 100; g.H[0].px = hx; g.H[0].py = getenv("PG_HY") ? atoi(getenv("PG_HY")) : 140; g.H[0].active = true; if (i == 23) std::fprintf(stderr, "PX %d cam %d\n", g.H[0].px, g.cam); if (g.H[1].joined) g.H[1].px = hx + 60; }
            if (getenv("PG_IP")) { g.snap(g.prevv); } g.tick(in); if (getenv("PG_IP")) { g.snap(g.curv); g.draw_interp(0.5); } if (getenv("PG_OFF")) g.draw(); if (getenv("PG_DONE") && i == atoi(getenv("PG_DONE"))) g.ew.level_done = true; if (g.mode == 6) g.stage_update(100); if (g.mode == 8) g.win_update(20);
        }
        if (bot) for (auto& o : g.ew.g.obj) if (o.active) std::fprintf(stderr, "  obj type=%d st=%d x=%d y=%d hp=%d face=%d ctr17=%d\n", o.type, o.state, o.x, o.y, o.health, o.facing, reinterpret_cast<uint8_t*>(&o)[0x33]);
        if (bot) for (int i = 0; i < 7; i++) { auto& p = g.H[0].items.it[i]; if (p.state != 4) std::fprintf(stderr, "  item%d st=%d x=%d y=%d type=%d step=%d\n", i, p.state, p.x, p.y, p.type, p.arcStep); }
        if (bot) std::fprintf(stderr, "score=%d chg=%d hold=%d lvl=%d px=%d cam=%d bound=%d c66c=%d c66e=%d alive=%d php=%d done=%d\n", g.H[0].items.score, g.H[0].items.charges, g.H[0].items.holding, g.level_no, g.H[0].px, g.cam, g.ew.bound, g.ew.c66c, g.ew.c66e, g.ew.alive(), g.H[0].php, (int)g.ew.level_done);
        if (getenv("PG_LD")) { g.ew.level_done = true; for (int i = 0; i < 80; i++) { Input in2[2] = {}; g.tick(in2); if (i == 0 || i == 30 || i == 61 || i == 62 || i == 63) std::fprintf(stderr, "t=%d mode=%d lvl=%d stage_n=%d clear=%d song=%d\n", i, g.mode, g.level_no, g.stage_n, (int)g.clear_on, g.want_song); } } if (getenv("PG_CLEAR")) { g.clear_on = true; g.clear_ms = atoi(getenv("PG_CLEAR")); } if (getenv("PG_PANEL")) { g.H[0].pk_timer = 9; g.H[0].pk_idx = atoi(getenv("PG_PANEL")); } if (getenv("PG_GMT")) { g.H[0].items.charges = 4; g.H[0].items.score = 1234; g.H[0].power = 7; g.slot_write(1); g.H[0].items.charges = 0; g.H[0].items.score = 0; g.slots_read(); g.gm_load(1); for (int i = 0; i < 40; i++) { g.fade_update(100); g.stage_update(100); } std::fprintf(stderr, "LOAD mode=%d lvl=%d ch=%d sc=%d pw=%d\n", g.mode, g.level_no, g.H[0].items.charges, g.H[0].items.score, g.H[0].power); } if (getenv("PG_TM")) { g.enter_title_menu(); g.mode = atoi(getenv("PG_TM")); g.gm_palette(); g.slot_write(0); g.slots_read(); g.menu_phase = 5; if (getenv("PG_TF")) { g.menu_key(4); g.fade_update(250); } g.draw_interp(1.0); } else if (getenv("PG_GM")) { g.gm_open(); g.gm_sub = atoi(getenv("PG_GM")); g.gm_sel = 1; if (g.gm_sub == 1) g.slot_write(0); g.slots_read(); g.menu_phase = 9; g.draw_interp(1.0); } else { g.draw(); } if (getenv("PG_PAUSE")) g.draw_pause_label();
        static uint32_t rgba[SCREEN_W * SCREEN_H]; g.to_rgba(rgba);
        FILE* f = std::fopen(dump, "wb"); std::fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) { uint8_t c[3] = {(uint8_t)(rgba[i] >> 16), (uint8_t)(rgba[i] >> 8), (uint8_t)rgba[i]}; std::fwrite(c, 1, 3, f); }
        std::fclose(f); return 0;
    }

    if (SDL_Init(SDL_INIT_VIDEO | (audio ? SDL_INIT_AUDIO : 0)) != 0) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("Pee and Gity Special", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_W * 3, SCREEN_H * 3, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, SCREEN_W, SCREEN_H);
    SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
    SDL_AudioDeviceID dev = 0;
    if (audio) { g_sfx.enabled = g_sfx.load(); if (!g_sfx.enabled) std::fprintf(stderr, "sounds not found (assets/sounds)\n"); }
    if (audio && g_music.init(g.dir, 44100)) {
        { std::vector<std::string> mr = {"../assets/music/", "assets/music/"};   // ready-made songNN.ogg recordings (assets/music next to the exe)
          if (char* b = SDL_GetBasePath()) { mr.insert(mr.begin(), std::string(b) + "../assets/music/"); mr.insert(mr.begin(), std::string(b) + "assets/music/"); SDL_free(b); }
          g_music.setOggRoots(mr); }
        if (char* b = SDL_GetBasePath()) { g_lang_roots.insert(g_lang_roots.begin(), std::string(b) + "../assets/lang/"); g_lang_roots.insert(g_lang_roots.begin(), std::string(b) + "assets/lang/"); SDL_free(b); }
        SDL_AudioSpec want{}, have{}; want.freq = 44100; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = audio_cb;
        dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (dev) { g_music.play(g.mode == 2 ? level_song(level) : 3); SDL_PauseAudioDevice(dev, 0); }
    }
    int g_lp[2] = {0, 0}, g_rp[2] = {0, 0}; Uint32 last_dn[2][2] = {{0, 0}, {0, 0}}; bool force_tick = false;
    bool run = true; double acc = 0; Uint64 last = SDL_GetPerformanceCounter(); bool music_on = true;
    static uint32_t rgba[SCREEN_W * SCREEN_H];
    while (run) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = false;
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.keysym.sym;
                if (g.mode == 2) for (int q = 0; q < 2; q++) for (int d = 0; d < 2; d++) if (e.key.keysym.scancode == g_keys[q][d]) {
                    (d ? g_rp : g_lp)[q]++; const Uint32 now = SDL_GetTicks(); if (now - last_dn[q][d] <= 450) force_tick = true; last_dn[q][d] = now;
                }
                if (g.mode == 9) { if (k == SDLK_F11) SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); else g.credits_skip(); continue; }
                if (g.mode == 4) { if (k == SDLK_F11) SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); else g.movie_skip(); continue; }
                if (g.mode == 3 && g.kcap >= 0 && k != SDLK_ESCAPE) { g_keys[g.kplayer][g.kcap] = e.key.keysym.scancode; g.kcap = -1; keys_save(); continue; }
                if (g.mode != 2) {
                    int m = k == SDLK_LEFT ? 0 : k == SDLK_RIGHT ? 1 : k == SDLK_UP ? 2 : k == SDLK_DOWN ? 3 : (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_z || k == SDLK_SPACE) ? 4 : k == SDLK_ESCAPE ? 5 : -1;
                    if (m >= 0) g.menu_key(m);
                    if (k == SDLK_F11) SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                    continue;
                }
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (g.fade_ph == 0 && g.ovl == 0) set_pause(!g_paused); continue; }
                if (g_paused && k != SDLK_ESCAPE && k != SDLK_F11) continue;   // while paused, nothing except exit to the title and fullscreen
                if (k == SDLK_ESCAPE) { if (g.fade_ph == 0 && g.ovl == 0) g.gm_open(); else g.enter_title(); }
                else if (k == SDLK_F3) g.dbg = !g.dbg;
                else if (k >= SDLK_1 && k <= SDLK_7 && g_unlocked && g_jump) {   // level jump: unlocked by beating the game on Hard, can be turned off in OPTIONS
                    int n = k - SDLK_0;
                    if (g.load_level(n) && dev) { std::lock_guard<std::mutex> lk(g_mu); if (music_on) g_music.play(level_song(n)); }
                } else if (k == SDLK_t) { if (g.level_no == 1) g.t3463 = 1; else if (g.level_no == 7) g.c09f8 = 1; }   // debug: start a cutscene instead of a wave
                else if (k == SDLK_F2) { g.H[1].joined = !g.H[1].joined; g.H[1].active = g.H[1].joined; if (g.H[1].active) { g.H[1].reset(g.H[0].px - 40, g.H[0].py + 12); g.H[1].active = true; } }   // connect/disconnect player 2
                else if (k == SDLK_m && dev) {
                    std::lock_guard<std::mutex> lk(g_mu); music_on = !music_on;
                    if (music_on) g_music.play(level_song(g.level_no)); else g_music.stop();
                } else if (k == SDLK_F11) SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            }
        }
        if (g.want_quit) run = false;
        if (g.want_song != -2 && dev) { std::lock_guard<std::mutex> lk(g_mu); if (g.want_song < 0 || !music_on) g_music.stop(); else g_music.play(g.want_song); }
        g.want_song = -2;
        static const double SPD[4] = {1.25, 1.0, 0.8, 0.65};
        double tm = TICK_MS * SPD[g.speed];
        g.menu_phase = (int)(SDL_GetTicks() * 16 / 1000);
        Uint64 now = SDL_GetPerformanceCounter(); double dtms = (now - last) * 1000.0 / SDL_GetPerformanceFrequency(); acc += dtms; last = now;
        if (g.mode == 7) acc = 0;
        if (g.mode == 2 && g_paused) acc = 0;   // pause: the game doesn't run
        else if (g_paused) set_pause(false);
        if (g.mode == 4) { g.movie_update(std::min(dtms, 200.0)); acc = 0; }
        if (g.mode == 9) { g.credits_update(std::min(dtms, 100.0)); acc = 0; }
        if (!g_paused) { g.fade_update(std::min(dtms, 100.0)); g.stage_update(std::min(dtms, 100.0)); g.win_update(std::min(dtms, 100.0)); }
        if (acc > 500) acc = 500;
        const Uint8* ks = SDL_GetKeyboardState(nullptr);
        if (force_tick) { force_tick = false; if (!g_paused && g.mode == 2) acc = std::max(acc, tm); }   // second quick press of a direction: tick immediately, running starts without waiting for a step
        while (acc >= tm) { acc -= tm; { Input in[2]; in[0] = {(bool)ks[g_keys[0][0]], (bool)ks[g_keys[0][1]], (bool)ks[g_keys[0][2]], (bool)ks[g_keys[0][3]], (bool)(ks[g_keys[0][4]] || (g_keys[0][4] == SDL_SCANCODE_Z && ks[SDL_SCANCODE_SPACE])), (bool)ks[g_keys[0][5]], (bool)ks[g_keys[0][6]]};
            in[1] = {(bool)ks[g_keys[1][0]], (bool)ks[g_keys[1][1]], (bool)ks[g_keys[1][2]], (bool)ks[g_keys[1][3]], (bool)ks[g_keys[1][4]], (bool)ks[g_keys[1][5]], (bool)ks[g_keys[1][6]]};   // player 2 (keys are my own, not from the original)
            for (int q = 0; q < 2; q++) { in[q].lp = g_lp[q]; in[q].rp = g_rp[q]; g_lp[q] = g_rp[q] = 0; }
            g.snap(g.prevv); g.tick(in); g.snap(g.curv); } }
        g.draw_interp(std::min(1.0, acc / tm)); if (g_paused && g.mode == 2) g.draw_pause_label(); g.to_rgba(rgba);
        SDL_UpdateTexture(tex, nullptr, rgba, SCREEN_W * 4);
        SDL_RenderClear(ren); SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_RenderPresent(ren);
    }
    if (dev) SDL_CloseAudioDevice(dev);
    SDL_Quit(); return 0;
}
