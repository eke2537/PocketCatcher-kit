// メンテナンスの操作の中身。USB シリアルから届いた命令を、下の COMMANDS の表で関数に振り分ける。
// 命令を足すときは、cmd_… の関数を書いて COMMANDS に 1 行足す。

#include "maintenance.h"

#include <Arduino.h>
#include <stddef.h>
#include <string.h>

#include "src/Crane_ArmUnit/Crane_ArmUnit.h"
#include "src/Crane_Axis/Crane_Axis.h"
#include "src/Crane_Button/Crane_Button.h"
#include "src/Crane_Console/Crane_Console.h"
#include "src/Crane_Settings/Crane_Settings.h"
#include "src/Crane_StatusLED/Crane_StatusLED.h"

static tuning_t *s_tuning;
static uint32_t s_now;
static uint32_t s_started;
static bool s_driver_on;
static bool s_greeted;

// move 命令で動かしている軸の止める時刻(0 なら時間で止めない)
static uint32_t s_stop_at[CRANE_AXIS_MAX];
static bool s_timed[CRANE_AXIS_MAX];

typedef enum { HOME_NONE, HOME_Z, HOME_XY } home_step_t;
static home_step_t s_home;

static const char *AXIS_NAMES = "XYZ";

// ---- set 命令で変えられる値の一覧(左が set で使う名前、右が tuning_t の中の名前) ----
typedef enum { U8, U16, U32 } value_type_t;
typedef struct {
    const char *name;
    value_type_t type;
    size_t offset;  // tuning_t の中の位置
} tuning_field_t;

#define FIELD(name, type, member) {name, type, offsetof(tuning_t, member)}
static const tuning_field_t FIELDS[] = {
    FIELD("left_open", U16, arm.left.open_pulse),
    FIELD("left_rest", U16, arm.left.rest_pulse),
    FIELD("left_max", U16, arm.left.max_pulse),
    FIELD("right_open", U16, arm.right.open_pulse),
    FIELD("right_rest", U16, arm.right.rest_pulse),
    FIELD("right_max", U16, arm.right.max_pulse),
    FIELD("grip", U8, arm.grip_power),
    FIELD("carry", U8, arm.carry_power),
    FIELD("weaken", U8, arm.weaken_percent),
    FIELD("open_time", U32, arm.open_time_ms),
    FIELD("close_time", U32, arm.close_time_ms),
    FIELD("weaken_time", U32, arm.weaken_time_ms),
    FIELD("driver_wait", U32, game.driver_wait_ms),
    FIELD("open_wait", U32, game.open_wait_ms),
    FIELD("lower_wait", U32, game.lower_wait_ms),
    FIELD("close_wait", U32, game.close_wait_ms),
    FIELD("grab_wait", U32, game.grab_wait_ms),
    FIELD("rise_weaken", U32, game.rise_weaken_ms),
    FIELD("return_wait", U32, game.return_wait_ms),
    FIELD("drop_wait", U32, game.drop_wait_ms),
    FIELD("release_wait", U32, game.release_wait_ms),
    FIELD("ratio_min", U8, game.weaken_ratio_min),
    FIELD("ratio_max", U8, game.weaken_ratio_max),
    FIELD("min_return", U32, game.weaken_min_return_ms),
};
#define FIELD_COUNT (sizeof FIELDS / sizeof FIELDS[0])

static uint32_t get_field(const tuning_field_t *f) {
    uint8_t *p = (uint8_t *)s_tuning + f->offset;
    switch (f->type) {
        case U8: return *(uint8_t *)p;
        case U16: return *(uint16_t *)p;
        default: return *(uint32_t *)p;
    }
}

static void set_field(const tuning_field_t *f, uint32_t value) {
    uint8_t *p = (uint8_t *)s_tuning + f->offset;
    switch (f->type) {
        case U8: *(uint8_t *)p = (uint8_t)value; break;
        case U16: *(uint16_t *)p = (uint16_t)value; break;
        default: *(uint32_t *)p = value; break;
    }
}

// ---- 共通 ----
static int parse_axis(const char *text) {
    if (text == NULL || text[0] == '\0' || text[1] != '\0') return -1;
    const char *found = strchr(AXIS_NAMES, text[0] & ~0x20);  // 小文字も受け付ける
    return found != NULL ? (int)(found - AXIS_NAMES) : -1;
}

static void stop_all_axes(void) {
    for (int i = 0; i < CRANE_AXIS_MAX; i++) s_timed[i] = false;
    s_home = HOME_NONE;
    Crane_Axis_stop_all();
}

