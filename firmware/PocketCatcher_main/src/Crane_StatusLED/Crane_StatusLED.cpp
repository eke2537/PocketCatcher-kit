#include "Crane_StatusLED.h"

#include <Arduino.h>

// Crane_StatusLED.pio.h は Crane_StatusLED.pio を pioasm で変換したもの(Arduino IDE で自動で変換されるか確かめられなかったため、変換済みのものを同梱)
#include "Crane_StatusLED.pio.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"

#define BIT_RATE_HZ 800000
// 送り終えてから次を送るまでの間隔。Low が 80µs を超えると表示が確定する(リセット)
#define RESET_US 100

static PIO s_pio = pio0;
static uint s_sm;
static uint8_t s_count;
static uint8_t s_max_level;
static uint32_t s_grb[CRANE_STATUSLED_MAX];       // これから送る色
static uint32_t s_sent_grb[CRANE_STATUSLED_MAX];  // 最後に送った色
static bool s_ready;
static bool s_sent_once;
static uint32_t s_sent_at_us;

static uint8_t scale(uint8_t value) {
    return (uint8_t)((uint32_t)value * s_max_level / 255);
}

void Crane_StatusLED_setup(uint8_t gpio, uint8_t count, uint8_t max_level) {
    s_count = count > CRANE_STATUSLED_MAX ? CRANE_STATUSLED_MAX : count;
    s_max_level = max_level;

    uint offset = pio_add_program(s_pio, &Crane_StatusLED_program);
    s_sm = pio_claim_unused_sm(s_pio, true);

    pio_gpio_init(s_pio, gpio);
    pio_sm_set_consecutive_pindirs(s_pio, s_sm, gpio, 1, true);

    pio_sm_config c = Crane_StatusLED_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, gpio);
    // 上位ビットから 24 ビット取り出したら次のデータを読む
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    int cycles_per_bit = Crane_StatusLED_T1 + Crane_StatusLED_T2 + Crane_StatusLED_T3;
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / (float)(BIT_RATE_HZ * cycles_per_bit));
    pio_sm_init(s_pio, s_sm, offset, &c);
    pio_sm_set_enabled(s_pio, s_sm, true);

    s_ready = true;
    s_sent_once = false;
    Crane_StatusLED_show(0, 0, 0);
}

void Crane_StatusLED_set_color(uint8_t index, uint8_t red, uint8_t green, uint8_t blue) {
    if (index >= s_count) return;
    // SK6812・WS2812 は緑・赤・青の順に受け取る
    s_grb[index] = ((uint32_t)scale(green) << 16) | ((uint32_t)scale(red) << 8) | scale(blue);
}

void Crane_StatusLED_update(void) {
    if (!s_ready) return;
    bool changed = !s_sent_once;
    for (uint8_t i = 0; i < s_count; i++) {
        if (s_grb[i] != s_sent_grb[i]) changed = true;
    }
    if (!changed) return;

    // 前に送ったものが確定するまで待つ(続けて送ると 1 本のデータとしてつながってしまう)
    while ((int32_t)(micros() - s_sent_at_us) < RESET_US) {
    }
    for (uint8_t i = 0; i < s_count; i++) {
        // 24 ビットを上位に詰めて渡す
        pio_sm_put_blocking(s_pio, s_sm, s_grb[i] << 8);
        s_sent_grb[i] = s_grb[i];
    }
    // put_blocking は FIFO に入れた時点で戻るため、送り終える時刻を 1 個 30µs(24 ビット × 1.25µs)で見積もる
    s_sent_at_us = micros() + (uint32_t)s_count * 30;
    s_sent_once = true;
}

void Crane_StatusLED_show(uint8_t red, uint8_t green, uint8_t blue) {
    for (uint8_t i = 0; i < s_count; i++) {
        Crane_StatusLED_set_color(i, red, green, blue);
    }
    Crane_StatusLED_update();
}
