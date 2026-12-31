#include "pg_data.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;
namespace pg {

static std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }

std::string find_file(const std::string& dir, const std::string& name) {
    std::error_code ec;
    fs::path direct = fs::path(dir) / name;
    if (fs::exists(direct, ec)) return direct.string();
    std::string want = lower(name);
    for (auto& e : fs::directory_iterator(dir, ec))
        if (lower(e.path().filename().string()) == want) return e.path().string();
    return "";
}

bool read_file(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = std::fopen(path.c_str(), "rb"); if (!f) return false;
    std::fseek(f, 0, SEEK_END); long n = std::ftell(f); std::fseek(f, 0, SEEK_SET);
    out.resize(n); size_t got = n ? std::fread(out.data(), 1, n, f) : 0;
    std::fclose(f); return got == (size_t)n;
}

bool Archive::load(const std::string& dir, const std::string& base) {
    std::string d = find_file(dir, base + ".DAT"), i = find_file(dir, base + ".IND");
    std::vector<uint8_t> ind;
    if (d.empty() || i.empty() || !read_file(d, data) || !read_file(i, ind)) return false;
    offs.clear();
    for (size_t k = 0; k + 4 <= ind.size(); k += 4)
        offs.push_back(ind[k] | (ind[k + 1] << 8) | (ind[k + 2] << 16) | ((uint32_t)ind[k + 3] << 24));
    return !offs.empty();
}

bool load_sprite_set(const Archive& fx4, int index, SpriteSet& out) {
    if (index < 0 || (size_t)index >= fx4.count()) return false;
    // FX4: records are preceded by a text banner ending with byte 0x1A; offsets are counted from the byte after it
    size_t hdr = 0; while (hdr < fx4.data.size() && fx4.data[hdr] != 0x1A) hdr++;
    hdr++;
    const uint8_t* d = fx4.data.data(); size_t N = fx4.data.size();
    size_t p = hdr + fx4.offs[index];
    if (p + 2 > N) return false;
    int cnt = (d[p] | (d[p + 1] << 8)) + 1; p += 2;
    out.s.clear();
    for (int k = 0; k < cnt; k++) {
        if (p + 4 > N) return false;
        Sprite sp; sp.w = d[p]; sp.h = d[p + 1]; size_t ln = (d[p + 2] << 8) | d[p + 3]; p += 4;
        size_t end = p + ln; if (end > N) return false;
        sp.px.assign((size_t)sp.w * sp.h, 0); sp.mask.assign((size_t)sp.w * sp.h, 0);
        size_t q = p;
        for (int y = 0; y < sp.h; y++) {
            int x = 0;
            while (q < end && d[q] != 0xFF) {
                x += d[q]; int n = d[q + 1];
                for (int i = 0; i < n && q + 2 + i < end; i++)
                    if (x + i < sp.w) { sp.px[y * sp.w + x + i] = d[q + 2 + i]; sp.mask[y * sp.w + x + i] = 1; }
                x += n; q += 2 + n;
            }
            q++;
        }
        out.s.push_back(std::move(sp)); p = end;
    }
    return true;
}

bool load_palette(const std::string& dir, int index, uint8_t rgb[768]) {
    std::vector<uint8_t> b;
    if (!read_file(find_file(dir, "PEE.HSV"), b) || b.size() < (size_t)(index + 1) * 768) return false;
    for (int i = 0; i < 768; i++) rgb[i] = (uint8_t)(b[index * 768 + i] * 255 / 63);
    return true;
}

void blit(uint8_t* fb, int fbw, int fbh, const Sprite& s, int x, int y, bool flip) {
    for (int j = 0; j < s.h; j++) {
        int yy = y + j; if (yy < 0 || yy >= fbh) continue;
        for (int i = 0; i < s.w; i++) {
            int xx = x + i; if (xx < 0 || xx >= fbw) continue;
            int sx = flip ? s.w - 1 - i : i;
            if (s.mask[j * s.w + sx]) fb[yy * fbw + xx] = s.px[j * s.w + sx];
        }
    }
}

}
