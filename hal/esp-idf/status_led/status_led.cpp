#include "status_led.hpp"

#include <indicator/led_scheduler.hpp>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

namespace status_led {

namespace {

using indicator::Indication;
using indicator::LedCommand;

// GPIO2 is a strapping pin, but only its level at reset matters; driving
// it after boot is safe.
constexpr gpio_num_t kLedPin = GPIO_NUM_2;
constexpr UBaseType_t kQueueLength = 8;
constexpr uint32_t kTaskStackBytes = 2048;
constexpr UBaseType_t kTaskPriority = 1;

QueueHandle_t queue = nullptr;

void set_led(bool on) { gpio_set_level(kLedPin, on ? 1 : 0); }

// When a command's hold time ends; portMAX_DELAY ticks means never.
struct Deadline {
  TickType_t start = 0;
  TickType_t hold = portMAX_DELAY;

  static Deadline after(const LedCommand& command) {
    return {.start = xTaskGetTickCount(),
            .hold = command.hold ? pdMS_TO_TICKS(command.hold->count())
                                 : portMAX_DELAY};
  }

  TickType_t remaining() const {
    if (hold == portMAX_DELAY) {
      return portMAX_DELAY;
    }
    const TickType_t elapsed = xTaskGetTickCount() - start;
    return elapsed >= hold ? 0 : hold - elapsed;
  }
};

// Applies the scheduler's commands. All decisions are in LedScheduler,
// which is tested on the host; this task only keeps time and drives GPIO.
void led_task(void*) {
  indicator::LedScheduler scheduler;
  Deadline deadline;
  for (;;) {
    Indication indication;
    const bool indicated =
        xQueueReceive(queue, &indication, deadline.remaining()) == pdTRUE;
    const auto command = indicated ? scheduler.indicate(indication)
                                   : scheduler.step_elapsed();
    if (command) {
      set_led(command->on);
      deadline = Deadline::after(*command);
    }
  }
}

}  // namespace

void start() {
  gpio_reset_pin(kLedPin);
  gpio_set_direction(kLedPin, GPIO_MODE_OUTPUT);
  set_led(false);
  queue = xQueueCreate(kQueueLength, sizeof(Indication));
  xTaskCreate(led_task, "status_led", kTaskStackBytes, nullptr, kTaskPriority,
              nullptr);
}

void show(Indication indication) {
  if (queue == nullptr) {
    return;  // start() has not run; there is no LED task to tell
  }
  xQueueSend(queue, &indication, 0);
}

}  // namespace status_led
