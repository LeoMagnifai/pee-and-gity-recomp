#include "pg_music_player.h"
#include "../src/pg_music.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

extern "C" int stb_vorbis_decode_filename(const char* filename, int* channels, int* sample_rate, short** output);

namespace pg {

static bool readAll(const std::string& p, std::vector<uint8_t>& out) {
    FILE* f = std::fopen(p.c_str(), "rb"); if (!f) return false;
    std::fseek(f, 0, SEEK_END); long n = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    out.resize(n); size_t got = n ? std::fread(out.data(), 1, n, f) : 0; std::fclose(f);
    return got == (size_t)n;
}
static uint16_t u16(const uint8_t* p) { return p[0] | (p[1] << 8); }
static uint32_t u32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }

bool MusicPlayer::init(const std::string& dir, int sample_rate) {
    rate_ = sample_rate;
    std::vector<uint8_t> ind, dat, bnk;
    if (!readAll(dir + "/FSM.IND", ind) || !readAll(dir + "/FSM.DAT", dat)) return false;
    size_t n = ind.size() / 4;
    for (size_t i = 0; i < n; i++) {
        uint32_t a = u32(&ind[i * 4]); uint32_t b = (i + 1 < n) ? u32(&ind[(i + 1) * 4]) : (uint32_t)dat.size();
        if (a > dat.size() || b > dat.size() || b < a) return false;
        songs_.emplace_back(dat.begin() + a, dat.begin() + b);
    }
    if (!readAll(dir + "/P&G-SPE.FS2", bnk) || bnk.size() < 28 || std::memcmp(&bnk[2], "ADLIB-", 6) != 0) return false;
    uint16_t used = u16(&bnk[8]); uint32_t nameOff = u32(&bnk[12]), dataOff = u32(&bnk[16]);
    for (int i = 0; i < used; i++) {
        const uint8_t* e = &bnk[nameOff + 12 * i]; int idx = u16(e);
        char nm[10] = {0}; std::memcpy(nm, e + 3, 9);
        const uint8_t* r = &bnk[dataOff + idx * 30];
        OplInstrument in; std::memcpy(in.op[0], r + 2, 13); std::memcpy(in.op[1], r + 15, 13); in.wave[0] = r[28]; in.wave[1] = r[29];
        bank_[lower(nm)] = in;
    }
    OPL3_Reset(&chip_, 49716);
    return true;
}

void MusicPlayer::w(int reg, int v) { OPL3_WriteReg(&chip_, (uint16_t)reg, (uint8_t)v); }
void MusicPlayer::bd() { w(0xBD, (rhythm_ ? 0x20 : 0) | perc_); }
int MusicPlayer::chanOf(int op) const { return rhythm_ ? OPL_CHAN_RHY[op] : OPL_CHAN_MEL[op]; }

