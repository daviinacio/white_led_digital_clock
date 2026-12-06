// Wokwi custom chip that emulates the clock's resistor-ladder button panel.
//
// Wokwi can't simulate voltage dividers, so this chip produces the voltage the
// real ladder would put on the analog pin:
//
//   +5V -- 1.5k --+-- 375 --+-- 750 --+-- 1.5k --+-- 3k --+
//                 |         |         |          |        |
//               HOME      RIGHT     LEFT       DOWN      UP   (each to GND)
//                 0      ~205      ~438       ~651     ~808   (10-bit ADC)
//
// Wire each pushbutton between its input pin and GND, and OUT to the analog pin.
// The button nearest the analog pin wins when several are pressed, as in the
// real ladder (it shorts everything after it).

#include "wokwi-api.h"
#include <stdlib.h>

#define BUTTON_COUNT 5
#define VREF 5.0f
#define ADC_MAX 1023.0f

static const char *const BUTTON_PINS[BUTTON_COUNT] = { "HOME", "RIGHT", "LEFT", "DOWN", "UP" };
// ADC reading per button = 1023 * R_below / (R_below + 1.5k)
static const float BUTTON_ADC[BUTTON_COUNT] = { 0.0f, 205.0f, 438.0f, 651.0f, 808.0f };

typedef struct {
  pin_t buttons[BUTTON_COUNT];
  pin_t out;
} chip_state_t;

static void update_output(chip_state_t *chip) {
  float adc = ADC_MAX; // no key pressed: pulled up to +5V
  for (int i = 0; i < BUTTON_COUNT; i++) {
    if (pin_read(chip->buttons[i]) == LOW) {
      adc = BUTTON_ADC[i];
      break;
    }
  }
  pin_dac_write(chip->out, adc * VREF / ADC_MAX);
}

static void on_button_change(void *user_data, pin_t pin, uint32_t value) {
  update_output((chip_state_t *)user_data);
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  chip->out = pin_init("OUT", ANALOG);

  for (int i = 0; i < BUTTON_COUNT; i++) {
    chip->buttons[i] = pin_init(BUTTON_PINS[i], INPUT_PULLUP);
    const pin_watch_config_t config = {
      .edge = BOTH,
      .pin_change = on_button_change,
      .user_data = chip,
    };
    pin_watch(chip->buttons[i], &config);
  }

  update_output(chip);
}
