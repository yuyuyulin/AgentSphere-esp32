#include "boards/board.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "planet/screen.h"

namespace {
constexpr char Tag[] = "PocketPlanet";
nvs_handle_t storage;
bool writable = false;
void ReadSave(planet::Game& game) {
    // The NVS partition also holds assistant settings. Never erase on error.
    if (nvs_flash_init() != ESP_OK || nvs_open("planet_demo", NVS_READWRITE, &storage) != ESP_OK) return;
    planet::Save saved{};
    size_t len = sizeof(saved);
    auto err = nvs_get_blob(storage, "slot1", &saved, &len);
    if (err == ESP_OK && len == sizeof(saved) && saved.Valid())
        game.save = saved;
    else if (err != ESP_ERR_NVS_NOT_FOUND)
        return;
    writable = true;
}
void Commit(planet::Game& game) {
    if (!game.dirty || !writable) return;
    game.storage_error = nvs_set_blob(storage, "slot1", &game.save, sizeof(game.save)) != ESP_OK ||
                         nvs_commit(storage) != ESP_OK;
    game.dirty = game.storage_error;
}
uint32_t Millis() { return uint32_t(esp_timer_get_time() / 1000); }
}  // namespace
extern "C" void app_main(void) {
    using namespace agentsphere;
    planet::Game game;
    ReadSave(game);
    game.storage_error = !writable;
    auto queue = xQueueCreate(8, sizeof(AppEvent));
    if (!queue) {
        ESP_LOGE(Tag, "Input queue unavailable");
        return;
    }
    auto& board = Board::GetInstance();
    ESP_ERROR_CHECK(board.Init(queue));
    ESP_ERROR_CHECK(planet::screen::Start());
    uint32_t last = Millis(), activity = last, frame = last;
    bool on = true, redraw = true;
    while (true) {
        const uint32_t now = Millis();
        if (on && game.Tick(now - last)) redraw = true;
        last = now;
        AppEvent ev{};
        bool toggle = false;
        if (xQueueReceive(queue, &ev, 0) && ev.type == AppEventType::Button) {
            activity = now;
            if (ev.button_id == ButtonId::Power && ev.button_action == ButtonAction::LongPress) {
                Commit(game);
                board.GetPowerManager()->PowerOff();
            } else if (ev.button_id == ButtonId::Power || !on)
                toggle = true;
            else {
                game.Home();
                redraw = true;
            }
        }
        int x = 0, y = 0;
        if (planet::screen::ReadTouch(x, y)) {
            activity = now;
            if (!on)
                toggle = true;
            else if (!toggle && !redraw) {
                game.Act(planet::screen::Hit(x, y));
                Commit(game);
                redraw = true;
            }
        }
        if (toggle || (on && now - activity >= 60000)) {
            if (planet::screen::Bright(!on)) {
                on = !on;
                redraw = true;
                activity = now;
            }
        }
        const bool animated = game.page == planet::Page::Home || game.page == planet::Page::Catch ||
                              game.page == planet::Page::Memory || game.page == planet::Page::Garden;
        const uint32_t cadence = game.page == planet::Page::Catch ? 80 : 100;
        if (on && (redraw || (animated && now - frame >= cadence))) {
            if (planet::screen::Draw(game, !redraw && game.page == planet::Page::Home)) {
                frame = now;
                redraw = false;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(on ? 15 : 50));
    }
}
