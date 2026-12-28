#pragma once
#include <stdint.h>
#include "chibi_px.hpp"

// Hào quang ba lớp của chế độ trưng bày, không phụ thuộc hoạt hình nhân vật:
//   GROUND : bệ năng lượng tròn dưới chân (vòng đồng tâm, ký hiệu cung, vạch toả, chữ rune, sóng lan, hạt bay lên)
//   BACK   : quầng sáng lớn sau lưng (quầng mờ, vòng xoay, tia toả, hạt chạy trên quỹ đạo)
//   BODY   : viền sáng mềm quanh dáng người, dòng năng lượng chạy từ chân lên đầu, hạt nhỏ quanh thân
// Mọi thứ vẽ cộng sáng; riêng quầng mờ sau lưng ghi thẳng lên nền đen nên phải vẽ đầu tiên.
namespace chibi {

struct AuraStyle {
  uint8_t c1[3], c2[3];     // màu chính, màu nhấn
  float intensity;          // độ sáng riêng của cung (nhân với cfg::GLOW)
  float speed;              // hệ số tốc độ xoay
  float density;            // hệ số mật độ hạt
  float glowR;              // bán kính quầng sáng sau lưng (điểm ảnh)
};
extern const AuraStyle AURA[12];

// Vị trí nhân vật trên màn hình để hào quang bám theo
struct AuraPose {
  float cx, feetY;          // trục giữa và mặt bệ dưới chân (cố định)
  float ax, ay, scale;      // điểm đặt chân thật của sprite (đã nhún, lơ lửng) và tỉ lệ vẽ
};

class Aura {
public:
  // Gọi khi đổi nhân vật: dựng bản đồ viền sáng từ dáng nhân vật và tìm ký hiệu cung trong dải tên
  void setBody(bool on) { body_ = on; }      // lớp quanh thân dựa vào dáng ảnh tĩnh: tắt khi nhân vật phát đoạn hoạt hình
  void prepare(int sign, const uint16_t* chr, int cw, int ch, const uint16_t* title, int tw, int th);
  void update(float dt, const AuraPose& p);
  // Mọi thứ nằm sau nhân vật, trừ viền sáng. part = -1: tất cả; 2: chỉ quầng mờ (phải xong trước);
  // 0: các vòng sau lưng; 1: bệ dưới chân - hai phần này chạy song song trên hai nhân được
  void drawBack(uint16_t* fb, const AuraPose& p, float t, float vis, int part = -1) const;
  void glowRows(uint16_t* fb, const AuraPose& p, float t, float vis, int part) const;   // viền sáng quanh dáng người (part: -1 cả, 0/1 hàng chẵn/lẻ)
  void drawFront(uint16_t* fb, const AuraPose& p, float t, float vis) const;    // phần vắt qua trước nhân vật

private:
  bool body_ = true;
  struct P { float x, y, vx, vy, life, inv, ph; uint8_t kind, c2; };
  struct Spark { float x, y, life, inv; uint8_t size; };
  static constexpr int NP = 56, NS = 10;
  void glyph(const Canvas& cv, float x, float y, float k) const;
  float rnd();

  int sign_ = 0, cw_ = 0, ch_ = 0, tw_ = 0;
  const uint16_t* title_ = nullptr;
  int ga_ = 0, gb_ = 0, th_ = 0;         // cột đầu / cuối của ký hiệu cung trong dải tên
  P     p_[NP] = {};
  Spark s_[NS] = {};
  float accG_ = 0, accB_ = 0, nextS_ = 0;
  uint32_t seed_ = 0xC0FFEEu;
};

} // namespace chibi
