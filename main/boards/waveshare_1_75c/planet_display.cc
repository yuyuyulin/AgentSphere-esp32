#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "planet/screen.h"
#include "ui/round_amoled/planet/view.h"

extern "C" const uint8_t planet_start[] asm("_binary_planet_atlas_start");
extern "C" const uint8_t planet_end[] asm("_binary_planet_atlas_end");

namespace planet::screen {
namespace {
struct Touch {
    int x, y;
};
QueueHandle_t inputs;
lv_obj_t* canvas;
View* view;
void OnPress(lv_event_t*) {
    auto* dev = lv_indev_active();
    if (!dev) return;
    lv_point_t p{};
    lv_indev_get_point(dev, &p);
    Touch tap{p.x, p.y};
    xQueueOverwrite(inputs, &tap);
}
}  // namespace

esp_err_t Start() {
    if (planet_end - planet_start != art::Bytes) return ESP_ERR_INVALID_SIZE;
    inputs = xQueueCreate(1, sizeof(Touch));
    auto* frame = static_cast<uint16_t*>(
        heap_caps_calloc(View::Size * View::Size, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!frame || !inputs) return ESP_ERR_NO_MEM;
    static View surface(frame, planet_start);
    view = &surface;
    if (!bsp_display_start()) return ESP_FAIL;
    if (bsp_display_lock(1000) != ESP_OK) return ESP_ERR_TIMEOUT;
    lv_obj_t* root = lv_screen_active();
    lv_obj_set_scrollable(root, false);
    lv_obj_set_style_bg_color(root, lv_color_black(), 0);
    canvas = lv_canvas_create(root);
    lv_canvas_set_buffer(canvas, frame, View::Size, View::Size, LV_COLOR_FORMAT_RGB565);
    lv_obj_center(canvas);
    lv_obj_set_clickable(canvas, true);
    lv_obj_set_scrollable(canvas, false);
    lv_obj_add_event_cb(canvas, OnPress, LV_EVENT_PRESSED, nullptr);
    bsp_display_brightness_set(72);
    bsp_display_unlock();
    return ESP_OK;
}
bool Draw(const Game& game, bool partial) {
    if (bsp_display_lock(100) != ESP_OK) return false;
    view->Draw(game, partial);
    if (partial) {
        const lv_area_t area = {View::Inset, View::Top, View::Size - View::Inset - 1, View::Bottom - 1};
        lv_obj_invalidate_area(canvas, &area);
    } else
        lv_obj_invalidate(canvas);
    bsp_display_unlock();
    return true;
}
Action Hit(int x, int y) { return view->Hit(x, y); }
bool ReadTouch(int& x, int& y) {
    Touch tap{};
    if (!xQueueReceive(inputs, &tap, 0)) return false;
    x = tap.x;
    y = tap.y;
    return true;
}
bool Bright(bool on) {
    if (bsp_display_lock(100) != ESP_OK) return false;
    const auto err = bsp_display_brightness_set(on ? 72 : 0);
    bsp_display_unlock();
    return err == ESP_OK;
}
}  // namespace planet::screen