void MusicPlayer::opVolume(int op) {            // 393D:05FF
    const uint8_t* p = slot_[op]; int ch = chanOf(op);
    int u = 0x3f - (p[8] & 0x3f);
    if (OPL_ISCAR[op] || p[12] == 0 || (rhythm_ && ch >= 7)) u = (u * vol_[ch] + 0x40) >> 7;
    w(OPL_OPREG[op] + 0x40, (0x3f - u) | (p[0] << 6));
}
void MusicPlayer::opRefresh(int op) {           // 393D:05BB
    const uint8_t* p = slot_[op]; int r = OPL_OPREG[op];
    bd(); w(8, 0); opVolume(op);
    if (!OPL_ISCAR[op]) w(OPL_CHAN_MEL[op] + 0xC0, (p[2] << 1) | (p[12] == 0 ? 1 : 0));
    w(r + 0x60, (p[3] << 4) | (p[6] & 15));
    w(r + 0x80, (p[4] << 4) | (p[7] & 15));
    w(r + 0x20, (p[9] ? 0x80 : 0) + (p[10] ? 0x40 : 0) + (p[5] ? 0x20 : 0) + (p[11] ? 0x10 : 0) + (p[1] & 15));
    w(r + 0xE0, p[13] & 3);
}
void MusicPlayer::setInst(int v, const OplInstrument& in) {     // 393D:017C
    if (v >= nvoice_) return;
    const uint8_t* pair = (rhythm_ ? OPL_SLOT_RHY : OPL_SLOT_MEL) + v * 2;
    for (int k = 0; k < 2; k++) {
        int op = pair[k]; if (op == 255) continue;
        std::memcpy(slot_[op], in.op[k], 13); slot_[op][13] = in.wave[k] & 3;
        opRefresh(op);
    }
}
void MusicPlayer::setVol(int v, int x) {        // 393D:0228
    if (v >= nvoice_) return;
    if (song_ == 10 && (v == 2 || v == 3) && x < 115) x = 115;   // music-v5: for the clarinets of song 10 (level 4), volume events 88/63 caused 15-24 dB dropouts (the part got lost in the mix); a lower bound of 115 (about -3 dB) keeps all notes audible
    vol_[v] = std::min(x, 0x7f);
    const uint8_t* pair = (rhythm_ ? OPL_SLOT_RHY : OPL_SLOT_MEL) + v * 2;
    for (int k = 0; k < 2; k++) if (pair[k] != 255) opVolume(pair[k]);
}
void MusicPlayer::freq(int v) {                 // 393D:08DD + 392C:0006
    int n = note_[v], b = bend_[v];
    int x = (b != 0x2000) ? (((b - 0x2000) >> 5) * 1 + (n << 8)) : (n << 8);
    int i = std::max(0, std::min(0x5ff, (x + 8) >> 4));
    int fn = OPL_FNUM[OPL_ROW[i >> 4]][i & 15];
    int oc = OPL_OCT[i >> 4] - 1;
    if (fn < 0) oc += 1;
    if (oc < 0) { oc += 1; fn >>= 1; }
    w(0xA0 + v, fn & 0xff);
    b0_[v] = ((fn >> 8) & 3) + oc * 4 + keyon_[v];
    w(0xB0 + v, b0_[v]);
}
void MusicPlayer::bendSet(int v, int x) {       // 393D:029D
    if ((!rhythm_ && v < 9) || v < 7) { bend_[v] = std::min(x, 0x3fff); freq(v); }
}
void MusicPlayer::keyOn(int v, int n) {         // 393D:02D8
    n = std::max(0, n - 12);
    if ((!rhythm_ && v < 9) || v < 6) { note_[v] = n; keyon_[v] = 0x20; freq(v); }
    else if (rhythm_ && v < 11) {
        if (v == 6) { note_[6] = n; freq(6); }
        else if (v == 8 && note_[8] != n) { note_[8] = n; note_[7] = n + 7; freq(8); freq(7); }
        perc_ |= OPL_RHYBIT[v]; bd();
    }
}
void MusicPlayer::keyOff(int v) {               // 393D:037C
    if ((!rhythm_ && v < 9) || v < 6) { keyon_[v] = 0; b0_[v] &= 0xdf; w(0xB0 + v, b0_[v]); }
    else if (rhythm_ && v < 11) { perc_ &= ~OPL_RHYBIT[v]; bd(); }
}

void MusicPlayer::resetChip(bool rhythm) {
    OPL3_Reset(&chip_, 49716);
    rhythm_ = rhythm; nvoice_ = rhythm ? 11 : 9; perc_ = 0;
    std::memset(slot_, 0, sizeof slot_);
    for (int i = 0; i < 11; i++) { vol_[i] = 0x7f; note_[i] = 0; bend_[i] = 0x2000; keyon_[i] = 0; b0_[i] = 0; }
    w(1, 0x20);
    for (int op = 0; op < 18; op++) opRefresh(op);
    bd();
    if (rhythm) { note_[8] = 0x18; freq(8); note_[7] = 0x1f; freq(7); }
}

