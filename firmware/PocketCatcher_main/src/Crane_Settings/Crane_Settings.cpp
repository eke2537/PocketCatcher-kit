#include "Crane_Settings.h"

#include <Arduino.h>
#include <EEPROM.h>
#include <string.h>

// arduino-pico の EEPROM ライブラリは、フラッシュの最後の 4KB を EEPROM の代わりに使う。
// begin() でフラッシュの中身を RAM に写し、commit() で RAM の中身をフラッシュへ書く。
#define EEPROM_SIZE 4096
#define MAGIC 0x54534350u  // "PCST"

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t crc;  // data の CRC-32
} header_t;

static_assert(sizeof(header_t) + CRANE_SETTINGS_MAX_SIZE <= EEPROM_SIZE, "settings too large");

static bool s_begun;

static void begin_once(void) {
    if (!s_begun) {
        EEPROM.begin(EEPROM_SIZE);
        s_begun = true;
    }
}

static uint32_t crc32(const uint8_t *data, uint32_t size) {
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < size; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

bool Crane_Settings_load(void *data, uint32_t size, uint32_t version) {
    begin_once();
    header_t h;
    EEPROM.get(0, h);
    if (h.magic != MAGIC || h.version != version || h.size != size || size > CRANE_SETTINGS_MAX_SIZE) {
        return false;
    }
    const uint8_t *body = EEPROM.getConstDataPtr() + sizeof h;
    if (crc32(body, size) != h.crc) return false;
    memcpy(data, body, size);
    return true;
}

bool Crane_Settings_save(const void *data, uint32_t size, uint32_t version) {
    if (size > CRANE_SETTINGS_MAX_SIZE) return false;
    begin_once();
    header_t h = {MAGIC, version, size, crc32((const uint8_t *)data, size)};
    EEPROM.put(0, h);
    const uint8_t *bytes = (const uint8_t *)data;
    for (uint32_t i = 0; i < size; i++) {
        EEPROM.write(sizeof h + i, bytes[i]);
    }
    if (!EEPROM.commit()) return false;
    // 書いたものを読み直して確かめる
    uint8_t check[CRANE_SETTINGS_MAX_SIZE];
    return Crane_Settings_load(check, size, version) && memcmp(check, data, size) == 0;
}

void Crane_Settings_erase(void) {
    begin_once();
    header_t h = {0, 0, 0, 0};
    EEPROM.put(0, h);
    EEPROM.commit();
}