// ---- 命令 ----
static void cmd_status(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Serial.printf("switch (1 = end): X- %d  X+ %d  Y- %d  Y+ %d  Z+(top) %d  Z-(slack) %d\n",
           Crane_Axis_is_at_end(AXIS_X, CRANE_AXIS_MINUS), Crane_Axis_is_at_end(AXIS_X, CRANE_AXIS_PLUS),
           Crane_Axis_is_at_end(AXIS_Y, CRANE_AXIS_MINUS), Crane_Axis_is_at_end(AXIS_Y, CRANE_AXIS_PLUS),
           Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_PLUS), Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_MINUS));
    Serial.printf("button (1 = pressed): 1 %d  2 %d\n", Crane_Button_is_pressed(BUTTON_1), Crane_Button_is_pressed(BUTTON_2));
    uint16_t l, r;
    Crane_ArmUnit_get_position(&l, &r);
    Serial.printf("arm pulse: left %u us  right %u us  moving %d  weakened %d\n", l, r, Crane_ArmUnit_is_moving(),
           Crane_ArmUnit_was_weakened());
    Serial.printf("motor running: X %d  Y %d  Z %d\n", Crane_Axis_is_running(AXIS_X), Crane_Axis_is_running(AXIS_Y),
           Crane_Axis_is_running(AXIS_Z));
}

static void cmd_show(int argc, char **argv) {
    (void)argc;
    (void)argv;
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        Serial.printf("  %-13s %lu\n", FIELDS[i].name, (unsigned long)get_field(&FIELDS[i]));
    }
}

static void cmd_set(int argc, char **argv) {
    int32_t value;
    if (argc != 3 || !Crane_Console_read_int(argv[2], &value) || value < 0) {
        Serial.printf("usage: set <name> <value>  (names: show)\n");
        return;
    }
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        if (strcmp(argv[1], FIELDS[i].name) == 0) {
            set_field(&FIELDS[i], (uint32_t)value);
            Crane_ArmUnit_update_config(&s_tuning->arm);
            Serial.printf("%s = %lu (not saved yet. use save)\n", FIELDS[i].name, (unsigned long)get_field(&FIELDS[i]));
            return;
        }
    }
    Serial.printf("unknown name: %s\n", argv[1]);
}

static void cmd_arm(int argc, char **argv) {
    int32_t a, b;
    uint16_t l, r;
    Crane_ArmUnit_get_position(&l, &r);
    if (argc == 3 && (strcmp(argv[1], "L") == 0 || strcmp(argv[1], "l") == 0) && Crane_Console_read_int(argv[2], &a)) {
        Crane_ArmUnit_move_to_pulse((uint16_t)a, r);
    } else if (argc == 3 && (strcmp(argv[1], "R") == 0 || strcmp(argv[1], "r") == 0) &&
               Crane_Console_read_int(argv[2], &a)) {
        Crane_ArmUnit_move_to_pulse(l, (uint16_t)a);
    } else if (argc == 4 && (strcmp(argv[1], "B") == 0 || strcmp(argv[1], "b") == 0) &&
               Crane_Console_read_int(argv[2], &a) && Crane_Console_read_int(argv[3], &b)) {
        Crane_ArmUnit_move_to_pulse((uint16_t)a, (uint16_t)b);
    } else {
        Serial.printf("usage: arm L <us> | arm R <us> | arm B <left us> <right us>\n");
        return;
    }
    Serial.printf("moving (pulse is limited to %d..%d us)\n", CRANE_ARMUNIT_PULSE_MIN_US, CRANE_ARMUNIT_PULSE_MAX_US);
}

static void cmd_open(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Crane_ArmUnit_open_arm();
}

static void cmd_close(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Crane_ArmUnit_close_arm();
}

static void cmd_rest(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Crane_ArmUnit_rest_arm();
}

static void cmd_weaken(int argc, char **argv) {
    (void)argc;
    (void)argv;
    bool hit = Crane_ArmUnit_maybe_weaken();
    Serial.printf("weaken: %s\n", hit ? "hit (loosened to carry power)" : "miss (or not closed / already weakened)");
}

static void cmd_move(int argc, char **argv) {
    int axis = argc == 4 ? parse_axis(argv[1]) : -1;
    int32_t ms;
    bool plus = argc == 4 && strcmp(argv[2], "+") == 0;
    bool minus = argc == 4 && strcmp(argv[2], "-") == 0;
    if (axis < 0 || !(plus || minus) || !Crane_Console_read_int(argv[3], &ms) || ms <= 0) {
        Serial.printf("usage: move <X|Y|Z> <+|-> <ms>   (X+/Y+ = max side, Z+ = up, Z- = down)\n");
        return;
    }
    s_home = HOME_NONE;
    s_timed[axis] = true;
    s_stop_at[axis] = s_now + (uint32_t)ms;
    Crane_Axis_move((uint8_t)axis, plus ? CRANE_AXIS_PLUS : CRANE_AXIS_MINUS);
    if (Crane_Axis_is_at_end((uint8_t)axis, plus ? CRANE_AXIS_PLUS : CRANE_AXIS_MINUS)) {
        Serial.printf("already at the end switch. not moving\n");
    }
}