void MusicPlayer::setOggRoots(const std::vector<std::string>& roots) {
    ogg_.clear(); ogg_cur_ = nullptr;
    for (int n = 0; n < 17; n++) {   // 16 - "Stage Clear" music (recording only, not in the original)
        char nm[32]; std::snprintf(nm, sizeof nm, "song%02d.ogg", n);
        for (const std::string& r : roots) {
            int ch = 0, sr = 0; short* pcm = nullptr;
            int frames = stb_vorbis_decode_filename((r + nm).c_str(), &ch, &sr, &pcm);
            if (frames <= 0 || !pcm || ch < 1 || ch > 2 || sr <= 0) { if (pcm) std::free(pcm); continue; }
            std::vector<int16_t> st; int outFrames = (int)((double)frames * rate_ / sr);
            st.resize((size_t)outFrames * 2);
            for (int i = 0; i < outFrames; i++) {                       // linear resampling if the file's rate does not match (usually 1:1)
                double p = (double)i * sr / rate_; int i0 = (int)p; double f = p - i0; int i1 = std::min(i0 + 1, frames - 1);
                for (int k = 0; k < 2; k++) {
                    int c = ch == 1 ? 0 : k;
                    double a = pcm[i0 * ch + c], b = pcm[i1 * ch + c];
                    st[(size_t)i * 2 + k] = (int16_t)(a + (b - a) * f);
                }
            }
            std::free(pcm); ogg_[n] = std::move(st); break;
        }
    }
}

bool MusicPlayer::play(int song) {
    { auto it = ogg_.find(song); if (it != ogg_.end()) { ogg_cur_ = &it->second; ogg_pos_ = 0; ogg_loop_ = it->second.size() / 2 >= (size_t)rate_ * 10; song_ = song; playing_ = true; return true; } }
    ogg_cur_ = nullptr;
    if (song < 0 || song >= 16 || song >= (int)songs_.size()) return false;
    const std::vector<uint8_t>& r = songs_[song];
    if (r.size() < 0x50) return false;
    uint32_t size = u32(&r[0x2a]);
    if (0x47 + (size_t)size + 3 > r.size()) return false;
    bool rhythm = (r[0x3a] != 0);
    base_ = u16(&r[0x3c]);
    stream_.assign(r.begin() + 0x47, r.begin() + 0x47 + size);
    int cnt = u16(&r[0x47 + size + 1]); size_t p = 0x47 + size + 3;
    names_.clear();
    for (int i = 0; i < cnt && p + 9 <= r.size(); i++, p += 9) {
        char nm[10] = {0}; std::memcpy(nm, &r[p], 9); names_.push_back(lower(nm));
    }
    resetChip(rhythm);
    for (int i = 0; i < 256; i++) instMap_[i] = -1;
    for (int i = 0; i < 16; i++) chvel_[i] = -1;
    pos_ = 0; status_ = 0; tickHz_ = 0; wait_ = 0; phase_ = 0;
    song_ = song; playing_ = true;
    step();
    return true;
}
void MusicPlayer::stop() { playing_ = false; for (int i = 0; i < 11; i++) if (rhythm_ || i < 9) keyOff(i); }

