#pragma once
// Đoạn hoạt hình khung-theo-khung của một nhân vật (tạo từ video bằng tools/make_chibi_clip.py), đọc thẳng từ flash.
// Mỗi hàng của mỗi khung là vài đoạn ngang có hình; phần còn lại trong suốt.
#include <stdint.h>

namespace chibi {

class Clip {
 public:
  bool open(const uint8_t* data);                 // false nếu không đúng định dạng
  bool valid() const { return n_ > 0; }
  int w() const { return w_; }
  int h() const { return h_; }
  int frames() const { return n_; }
  int fps() const { return fps_; }
  // vẽ khung f với góc trên trái tại (x0, y0); k = độ sáng 0..32
  void draw(uint16_t* fb, int f, int x0, int y0, int k) const;

 private:
  const uint8_t* d_ = nullptr;
  int w_ = 0, h_ = 0, n_ = 0, fps_ = 12;
};

} // namespace chibi
