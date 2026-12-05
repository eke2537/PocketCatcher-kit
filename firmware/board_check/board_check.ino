// 基板の動作確認: USB シリアルからキーで 1 つずつ動かす。
// Arduino IDE で開いて書き込む(手順は firmware/README.md の 4 章。本体と同じボードの設定)。
// シリアルモニタは 115200bps。キー 1 文字で操作する(Arduino IDE のシリアルモニタでは、1 文字打って Enter で送る)。
// 入力 8 本(リミットスイッチ・ボタン)・LED・モーターの IN と STBY・サーボを確かめる。
// 起動直後は何も動かさない(STBY=L、IN=L、サーボの信号なし、LED 消灯)。

// 端子・PWM・PIO は Pico SDK の関数で直接動かす(arduino-pico では SDK の関数も使える)
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/pwm.h"
// ws2812.pio を Pico SDK の pioasm で変換したもの(ws2812.pio を直したら作り直す)
#include "ws2812.pio.h"

// ---- ピン ----
#define PIN_STBY 14
#define PIN_SERVO_L 22
#define PIN_SERVO_R 23
#define PIN_STATUS_LED 28

#define SERVO_MIN_US 500
#define SERVO_MAX_US 2400
#define SERVO_START_US 1450
#define SERVO_PERIOD_US 20000

#define LED_LEVEL 32  // 最大 255 の 1/8。最大輝度で点け続けない

typedef enum {
    IN_LIMIT,   // リミットスイッチ(NC 配線、H は押された・断線)
    IN_SLACK,   // Z の糸のたるみ(NO 配線。糸が張るとスイッチが押されて L、たるむ・断線で H。2026-10-16)
    IN_BUTTON,  // ボタン(押すと L)
} input_kind_t;

typedef struct {
    uint gpio;
    uint rp_pin;      // AE-RP2040 のピン番号
    const char *name;
    const char *conn; // 基板のコネクターとピン
    input_kind_t kind;
} input_t;

static const input_t INPUTS[] = {
    {16, 19, "Z 上端", "J7-2", IN_LIMIT},
    {17, 20, "Z 糸のたるみ", "J7-3", IN_SLACK},
    {18, 21, "Y 最小", "J6-2", IN_LIMIT},
    {19, 22, "Y 最大", "J6-3", IN_LIMIT},
    {20, 23, "X 最小", "J5-2", IN_LIMIT},
    {21, 24, "X 最大", "J5-3", IN_LIMIT},
    {26, 29, "ボタン 1(横)", "J8-2", IN_BUTTON},
    {27, 30, "ボタン 2(縦)", "J8-3", IN_BUTTON},
};
#define NUM_INPUTS (sizeof(INPUTS) / sizeof(INPUTS[0]))

typedef enum { MOT_STOP, MOT_FWD, MOT_REV, MOT_BRAKE } motor_state_t;

typedef struct {
    char name;
    uint in1, in2;          // GPIO
    uint in1_pin, in2_pin;  // AE-RP2040 のピン番号
    const char *module;
    const char *conn;
    motor_state_t state;
} motor_t;

static motor_t s_motors[] = {
    {'X', 8, 9, 10, 11, "U5", "J3", MOT_STOP},
    {'Y', 10, 11, 12, 13, "U3", "J1", MOT_STOP},
    {'Z', 12, 13, 14, 15, "U1", "J2", MOT_STOP},
};
#define NUM_MOTORS (sizeof(s_motors) / sizeof(s_motors[0]))

typedef enum { MODE_MENU, MODE_INPUT, MODE_LED, MODE_MOTOR, MODE_SERVO } check_mode_t;

static check_mode_t s_mode = MODE_MENU;
static bool s_input_level[NUM_INPUTS];
static bool s_stby = false;
static int s_motor_sel = 0;
static uint s_servo_slice;
static bool s_servo_on = false;
static int s_servo_us[2] = {SERVO_START_US, SERVO_START_US};  // 0: 左、1: 右
static int s_servo_sel = 2;                                     // 0: 左、1: 右、2: 両方
static PIO s_led_pio = pio0;
static uint s_led_sm;
static const char *s_led_name = "消灯";

// ---------------- 入力 ----------------

static void inputs_init(void) {
    for (size_t i = 0; i < NUM_INPUTS; i++) {
        gpio_init(INPUTS[i].gpio);
        gpio_set_dir(INPUTS[i].gpio, GPIO_IN);
        gpio_disable_pulls(INPUTS[i].gpio);  // 外付けの 1kΩ だけ
    }
}

