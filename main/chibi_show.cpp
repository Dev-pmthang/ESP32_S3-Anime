#include "chibi_show.hpp"
#include <math.h>

namespace chibi {

// Mới đo mốc cho Bạch Dương (bản thử). Các cung khác: valid = false -> chỉ nhún, thở và hào quang.
const Rig RIG[12] = {
  {true, 100, 150, 86, {{80, 82, 7, 5}, {108, 83, 7, 5}}, 90, 94},
  {false}, {false}, {false}, {false}, {false}, {false}, {false}, {false}, {false}, {false}, {false},
};

} // namespace chibi
