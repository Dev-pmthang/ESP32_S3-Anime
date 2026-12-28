#include "chibi_clip.hpp"
#include <string.h>
#include "board_config.h"
#include "chibi_px.hpp"

namespace chibi {
namespace {
inline uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
inline uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
} // namespace

bool Clip::open(const uint8_t* d) {
  n_ = 0;
  if (!d || memcmp(d, "CLP1", 4) != 0) return false;
  d_ = d; w_ = rd16(d + 4); h_ = rd16(d + 6); fps_ = rd16(d + 10);
  if (w_ <= 0 || h_ <= 0 || fps_ <= 0) return false;
  n_ = rd16(d + 8);
  return n_ > 0;
}

void Clip::draw(uint16_t* fb, int f, int x0, int y0, int k) const {
  if (n_ <= 0 || k <= 0) return;
  const uint8_t* p = d_ + rd32(d_ + 16 + 4 * (f % n_));
  for (int y = 0; y < h_; ++y) {
    int spans = rd16(p); p += 2;
    int py = y0 + y;
    for (int s = 0; s < spans; ++s) {
      int x = rd16(p) + x0, len = rd16(p + 2);
      const uint8_t* px = p + 4;
      p = px + 2 * len;
      if (py < 0 || py >= H) continue;
      int skip = x < 0 ? -x : 0;
      if (x + len > W) len = W - x;
      if (len <= skip) continue;
      uint16_t* dst = fb + py * W + x + skip;
      px += 2 * skip; len -= skip;
      if (k >= 32) memcpy(dst, px, 2 * len);                    // điểm ảnh đã ở thứ tự byte của màn hình
      else
        for (int i = 0; i < len; ++i) {
          uint16_t v = (uint16_t)((px[2 * i] << 8) | px[2 * i + 1]);
          dst[i] = bswap(pack(((expand(v) * k) >> 5) & MASK));
        }
    }
  }
}

} // namespace chibi