static void input_print(size_t i, bool level) {
    const input_t *in = &INPUTS[i];
    const char *meaning;
    if (in->kind == IN_BUTTON) {
        meaning = level ? "押していない" : "押した(GND とつながった)";
    } else if (in->kind == IN_SLACK) {
        meaning = level ? "糸がたるんだ・断線と同じ扱い(止まる側)" : "糸が張っている(GND とつながった)";
    } else {
        meaning = level ? "押された・断線と同じ扱い(止まる側)" : "押されていない(GND とつながった)";
    }
    Serial.printf("  %-16s GPIO%-2u(%2u 番)%s : %s  %s\n", in->name, in->gpio, in->rp_pin, in->conn,
           level ? "H" : "L", meaning);
}

static void inputs_print_all(void) {
    Serial.printf("入力 8 本の今の状態(何もつないでいなければ全部 H):\n");
    for (size_t i = 0; i < NUM_INPUTS; i++) {
        s_input_level[i] = gpio_get(INPUTS[i].gpio);
        input_print(i, s_input_level[i]);
    }
}

static void inputs_poll(void) {
    for (size_t i = 0; i < NUM_INPUTS; i++) {
        bool level = gpio_get(INPUTS[i].gpio);
        if (level != s_input_level[i]) {
            s_input_level[i] = level;
            Serial.printf("変化:");
            input_print(i, level);
        }
    }
}

// ---------------- LED ----------------

static void led_init(void) {
    uint offset = pio_add_program(s_led_pio, &ws2812_program);
    s_led_sm = pio_claim_unused_sm(s_led_pio, true);
    ws2812_program_init(s_led_pio, s_led_sm, offset, PIN_STATUS_LED, 800000.0f);
}

static void led_set(uint8_t r, uint8_t g, uint8_t b, const char *name) {
    // SK6812MINI-E は G・R・B の順に上位ビットから送る。左詰め 24 ビット
    uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
    pio_sm_put_blocking(s_led_pio, s_led_sm, grb << 8u);
    s_led_name = name;
    Serial.printf("LED: %s\n", name);
}

// ---------------- モーター ----------------

static void motor_write(motor_t *m, bool in1, bool in2) {
    gpio_put(m->in1, in1);
    gpio_put(m->in2, in2);
}

static void motors_init(void) {
    gpio_init(PIN_STBY);
    gpio_put(PIN_STBY, 0);
    gpio_set_dir(PIN_STBY, GPIO_OUT);
    for (size_t i = 0; i < NUM_MOTORS; i++) {
        gpio_init(s_motors[i].in1);
        gpio_init(s_motors[i].in2);
        motor_write(&s_motors[i], 0, 0);
        gpio_set_dir(s_motors[i].in1, GPIO_OUT);
        gpio_set_dir(s_motors[i].in2, GPIO_OUT);
        s_motors[i].state = MOT_STOP;
    }
}

static const char *motor_state_name(motor_state_t st) {
    switch (st) {
        case MOT_FWD: return "正転";
        case MOT_REV: return "逆転";
        case MOT_BRAKE: return "ブレーキ";
        default: return "ストップ";
    }
}

static void motor_print(const motor_t *m) {
    bool in1 = gpio_get_out_level(m->in1), in2 = gpio_get_out_level(m->in2);
    Serial.printf("%c 軸 %s: IN1=GPIO%u(%u 番)=%s  IN2=GPIO%u(%u 番)=%s  STBY=GPIO14(16 番)=%s\n", m->name,
           motor_state_name(m->state), m->in1, m->in1_pin, in1 ? "H" : "L", m->in2, m->in2_pin,
           in2 ? "H" : "L", s_stby ? "H" : "L");
    if (!s_stby) {
        Serial.printf("  STBY=L なので %s は止まっている。%s の 1-2 番間に電圧は出ない\n", m->module, m->conn);
        return;
    }
    switch (m->state) {
        case MOT_FWD:
        case MOT_REV:
            Serial.printf("  %s の 1-2 番間 = 約 3.3V(VM)。正転と逆転で +/- が入れ替われば正常\n", m->conn);
            break;
        case MOT_BRAKE:
            Serial.printf("  %s の 1-2 番間 = 0V(ショートブレーキ)\n", m->conn);
            break;
        default:
            Serial.printf("  %s の 1-2 番間 = 出力が開放(電圧は出ない)\n", m->conn);
            break;
    }
}

