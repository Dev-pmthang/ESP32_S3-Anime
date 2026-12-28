#pragma once
#include <stdint.h>
#include "board_config.h"
#include "chibi_anim.hpp"
#include "chibi_aura.hpp"
#include "chibi_clip.hpp"
#include "chibi_fx.hpp"
#include "chibi_px.hpp"
#include "chibi_show.hpp"
#include "gfx.h"

// Cảnh nhân vật chibi 12 cung hoàng đạo kiểu game nhập vai 2D: nhân vật tự thở, đi lại, nhảy, biểu cảm,
// tấn công và tung chiêu nguyên tố của cung. Chuyển động là thủ tục (biến dạng một ảnh tĩnh), không có khung vẽ tay.
//   chibi_anim : bộ điều khiển trạng thái + tư thế      chibi_fx : hệ hạt + hình học chiêu
//   chibi      : sprite, điều khiển nhân vật, nút bấm, giao diện
// Ảnh nằm trong chibi_art.bin (cắt từ assets/zodiac_chibi_sheet.png bằng tools/make_chibi_art.py), đọc thẳng từ flash.
namespace chibi {

constexpr int N_SIGN = 12;
constexpr int NF = 6;                    // số khuôn mặt biểu cảm mỗi cung
constexpr int CW = 160, CH = 200;        // nhân vật toàn thân
constexpr int TW = 104, TH = 26;         // ký hiệu + tên cung
constexpr int FW = 76, FH = 80;          // khuôn mặt
constexpr int SIGN_PX = CW * CH + TW * TH + NF * FW * FH;   // số điểm ảnh RGB565 của một cung

class Chibi {
public:
  explicit Chibi(Gfx& g) : g_(g) {}
  void begin(const uint8_t* art);        // art: N_SIGN * SIGN_PX * 2 byte
  void update(float dt);
  // Vẽ cả khung (tham số rs giữ lại cho tương thích với dự án gốc: rs = 0 không làm gì)
  void draw(int rs = -1);
  // Chế độ trưng bày (mặc định): nhấn = nhân vật kế. Chế độ nhập vai: 1 lần phản ứng, 2 lần chiêu, 3 lần nhân vật kế
  void poke();
  // Tuỳ chọn: hàm chạy job(ctx, 0) trên nhân CPU khác và job(ctx, 1) tại chỗ rồi chờ cả hai xong;
  // có thì sprite được vẽ song song theo hàng chẵn / lẻ
  typedef void (*ParFn)(void (*job)(void*, int), void* ctx);
  void setParallel(ParFn f) { par_ = f; }
  bool setClip(int sign, const uint8_t* data) { return sign >= 0 && sign < N_SIGN && clip_[sign].open(data); }
  void toggleMode();                     // đổi giữa trưng bày và nhập vai
  bool showMode() const { return show_; }

  // dùng cho thử nghiệm trên máy tính
  void force(int sign, State s);
  int sign() const { return sign_; }
  State state() const { return anim_.state(); }
  int particles() const { return fx_.count(); }

private:
  const uint16_t* chr(int s) const { return art_ + s * SIGN_PX; }
  const uint16_t* title(int s) const { return chr(s) + CW * CH; }
  const uint16_t* face(int s, int e) const { return title(s) + TW * TH + e * FW * FH; }
  void blit(const uint16_t* src, int w, int h, int x0, int y0, int k);
  void blitMix(const uint16_t* a, const uint16_t* b, int w, int h, int x0, int y0, int mix, int k);
  void sprite(const uint16_t* src, int w, int h, float ax, float ay, float sx, float sy, float sh, bool flip,
              int k, uint32_t tint, bool additive, const Warp* wp = nullptr);
  void spriteRows(const uint16_t* src, int w, int h, float ax, float ay, float sx, float sy, float sh, bool flip,
                  int k, uint32_t tint, bool additive, const Warp* wp, int part);
  ParFn par_ = nullptr;
  Clip clip_[N_SIGN];                    // đoạn hoạt hình của từng cung (nếu có) thay cho ảnh tĩnh ở chế độ trưng bày
  float clipT_ = 0;
  void scanExtents(const uint16_t* src);
  const uint16_t* extSrc_ = nullptr;     // sprite đã quét mép trái / phải từng hàng
  uint8_t ext_[CH][2];
  void updateShow(float dt);
  void drawShow();
  void start(int action);                // action: State hoặc ACT_NEXT
  void brain();                          // nhân vật tự chọn việc để làm khi rảnh
  void setFace(State s);
  void hud();

  Gfx&            g_;
  uint16_t*       fb_ = nullptr;
  const uint16_t* art_ = nullptr;
  Animator        anim_;
  Fx              fx_;
  Aura            aura_;
  int             auraSign_ = -1;
  bool            show_ = true;
  float           blinkT_ = 2.0f, blink_ = 0, arrowT_ = 1.0f;
  int             blinkLeft_ = 0;
  float t_ = 0;
  int   sign_ = 0;
  float x_ = 120, tx_ = 120, dir_ = 1;   // vị trí chân, đích đang đi tới, hướng nhìn (+1 = như ảnh gốc)
  float idleT_ = 1.5f, shake_ = 0, stay_ = 0, sinceInput_ = 99;
  int   pend_ = -1, clicks_ = 0;
  float clickT_ = 0;
  int   expr_ = 0, prevExpr_ = 0;
  float exprT_ = 9;
};

} // namespace chibi
