#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "esp_common.h"
#include <stdbool.h>
#include <stddef.h>
#include "i2c_master.h"
#include "ssd1306.h"

#define SSD1306_ADDR 0x3C

/* helper to send control byte + data over I2C */
static bool ssd1306_write_bytes(uint8_t control, const uint8_t *buf, size_t len)
{
    i2c_master_start();
    i2c_master_writeByte((SSD1306_ADDR << 1) | 0); // write mode
    if (!i2c_master_checkAck()) { i2c_master_stop(); return false; }
    i2c_master_writeByte(control); // 0x00 = command, 0x40 = data
    if (!i2c_master_checkAck()) { i2c_master_stop(); return false; }
    for (size_t i = 0; i < len; ++i) {
        i2c_master_writeByte(buf[i]);
        if (!i2c_master_checkAck()) { i2c_master_stop(); return false; }
    }
    i2c_master_stop();
    return true;
}

static bool ssd1306_cmd(uint8_t cmd) { return ssd1306_write_bytes(0x00, &cmd, 1); }
static bool ssd1306_data(const uint8_t *data, size_t len) { return ssd1306_write_bytes(0x40, data, len); }

static void ssd1306_set_pos(uint8_t page, uint8_t col)
{
    ssd1306_cmd(0xB0 | (page & 0x07));
    ssd1306_cmd(0x00 | (col & 0x0F));
    ssd1306_cmd(0x10 | ((col >> 4) & 0x0F));
}

static const uint8_t ssd1306_init_seq[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
    0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12,
    0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
};

static const uint8_t font5x8[96][5] = {
#include "ssd1306_font5x8.inc"
};

void ssd1306_init(void)
{
    for (size_t i = 0; i < sizeof(ssd1306_init_seq); ++i) ssd1306_cmd(ssd1306_init_seq[i]);
}

void ssd1306_clear(void)
{
    static uint8_t zeros[128];
    memset(zeros, 0x00, sizeof(zeros));
    for (uint8_t p = 0; p < 8; p++) {
        ssd1306_set_pos(p, 0);
        ssd1306_data(zeros, sizeof(zeros));
    }
}

void ssd1306_draw_text_xy(int x, int y, const char *s)
{
    int px = x;
    while (*s && px < 128) {
        unsigned char c = (unsigned char)*s++;
        if (c < 32 || c > 127) c = '?';
        const uint8_t *glyph = font5x8[c - 32];
        for (int col = 0; col < 5; ++col) {
            uint8_t col_byte = glyph[col];
            int page = y >> 3;
            int bit_off = y & 7;
            uint8_t lower = (uint8_t)(col_byte << bit_off);
            ssd1306_set_pos(page, px);
            ssd1306_data(&lower, 1);
            if (bit_off && page < 7) {
                uint8_t upper = (uint8_t)(col_byte >> (8 - bit_off));
                ssd1306_set_pos(page + 1, px);
                ssd1306_data(&upper, 1);
            }
            px++;
        }
        uint8_t zero = 0x00;
        int page = y >> 3;
        ssd1306_set_pos(page, px);
        ssd1306_data(&zero, 1);
        if ((y & 7) && page < 7) {
            ssd1306_set_pos(page + 1, px);
            ssd1306_data(&zero, 1);
        }
        px++;
    }
}