static void motor_set(motor_t *m, motor_state_t st) {
    // 逆転の前に一度ブレーキで止める
    if ((m->state == MOT_FWD && st == MOT_REV) || (m->state == MOT_REV && st == MOT_FWD)) {
        motor_write(m, 1, 1);
        delay(100);
    }
    switch (st) {
        case MOT_FWD: motor_write(m, 1, 0); break;
        case MOT_REV: motor_write(m, 0, 1); break;
        case MOT_BRAKE: motor_write(m, 1, 1); break;
        default: motor_write(m, 0, 0); break;
    }
    m->state = st;
    motor_print(m);
}

static void stby_set(bool on) {
    if (on) {
        // STBY を入れる前に IN をブレーキにしておく(入れた瞬間に回り出さないため)
        for (size_t i = 0; i < NUM_MOTORS; i++) {
            motor_write(&s_motors[i], 1, 1);
            s_motors[i].state = MOT_BRAKE;
        }
    }
    gpio_put(PIN_STBY, on);
    s_stby = on;
    Serial.printf("STBY = %s(3 台共通)%s\n", on ? "H" : "L", on ? "。3 軸とも IN をブレーキにした" : "");
}

// ---------------- サーボ ----------------

static void servo_init(void) {
    s_servo_slice = pwm_gpio_to_slice_num(PIN_SERVO_L);
    pwm_config pc = pwm_get_default_config();
    pwm_config_set_clkdiv(&pc, (float)clock_get_hz(clk_sys) / 1000000.0f);  // 1 カウント 1µs
    pwm_config_set_wrap(&pc, SERVO_PERIOD_US - 1);
    pwm_init(s_servo_slice, &pc, false);
    pwm_set_chan_level(s_servo_slice, PWM_CHAN_A, 0);  // レベル 0 の間はパルスが出ない
    pwm_set_chan_level(s_servo_slice, PWM_CHAN_B, 0);
    gpio_set_function(PIN_SERVO_L, GPIO_FUNC_PWM);
    gpio_set_function(PIN_SERVO_R, GPIO_FUNC_PWM);
    pwm_set_enabled(s_servo_slice, true);
}

static void servo_apply(void) {
    pwm_set_chan_level(s_servo_slice, pwm_gpio_to_channel(PIN_SERVO_L), s_servo_on ? s_servo_us[0] : 0);
    pwm_set_chan_level(s_servo_slice, pwm_gpio_to_channel(PIN_SERVO_R), s_servo_on ? s_servo_us[1] : 0);
}

static void servo_print(void) {
    static const char *sel_name[] = {"左", "右", "両方"};
    Serial.printf("サーボ 信号=%s  左(GPIO22・J4-3)=%dµs  右(GPIO23・J4-4)=%dµs  動かす側=%s\n",
           s_servo_on ? "出している" : "止めている", s_servo_us[0], s_servo_us[1], sel_name[s_servo_sel]);
}

static void servo_step(int delta) {
    for (int i = 0; i < 2; i++) {
        if (s_servo_sel != 2 && s_servo_sel != i) continue;
        int v = s_servo_us[i] + delta;
        if (v < SERVO_MIN_US) v = SERVO_MIN_US;
        if (v > SERVO_MAX_US) v = SERVO_MAX_US;
        s_servo_us[i] = v;
    }
    servo_apply();
    servo_print();
}

static void servo_signal(bool on) {
    s_servo_on = on;
    servo_apply();
    servo_print();
}

// ---------------- 全停止・表示 ----------------

static void all_stop(void) {
    for (size_t i = 0; i < NUM_MOTORS; i++) motor_write(&s_motors[i], 1, 1);
    delay(100);
    for (size_t i = 0; i < NUM_MOTORS; i++) {
        motor_write(&s_motors[i], 0, 0);
        s_motors[i].state = MOT_STOP;
    }
    gpio_put(PIN_STBY, 0);
    s_stby = false;
    s_servo_on = false;
    servo_apply();
    led_set(0, 0, 0, "消灯");
    Serial.printf("全停止: モーターをブレーキの後 IN=L・STBY=L、サーボの信号を停止、LED を消灯\n");
}

static void print_menu(void) {
    Serial.printf("\n==== PocketCatcher 基板の動作確認 ====\n");
    Serial.printf(" 1: 入力(リミットスイッチ・ボタン)  2: LED  3: モーター  4: サーボ\n");
    Serial.printf(" どこからでも  0: 全停止   m: このメニュー   ?: 今の状態\n");
}

