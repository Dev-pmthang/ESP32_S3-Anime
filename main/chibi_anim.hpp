#pragma once
#include <stdint.h>

// Bộ điều khiển hoạt hình dùng chung cho mọi nhân vật chibi: trạng thái, thời lượng, khoá không cho ngắt,
// tư thế thủ tục của từng trạng thái và hoà trộn mượt khi đổi trạng thái. Không biết gì về ảnh hay hiệu ứng.
namespace chibi {

enum State : uint8_t { IDLE, HAPPY, ANGRY, SAD, SURPRISED, SLEEP, WALK, RUN, JUMP, ATTACK, SKILL, ENTER, EXIT, N_STATE };

struct StateInfo {
  const char* name;
  float dur;      // giây; <= 0: kéo dài tới khi phần điều khiển nhân vật kết thúc nó
  bool  lock;     // true: không bị trạng thái khác chen ngang
};
extern const StateInfo STATE_INFO[N_STATE];

// Biến dạng của sprite quanh điểm đặt chân
struct Pose {
  float ox = 0, oy = 0;      // lệch ngang, nhấc lên (điểm ảnh)
  float sx = 1, sy = 1;      // co giãn ngang, dọc
  float sh = 0;              // nghiêng: lệch ngang trên mỗi điểm ảnh chiều cao
  float br = 1;              // độ sáng 0..1
  float tint = 0;            // lượng ánh màu phủ lên 0..1
};

class Animator {
public:
  void set(State s);                       // đổi trạng thái, bắt đầu hoà trộn từ tư thế đang hiện
  bool update(float dt);                   // true khi trạng thái có thời lượng vừa chạy hết
  State state() const { return st_; }
  float time() const { return t_; }
  float u() const;                         // tiến độ 0..1 (trạng thái không thời lượng: 0)
  bool  locked() const { return STATE_INFO[st_].lock; }
  bool  once(int bit, float atU);          // true đúng một lần khi tiến độ vượt atU
  Pose  pose(float clock, float dir);      // tư thế đã hoà trộn; clock = đồng hồ chung cho nhịp thở

private:
  State st_ = IDLE;
  float t_ = 0, blend_ = 1;
  uint32_t fired_ = 0;
  Pose  from_, last_;
};

} // namespace chibi
