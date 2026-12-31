// music_render: offline render of a song by the port's player into raw s16 stereo 44100 Hz.
// Usage: music_render <game folder> <song> <seconds> <output.raw>   (voice mask: PG_SOLO)
#include "pg_music_player.h"
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc < 5) { std::fprintf(stderr, "music_render <game folder> <song> <seconds> <output.raw>\n"); return 1; }
    pg::MusicPlayer mp; if (!mp.init(argv[1], 44100)) { std::fprintf(stderr, "init failed\n"); return 2; }
    if (const char* od = std::getenv("PG_OGGDIR")) mp.setOggRoots({od});
    if (!mp.play(std::atoi(argv[2]))) return 3;
    int frames = (int)(std::atof(argv[3]) * 44100); std::vector<int16_t> buf(2 * (size_t)frames);
    mp.render(buf.data(), frames);
    FILE* f = std::fopen(argv[4], "wb"); std::fwrite(buf.data(), 2, buf.size(), f); std::fclose(f);
    return 0;
}