static void print_mode_help(void) {
    switch (s_mode) {
        case MODE_INPUT:
            Serial.printf("[入力] 変化したら表示する。a: 全部を表示し直す\n");
            Serial.printf("  信号のピンと GND(各コネクターの 1 番)をつなぐと L になる\n");
            inputs_print_all();
            break;
        case MODE_LED:
            Serial.printf("[LED] r: 赤  g: 緑  b: 青  w: 白  x: 消灯(明るさは %d/255)\n", LED_LEVEL);
            break;
        case MODE_MOTOR:
            Serial.printf("[モーター] x / y / z: 軸を選ぶ(今は %c)  e: STBY を H  d: STBY を L\n",
                   s_motors[s_motor_sel].name);
            Serial.printf("  f: 正転  r: 逆転  b: ブレーキ  s: ストップ(選んだ状態をそのまま保つ)\n");
            break;
        case MODE_SERVO:
            Serial.printf("[サーボ] l: 左  r: 右  a: 両方 を選ぶ  +/-: 10µs  ]/[: 100µs  c: %dµs に戻す\n",
                   SERVO_START_US);
            Serial.printf("  o: 信号を出す  f: 信号を止める(範囲 %d〜%dµs。信号を出した瞬間は全速で動く)\n",
                   SERVO_MIN_US, SERVO_MAX_US);
            servo_print();
            break;
        default:
            print_menu();
            break;
    }
}

static void print_status(void) {
    Serial.printf("---- 今の状態 ----\n");
    inputs_print_all();
    Serial.printf("LED: %s\n", s_led_name);
    for (size_t i = 0; i < NUM_MOTORS; i++) motor_print(&s_motors[i]);
    servo_print();
}

// ---------------- キー ----------------

static void handle_mode_key(int c) {
    switch (s_mode) {
        case MODE_INPUT:
            if (c == 'a') inputs_print_all();
            break;
        case MODE_LED:
            if (c == 'r') led_set(LED_LEVEL, 0, 0, "赤");
            else if (c == 'g') led_set(0, LED_LEVEL, 0, "緑");
            else if (c == 'b') led_set(0, 0, LED_LEVEL, "青");
            else if (c == 'w') led_set(LED_LEVEL, LED_LEVEL, LED_LEVEL, "白");
            else if (c == 'x') led_set(0, 0, 0, "消灯");
            break;
        case MODE_MOTOR: {
            motor_t *m = &s_motors[s_motor_sel];
            if (c == 'x' || c == 'y' || c == 'z') {
                s_motor_sel = c - 'x';
                motor_print(&s_motors[s_motor_sel]);
            } else if (c == 'e') {
                stby_set(true);
            } else if (c == 'd') {
                stby_set(false);
            } else if (c == 'f') {
                motor_set(m, MOT_FWD);
            } else if (c == 'r') {
                motor_set(m, MOT_REV);
            } else if (c == 'b') {
                motor_set(m, MOT_BRAKE);
            } else if (c == 's') {
                motor_set(m, MOT_STOP);
            }
            break;
        }
        case MODE_SERVO:
            if (c == 'l') { s_servo_sel = 0; servo_print(); }
            else if (c == 'r') { s_servo_sel = 1; servo_print(); }
            else if (c == 'a') { s_servo_sel = 2; servo_print(); }
            else if (c == '+' || c == '=') servo_step(10);
            else if (c == '-') servo_step(-10);
            else if (c == ']') servo_step(100);
            else if (c == '[') servo_step(-100);
            else if (c == 'c') {
                for (int i = 0; i < 2; i++)
                    if (s_servo_sel == 2 || s_servo_sel == i) s_servo_us[i] = SERVO_START_US;
                servo_apply();
                servo_print();
            } else if (c == 'o') servo_signal(true);
            else if (c == 'f') servo_signal(false);
            break;
        default:
            break;
    }
}

static void handle_key(int c) {
    if (c == '0') { all_stop(); return; }
    if (c == 'm') { s_mode = MODE_MENU; print_menu(); return; }
    if (c == '?') { print_status(); return; }
    if (s_mode == MODE_MENU) {
        if (c >= '1' && c <= '4') {
            s_mode = (check_mode_t)(MODE_INPUT + (c - '1'));
            print_mode_help();
        }
        return;
    }
    handle_mode_key(c);
}

static bool s_connected = false;

void setup() {
    // 出力は最初に L に決めてから、USB の準備を待つ
    motors_init();
    servo_init();
    inputs_init();
    Serial.begin(115200);
    led_init();
    delay(1);  // データ線を L に保ってリセットにする
    led_set(0, 0, 0, "消灯");
}

void loop() {
    bool now = Serial;
    if (now && !s_connected) {
        delay(200);
        print_menu();
    }
    s_connected = now;

    int c = Serial.available() > 0 ? Serial.read() : -1;
    if (c >= 0 && c != '\r' && c != '\n') handle_key(c);

    if (s_mode == MODE_INPUT) inputs_poll();
    delay(10);
}