void MusicPlayer::step() {
    // one event and delta (3542:0A29)
    if (stream_.empty()) { playing_ = false; return; }
    auto rd = [&](size_t i) -> int { return i < stream_.size() ? stream_[i] : 0xFC; };
    if (rd(pos_) >= 0x80) { status_ = (uint8_t)rd(pos_); pos_++; }
    int k = status_ & 0xF0, ch = status_ & 15;
    if (k == 0xC0) {
        int idx = rd(pos_); pos_++;
        if (idx < (int)names_.size()) { auto it = bank_.find(names_[idx]); if (it != bank_.end()) setInst(ch, it->second); }
    } else if (k == 0x80 || k == 0x90) {
        int note = rd(pos_), vel = rd(pos_ + 1); pos_ += 2;
        static int solo = getenv("PG_SOLO") ? atoi(getenv("PG_SOLO")) : -1;
        if (ch < 11 && (solo < 0 || (solo >> ch & 1))) {
            keyOff(ch);
#ifndef PG_NO_RETRIG
            { int16_t t[2]; OPL3_Generate(&chip_, t); }   // Nuked OPL3 sees note release only on a chip clock tick; without it a repeated note does not restart the envelope (on real hardware, clock ticks pass between register writes)
#endif
            if (k == 0x80 || vel != 0) {
                if (chvel_[ch & 15] != vel) { chvel_[ch & 15] = vel; setVol(ch, vel); }
                keyOn(ch, note);
            }
        }
    } else if (k == 0xA0) { int v = rd(pos_); pos_++; if (ch < 11) setVol(ch, v); }
    else if (k == 0xE0) { int lo = rd(pos_), hi = rd(pos_ + 1); pos_ += 2; if (ch < 11) bendSet(ch, ((hi << 8) + lo) >> 1); }
    else if (k == 0xF0) { int b2 = rd(pos_ + 2), b3 = rd(pos_ + 3); pos_ += 5; tickHz_ = 4.0 * base_ * (b2 + b3 / 128.0); }
    int d;
    do {
        d = rd(pos_); pos_++;
        if (rd(pos_) == 0xFC) pos_ = 0;
    } while (d == 0xF8);
    if (tickHz_ <= 0) tickHz_ = 4.0 * base_;
    wait_ += d * (49716.0 / tickHz_);
}

void MusicPlayer::render(int16_t* out, int frames) {
    if (ogg_cur_) {                               // ready-made recording: read with looping
        const std::vector<int16_t>& d = *ogg_cur_; size_t total = d.size() / 2;
        for (int i = 0; i < frames; i++) {
            if (!playing_ || total == 0) { out[2 * i] = out[2 * i + 1] = 0; continue; }
            out[2 * i] = d[ogg_pos_ * 2]; out[2 * i + 1] = d[ogg_pos_ * 2 + 1];
            if (++ogg_pos_ >= total) { if (ogg_loop_) ogg_pos_ = 0; else playing_ = false; }
        }
        return;
    }
    // 49716 Hz -> rate_: windowed sinc (Lanczos, 24 taps) instead of linear interpolation, which produced hissing (aliasing)
    const double inc = 49716.0 / rate_;           // OPL input samples per output sample
    const double fc = std::min(0.45, 0.46 * rate_ / 49716.0);   // cutoff frequency in cycles per input sample
    const int N = 12;
    for (int i = 0; i < frames; i++) {
        if (!playing_) { out[2 * i] = out[2 * i + 1] = 0; continue; }
        phase_ += inc;
        while (phase_ >= 1.0) {
            phase_ -= 1.0;
            int16_t s[2]; OPL3_Generate(&chip_, s);
            for (int j = 31; j > 0; j--) { hl_[j] = hl_[j - 1]; hr_[j] = hr_[j - 1]; }
            hl_[0] = s[0]; hr_[0] = s[1];
            wait_ -= 1.0;
            while (wait_ <= 0 && playing_) step();
        }
        const double f = phase_; double l = 0, r = 0, ws = 0;
        for (int j = 0; j < 2 * N; j++) {
            double t = f - 1 + j;                 // distance from the output point to sample j (sample j is at moment -j)
            double x = 2 * fc * t, sc = std::fabs(x) < 1e-9 ? 1.0 : std::sin(M_PI * x) / (M_PI * x);
            double lz = std::fabs(t) < N ? (std::fabs(t) < 1e-9 ? 1.0 : std::sin(M_PI * t / N) / (M_PI * t / N)) : 0.0;
            double k = 2 * fc * sc * lz; l += k * hl_[j]; r += k * hr_[j]; ws += k;
        }
        if (ws > 0.1) { l /= ws; r /= ws; }
        out[2 * i]     = (int16_t)std::max(-32768.0, std::min(32767.0, l));
        out[2 * i + 1] = (int16_t)std::max(-32768.0, std::min(32767.0, r));
    }
}

}
