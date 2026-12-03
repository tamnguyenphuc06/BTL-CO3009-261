
#include "lcd.h"
#include "dht20.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "fsm_automatic.h"
#include "software_timer.h"

#include <stdio.h>
#include <stdint.h>

extern I2C_HandleTypeDef hi2c1;

#define SLAVE_ADDRESS_LCD (0x21 << 1)
#define LCD_I2C_TIMEOUT_MS 5U

static uint8_t lcd_i2c_failed = 0;

// Dien du 16 ky tu de xoa noi dung cu tren LCD
static void lcd_pad_line(char line[17]) {
    uint8_t i = 0;

    while (i < 16 && line[i] != '\0') {
        i++;
    }

    while (i < 16) {
        line[i++] = ' ';
    }

    line[16] = '\0';
}

// Gui lenh dieu khien LCD
void lcd_send_cmd(char cmd) {
    uint8_t data_u, data_l;
    uint8_t data_t[4];

    data_u = ((uint8_t)cmd & 0xF0U);
    data_l = (((uint8_t)cmd << 4) & 0xF0U);

    data_t[0] = data_u | 0x0C;
    data_t[1] = data_u | 0x08;
    data_t[2] = data_l | 0x0C;
    data_t[3] = data_l | 0x08;

    if (HAL_I2C_Master_Transmit(
            &hi2c1,
            SLAVE_ADDRESS_LCD,
            data_t,
            4,
            LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        lcd_i2c_failed = 1;
    }
}

// Gui du lieu len LCD
void lcd_send_data(char data) {
    uint8_t data_u, data_l;
    uint8_t data_t[4];

    data_u = ((uint8_t)data & 0xF0U);
    data_l = (((uint8_t)data << 4) & 0xF0U);

    data_t[0] = data_u | 0x0D;
    data_t[1] = data_u | 0x09;
    data_t[2] = data_l | 0x0D;
    data_t[3] = data_l | 0x09;

    if (HAL_I2C_Master_Transmit(
            &hi2c1,
            SLAVE_ADDRESS_LCD,
            data_t,
            4,
            LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        lcd_i2c_failed = 1;
    }
}

// Khoi tao LCD
void lcd_init(void) {
    lcd_send_cmd(0x33);
    lcd_send_cmd(0x32);
    HAL_Delay(50);

    lcd_send_cmd(0x28);
    HAL_Delay(50);

    lcd_send_cmd(0x01);
    HAL_Delay(50);

    lcd_send_cmd(0x06);
    HAL_Delay(50);

    lcd_send_cmd(0x0C);
    HAL_Delay(50);

    lcd_send_cmd(0x02);
    HAL_Delay(50);

    lcd_send_cmd(0x80);
}

// Gui chuoi ky tu
void lcd_send_string(char *str) {
    while (*str && !lcd_i2c_failed) {
        lcd_send_data(*str++);
    }
}

// Xoa LCD
void lcd_clear_display(void) {
    lcd_send_cmd(0x01);
}

// Di chuyen con tro
void lcd_goto_XY(int row, int col) {
    uint8_t pos_Addr;

    if (row == 1) {
        pos_Addr = 0x80 + col;
    } else {
        pos_Addr = 0xC0 + col;
    }

    lcd_send_cmd(pos_Addr);
}

// ======================================================
// LCD TASK - SCHEDULER GOI MOI 250ms
// ======================================================
void LCD_Task_Run(void) {

    char line1[17];
    char line2[17];

    if (HAL_I2C_IsDeviceReady(
            &hi2c1,
            SLAVE_ADDRESS_LCD,
            1,
            LCD_I2C_TIMEOUT_MS) != HAL_OK) {
        return;
    }

    lcd_i2c_failed = 0;

    // ==================================================
    // DONG 1: TRANG THAI HE THONG
    // ==================================================
    switch (current_mode) {

        // MODE AUTOMATIC
        case MODE_AUTOMATIC:

            switch (auto_state) {

                case AUTO_RED_GREEN:
                    snprintf(line1, sizeof(line1),
                             "A W1:R%02u W2:G%02u",
                             (unsigned)countdown_way1,
                             (unsigned)countdown_way2);
                    break;

                case AUTO_RED_YELLOW:
                    snprintf(line1, sizeof(line1),
                             "A W1:R%02u W2:Y%02u",
                             (unsigned)countdown_way1,
                             (unsigned)countdown_way2);
                    break;

                case AUTO_GREEN_RED:
                    snprintf(line1, sizeof(line1),
                             "A W1:G%02u W2:R%02u",
                             (unsigned)countdown_way1,
                             (unsigned)countdown_way2);
                    break;

                case AUTO_YELLOW_RED:
                    snprintf(line1, sizeof(line1),
                             "A W1:Y%02u W2:R%02u",
                             (unsigned)countdown_way1,
                             (unsigned)countdown_way2);
                    break;

                default:
                    snprintf(line1, sizeof(line1),
                             "AUTO STATE ERROR");
                    break;
            }
            break;

        // MODE MANUAL
        case MODE_MANUAL: {

            uint32_t ticks =
                SoftwareTimer_GetRemainingTicks(
                    SOFT_TIMER_MANUAL_YELLOW
                );

            uint32_t seconds =
                ticks / SOFTWARE_TIMER_TICKS_PER_SECOND;

            // Lam tron len so giay hien thi
            if ((ticks % SOFTWARE_TIMER_TICKS_PER_SECOND) != 0U) {
                seconds++;
            }

            switch (manual_state) {

                case MANUAL_WAY1_PRIORITY:
                    snprintf(line1, sizeof(line1),
                             "MAN W1:G W2:R");
                    break;

                case MANUAL_WAY1_YELLOW:
                    snprintf(line1, sizeof(line1),
                             "MAN W1:Y%02u W2:R",
                             (unsigned)seconds);
                    break;

                case MANUAL_WAY2_PRIORITY:
                    snprintf(line1, sizeof(line1),
                             "MAN W1:R W2:G");
                    break;

                case MANUAL_WAY2_YELLOW:
                    snprintf(line1, sizeof(line1),
                             "MAN W1:R W2:Y%02u",
                             (unsigned)seconds);
                    break;

                default:
                    snprintf(line1, sizeof(line1),
                             "MAN STATE ERROR");
                    break;
            }

            break;
        }

        // MODE TUNING
        case MODE_TUNING:

            switch (tuning_state) {

                case TUNING_RED:
                    snprintf(line1, sizeof(line1),
                             "SET W1:R%02u W2:R",
                             (unsigned)temp_tuning_value);
                    break;

                case TUNING_YELLOW:
                    snprintf(line1, sizeof(line1),
                             "SET W1:Y%02u W2:R",
                             (unsigned)temp_tuning_value);
                    break;

                case TUNING_GREEN:
                    snprintf(line1, sizeof(line1),
                             "SET W1:G%02u W2:R",
                             (unsigned)temp_tuning_value);
                    break;

                default:
                    snprintf(line1, sizeof(line1),
                             "TUNING ERROR");
                    break;
            }

            break;

        // Che do khong hop le
        default:
            snprintf(line1, sizeof(line1),
                     "MODE ERROR");
            break;

    } // KET THUC switch(current_mode)

    // ==================================================
    // DONG 2: NHIET DO VA DO AM DHT20
    // ==================================================

    if (value_x10[0] >= 1000U) {

        snprintf(line2, sizeof(line2),
                 "T:%02u.%u%cC H:100%%",
                 (unsigned)(value_x10[1] / 10U),
                 (unsigned)(value_x10[1] % 10U),
                 0xDF);

    } else {

        snprintf(line2, sizeof(line2),
                 "T:%02u.%u%cC H:%02u.%u%%",
                 (unsigned)(value_x10[1] / 10U),
                 (unsigned)(value_x10[1] % 10U),
                 0xDF,
                 (unsigned)(value_x10[0] / 10U),
                 (unsigned)(value_x10[0] % 10U));
    }

    // ==================================================
    // CAP NHAT LCD
    // ==================================================

    lcd_pad_line(line1);
    lcd_pad_line(line2);

    // Dong 1: Trang thai den
    lcd_goto_XY(1, 0);
    lcd_send_string(line1);

    // Dong 2: Nhiet do va do am
    lcd_goto_XY(2, 0);
    lcd_send_string(line2);
}
