// pg_music_player.h: P&G Special music player (FSM.DAT + P&G-SPE.FS2) on the Nuked OPL3 emulator.
// Port of the AdLib driver (393D:xxxx, 392C:0006) and player (3542:xxxx); reference algorithm: tools/fsm2wav.py.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <map>
extern "C" {
#include "opl3.h"
}

namespace pg {

struct OplInstrument { uint8_t op[2][13]; uint8_t wave[2]; };

class MusicPlayer {
public:
    // dir: game folder. Reads FSM.IND, FSM.DAT, P&G-SPE.FS2 (file name case does not matter only on Windows).
    bool init(const std::string& dir, int sample_rate);
    bool play(int song);                        // 0..15, looped
    // Ready-made recordings: if one of the folders contains songNN.ogg (NN = song number, 00..15), it plays instead of OPL emulation.
    // Files are fully decoded at call time (44.1 kHz, stereo, looped over the full length). Call after init, before audio starts.
    void setOggRoots(const std::vector<std::string>& roots);
    void stop();
    bool playing() const { return playing_; }
    // Writes frames int16 stereo pairs. If not playing, writes silence.
    void render(int16_t* out, int frames);
    int  song() const { return song_; }
    // Output gain: the 99.99% peak of each song (measured with Nuked OPL3, 60 s) is brought to 0.9 of full scale, no more than x2.5
    double gain() const {
        if (ogg_cur_) return 1.0;               // recordings are already volume-normalized
        static const int P[16] = {23433, 20490, 21051, 25142, 15570, 21852, 19703, 25016, 22729, 19503, 18401, 17374, 22058, 19902, 13106, 5188};
        if (song_ < 0 || song_ > 15) return 1.0;
        double g = 29500.0 / P[song_]; return g > 2.5 ? 2.5 : g;
    }

private:
    // --- OPL driver ---
    void w(int reg, int v);
    void opRefresh(int op); void opVolume(int op);
    void setInst(int v, const OplInstrument& in);
    void setVol(int v, int x);
    void freq(int v); void bendSet(int v, int x);
    void keyOn(int v, int note); void keyOff(int v);
    void bd();
    void resetChip(bool rhythm);
    int  chanOf(int op) const;
    // --- player ---
    void step();                                // one event
    bool readIndex(const std::string& dir);

    opl3_chip chip_{};
    int rate_ = 49716;
    double phase_ = 0;                          // fraction of an input sample at 49716 Hz
    int16_t lastL_ = 0, lastR_ = 0, curL_ = 0, curR_ = 0;
    float hl_[32] = {}, hr_[32] = {};           // chip output history (hl_[0] is the newest) for sinc resampling
    std::vector<std::vector<uint8_t>> songs_;
    std::map<std::string, OplInstrument> bank_;
    std::map<int, std::vector<int16_t>> ogg_;   // decoded recordings (stereo, rate_)
    const std::vector<int16_t>* ogg_cur_ = nullptr; size_t ogg_pos_ = 0; bool ogg_loop_ = true;   // recordings shorter than 10 s (logo) play once
    // song state
    bool playing_ = false; int song_ = -1;
    std::vector<uint8_t> stream_; size_t pos_ = 0; uint8_t status_ = 0;
    std::vector<std::string> names_; int base_ = 120; double tickHz_ = 0; double wait_ = 0; // wait_ in OPL samples
    bool rhythm_ = true; int nvoice_ = 11;
    int chvel_[16]; int instMap_[256];
    // driver state
    uint8_t slot_[18][14]; int vol_[11]; int note_[11]; int bend_[11]; int keyon_[11]; int b0_[11]; int perc_ = 0;
};

// Level -> song (1054:04C7)
inline int level_song(int level) { static const int t[8] = {-1, 6, 14, 12, 10, 11, 9, 4}; return (level >= 1 && level <= 7) ? t[level] : -1; }

}
