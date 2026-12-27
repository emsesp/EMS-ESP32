#include <Arduino.h>
#include <unity.h>

#include <PButton.h>

#include <initializer_list>
#include <string>
#include <utility>

// Button press tests: a double click clears the Wi-Fi SSID and a very long press does a factory reset,
// so a click must never turn into one of them.

static std::string button_events;

// plays {level, duration in ms} steps, reading the pin every interval ms. The button pulls the pin low.
static void button_play(const char * expected, uint8_t pin, std::initializer_list<std::pair<int, uint32_t>> steps, uint32_t start = 10000, uint32_t interval = 1) {
    PButton button;
    button.init(pin, HIGH);
    button.onClick(40, [](PButton &) { button_events += "click "; });
    button.onDblClick(250, [](PButton &) { button_events += "double "; });
    button.onLongPress(3000, [](PButton &) { button_events += "long "; });
    button.onVLongPress(9500, [](PButton &) { button_events += "verylong "; });

    button_events.clear();
    uint32_t now = start;
    for (const auto & step : steps) {
        for (uint32_t t = 0; t < step.second; t += interval, now += interval) {
            button.update(step.first, now);
        }
    }
    TEST_ASSERT_EQUAL_STRING(expected, button_events.c_str());
    TEST_ASSERT_FALSE(button.button_busy()); // the LED stays yellow while busy
}

void test_button_presses() {
    button_play("click ", 35, {{1, 500}, {0, 100}, {1, 1000}});
    button_play("click ", 35, {{1, 500}, {0, 100}, {1, 1000}}, 10000, 20);        // slow loop
    button_play("click ", 35, {{1, 500}, {0, 100}, {1, 1000}}, UINT32_MAX - 550); // millis() wraps
    button_play("double ", 35, {{1, 500}, {0, 100}, {1, 100}, {0, 100}, {1, 1000}});
    button_play("long ", 35, {{1, 500}, {0, 4000}, {1, 1000}});
    button_play("verylong ", 35, {{1, 500}, {0, 12000}, {1, 1000}}); // raised once, while still held
}

void test_button_very_long_press_pin0() {
    // GPIO0 waits for the release
    button_play("long ", 0, {{1, 500}, {0, 9000}, {1, 1000}});
    button_play("verylong ", 0, {{1, 500}, {0, 12000}, {1, 1000}});
}

void test_button_bounce() {
    button_play("", 35, {{1, 500}, {0, 2}, {1, 5000}});                     // spike
    button_play("", 35, {{1, 500}, {0, 30}, {1, 100}, {0, 30}, {1, 1000}}); // two short taps aren't a double click
    button_play("click ", 35, {{1, 500}, {0, 2}, {1, 2}, {0, 100}, {1, 2}, {0, 2}, {1, 1000}});
    button_play("double ", 35, {{1, 500}, {0, 2}, {1, 2}, {0, 100}, {1, 2}, {0, 2}, {1, 100}, {0, 2}, {1, 2}, {0, 100}, {1, 2}, {0, 2}, {1, 1000}});
    button_play("long ", 35, {{1, 500}, {0, 4000}, {1, 2}, {0, 2}, {1, 1000}});
}

void run_button_tests() {
    RUN_TEST(test_button_presses);
    RUN_TEST(test_button_very_long_press_pin0);
    RUN_TEST(test_button_bounce);
}
