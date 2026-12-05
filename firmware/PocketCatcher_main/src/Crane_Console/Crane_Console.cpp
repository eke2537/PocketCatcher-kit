#include "Crane_Console.h"

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>

static const Crane_Console_command_t *s_commands;
static uint8_t s_count;
static const char *s_prompt;
static char s_line[CRANE_CONSOLE_MAX_LINE + 1];
static uint32_t s_length;
static bool s_overflow;

static void print_help(void) {
    Serial.printf("commands:\n");
    Serial.printf("  help\n");
    for (uint8_t i = 0; i < s_count; i++) {
        Serial.printf("  %s\n", s_commands[i].usage);
    }
}

static void run_line(char *line) {
    char *argv[CRANE_CONSOLE_MAX_ARGS];
    int argc = 0;
    char *save = NULL;
    for (char *token = strtok_r(line, " \t", &save); token != NULL && argc < CRANE_CONSOLE_MAX_ARGS;
         token = strtok_r(NULL, " \t", &save)) {
        argv[argc++] = token;
    }
    if (argc == 0) return;

    if (strcmp(argv[0], "help") == 0) {
        print_help();
        return;
    }
    for (uint8_t i = 0; i < s_count; i++) {
        if (strcmp(argv[0], s_commands[i].name) == 0) {
            s_commands[i].run(argc, argv);
            return;
        }
    }
    Serial.printf("unknown command: %s (type help)\n", argv[0]);
}

void Crane_Console_setup(const Crane_Console_command_t *commands, uint8_t count, const char *prompt) {
    s_commands = commands;
    s_count = count;
    s_prompt = prompt;
    s_length = 0;
    s_overflow = false;
}

void Crane_Console_loop(void) {
    while (Serial.available() > 0) {
        int c = Serial.read();
        if (c < 0) return;

        if (c == '\r' || c == '\n') {
            if (c == '\n' && s_length == 0 && !s_overflow) continue;  // CR LF の LF を無視する
            Serial.printf("\n");
            if (s_overflow) {
                Serial.printf("line too long (max %d)\n", CRANE_CONSOLE_MAX_LINE);
            } else {
                s_line[s_length] = '\0';
                run_line(s_line);
            }
            s_length = 0;
            s_overflow = false;
            Serial.printf("%s", s_prompt);
        } else if (c == '\b' || c == 0x7F) {
            if (s_length > 0) {
                s_length--;
                Serial.printf("\b \b");
            }
        } else if (c >= ' ' && c < 0x7F) {
            if (s_length < CRANE_CONSOLE_MAX_LINE) {
                s_line[s_length++] = (char)c;
                Serial.write((uint8_t)c);  // 打った文字を返す(端末に表示するため)
            } else {
                s_overflow = true;
            }
        }
    }
}

bool Crane_Console_read_int(const char *text, int32_t *value) {
    if (text == NULL || *text == '\0') return false;
    char *end = NULL;
    long v = strtol(text, &end, 10);
    if (*end != '\0') return false;
    *value = (int32_t)v;
    return true;
}
