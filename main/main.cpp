// ============================================================
//  CYBER ANIME  -  ESP-IDF
//  ESP32-S3 + ST7789 1.54" 240x240 SPI (esp_lcd + DMA)
//
//  Nhân vật chibi 12 cung hoàng đạo kiểu game nhập vai 2D, chiếu qua lăng kính.
//  Chế độ trưng bày (mặc định): nhân vật đứng giữa vòng hào quang; nhấn BOOT = nhân vật kế.
//  Giữ BOOT > 0,8 giây: đổi sang chế độ nhập vai (nhấn 1 lần phản ứng, 2 lần chiêu, 3 lần nhân vật kế) và ngược lại.
// ============================================================
#include <stdio.h>
#include "board_config.h"
#include "chibi.hpp"
#include "display.h"
#include "gfx.h"

#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char* TAG = "anime";

static constexpr size_t FB_BYTES = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);

static uint16_t* s_fb[2] = {nullptr, nullptr};
static int       s_nfb   = 0;
static int       s_cur   = 0;

static Gfx          s_gfx(LCD_H_RES, LCD_V_RES);
static chibi::Chibi s_chibi(s_gfx);
extern const uint8_t chibi_art_start[] asm("_binary_chibi_art_bin_start");

// Nhân 0 vẽ nửa số hàng của sprite song song với render_task (nhân 1)
static SemaphoreHandle_t s_go = nullptr, s_done = nullptr;
static void (*s_job)(void*, int) = nullptr;
static void* s_ctx = nullptr;
static void worker_task(void*) {
  for (;;) {
    xSemaphoreTake(s_go, portMAX_DELAY);
    s_job(s_ctx, 0);
    xSemaphoreGive(s_done);
  }
}
static void runParallel(void (*job)(void*, int), void* ctx) {
  s_job = job; s_ctx = ctx;
  xSemaphoreGive(s_go);
  job(ctx, 1);
  xSemaphoreTake(s_done, portMAX_DELAY);
}

static inline uint32_t millis() { return (uint32_t)(esp_timer_get_time() / 1000); }

static void render_task(void*) {
  s_chibi.begin(chibi_art_start);
  s_chibi.setParallel(runParallel);
  display::setBrightness(TFT_BRIGHTNESS);

  int64_t lastUs = esp_timer_get_time(), nextUs = lastUs, drawUs = 0;
  uint32_t logT = millis(), pressAt = 0;
  int logFrames = 0;
  bool prev = true, longFired = false;

  for (;;) {
    uint32_t now = millis();
    int64_t nowUs = esp_timer_get_time();
    float dt = (nowUs - lastUs) * 1e-6f;
    if (dt > 0.05f) dt = 0.05f;
    lastUs = nowUs;

    // Nút bấm: mỗi lần nhả là một lần nhấn; cảnh tự đếm 1, 2 hay 3 lần liên tiếp
    bool btn = gpio_get_level((gpio_num_t)PIN_BTN_FEED);
    if (!btn && prev) { pressAt = now; longFired = false; }
    if (!btn && !longFired && now - pressAt > 800) { s_chibi.toggleMode(); longFired = true; }
    if (btn && !prev && !longFired && now - pressAt > 30) s_chibi.poke();
    prev = btn;

    int64_t t0 = esp_timer_get_time();
    s_chibi.update(dt);
    // Double buffer: vẽ khung này trong lúc DMA còn gửi khung trước
    if (s_nfb == 1) display::waitDone();
    s_gfx.setBuffer(s_fb[s_cur]);
    s_chibi.draw();
    drawUs += esp_timer_get_time() - t0;
    display::flush(s_fb[s_cur]);
    if (s_nfb == 2) s_cur ^= 1;

    if (++logFrames, now - logT >= 5000) {
      ESP_LOGI(TAG, "%.1f FPS, tinh+ve %.2f ms/khung", logFrames * 1000.0f / (now - logT), drawUs / 1000.0f / logFrames);
      logFrames = 0; drawUs = 0; logT = now;
    }

    // Giữ nhịp 60 khung/giây (panel cũng quét 60 Hz)
    nextUs += 1000000 / TARGET_FPS;
    int64_t slack = nextUs - esp_timer_get_time();
    if (slack < -20000) { nextUs = esp_timer_get_time(); slack = 0; }
    vTaskDelay(slack > 1000 ? pdMS_TO_TICKS(slack / 1000) : 1);   // luôn nhường CPU cho IDLE (watchdog)
  }
}

extern "C" void app_main(void) {
  gpio_config_t btn = {};
  btn.pin_bit_mask = 1ULL << PIN_BTN_FEED;
  btn.mode         = GPIO_MODE_INPUT;
  btn.pull_up_en   = GPIO_PULLUP_ENABLE;
  ESP_ERROR_CHECK(gpio_config(&btn));

  // Framebuffer phải nằm trong RAM nội có DMA. Thử 2 buffer, thiếu RAM thì dùng 1.
  for (int i = 0; i < 2; ++i) {
    s_fb[i] = (uint16_t*)heap_caps_malloc(FB_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!s_fb[i]) break;
    ++s_nfb;
  }
  if (s_nfb == 0) {
    ESP_LOGE(TAG, "Khong du RAM cho framebuffer (%u bytes)", (unsigned)FB_BYTES);
    return;
  }
  ESP_LOGI(TAG, "Framebuffer: %d x %u bytes, free internal heap: %u", s_nfb, (unsigned)FB_BYTES,
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));

  ESP_ERROR_CHECK(display::init());
  display::setBrightness(0);
  s_go   = xSemaphoreCreateBinary();
  s_done = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(worker_task, "render0", 8192, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(render_task, "render", 8192, nullptr, 5, nullptr, 1);
}