static void cmd_stop(int argc, char **argv) {
    (void)argc;
    (void)argv;
    stop_all_axes();
}

static void cmd_home(int argc, char **argv) {
    (void)argc;
    (void)argv;
    stop_all_axes();
    s_home = HOME_Z;
    Crane_Axis_move(AXIS_Z, CRANE_AXIS_PLUS);
    Serial.printf("homing: Z up, then X- and Y-\n");
}

static void cmd_save(int argc, char **argv) {
    (void)argc;
    (void)argv;
    stop_all_axes();
    bool ok = Crane_Settings_save(s_tuning, sizeof *s_tuning, TUNING_VERSION);
    Serial.printf("save: %s\n", ok ? "ok" : "FAILED");
}

static void cmd_reset(int argc, char **argv) {
    (void)argc;
    (void)argv;
    *s_tuning = DEFAULT_TUNING;
    Crane_ArmUnit_update_config(&s_tuning->arm);
    Serial.printf("reset to defaults (not saved yet. use save)\n");
}

static const Crane_Console_command_t COMMANDS[] = {
    {"status", "status                 switches, buttons, arm, motors", cmd_status},
    {"show", "show                   tuning values", cmd_show},
    {"set", "set <name> <value>     change a tuning value (names: show)", cmd_set},
    {"arm", "arm L|R <us>, arm B <l> <r>   move servo to pulse width", cmd_arm},
    {"open", "open                   open arm (left_open, right_open)", cmd_open},
    {"close", "close                  close arm with grip power", cmd_close},
    {"rest", "rest                   close arm with power 0 (left_rest, right_rest)", cmd_rest},
    {"weaken", "weaken                 try weakening (after close)", cmd_weaken},
    {"move", "move <X|Y|Z> <+|-> <ms>   run a motor (stops at end switch)", cmd_move},
    {"stop", "stop                   stop all motors", cmd_stop},
    {"home", "home                   Z up, then X and Y to origin", cmd_home},
    {"save", "save                   save tuning to flash", cmd_save},
    {"reset", "reset                  back to default tuning (not saved)", cmd_reset},
};

void maintenance_setup(tuning_t *tuning, uint32_t now_ms) {
    s_tuning = tuning;
    s_now = now_ms;
    s_started = now_ms;
    s_driver_on = false;
    s_greeted = false;
    s_home = HOME_NONE;
    Crane_StatusLED_show(COLOR_MAINTENANCE.red, COLOR_MAINTENANCE.green, COLOR_MAINTENANCE.blue);
    // メンテナンスの操作中は爪の信号を出す
    Crane_ArmUnit_signal_on();
    Crane_Console_setup(COMMANDS, sizeof COMMANDS / sizeof COMMANDS[0], "> ");
}

void maintenance_loop(uint32_t now_ms) {
    s_now = now_ms;

    // 電源が落ち着くまで待ってから、モーターを動かせるようにする(命令もそれまで受け付けない)
    if (!s_driver_on && s_now - s_started >= s_tuning->game.driver_wait_ms) {
        Crane_Axis_driver_on();
        s_driver_on = true;
    }
    // PC の端末がつながったら案内を出す
    if (!s_greeted && Serial) {
        s_greeted = true;
        Serial.printf("\nPocketCatcher maintenance mode. type help\n> ");
    }

    // move 命令で指定した時間が経った軸を止める
    for (int i = 0; i < CRANE_AXIS_MAX; i++) {
        if (s_timed[i] && (int32_t)(s_now - s_stop_at[i]) >= 0) {
            s_timed[i] = false;
            Crane_Axis_stop((uint8_t)i);
        }
    }

    // home 命令: Z が上端に着いたら X・Y を原点へ戻し、両方着いたら終える
    if (s_home == HOME_Z && Crane_Axis_is_at_end(AXIS_Z, CRANE_AXIS_PLUS)) {
        Crane_Axis_move(AXIS_X, CRANE_AXIS_MINUS);
        Crane_Axis_move(AXIS_Y, CRANE_AXIS_MINUS);
        s_home = HOME_XY;
    } else if (s_home == HOME_XY && Crane_Axis_is_at_end(AXIS_X, CRANE_AXIS_MINUS) &&
               Crane_Axis_is_at_end(AXIS_Y, CRANE_AXIS_MINUS)) {
        s_home = HOME_NONE;
        Serial.printf("homing: done\n> ");
    }

    if (s_driver_on) Crane_Console_loop();
}
