#include "fsm_tuning.h"
#include "software_timer.h"
#include <stdint.h>

#define TUNING_BLINK_TICKS 25  // 25 x 10ms = 250ms

uint8_t temp_tuning_value = 0;

static LightState_t current_blink_color = TL_RED;
static uint8_t blink_on = 0;

// Khoi tao che do chinh thoi gian
void FSM_Tuning_Init(void) {
    tuning_state = TUNING_RED;
    current_blink_color = TL_RED;
    temp_tuning_value = time_red;
    blink_on = 0;

    // Huy timer VANG neu roi Manual giua chung
    SoftwareTimer_Stop(SOFT_TIMER_MANUAL_YELLOW);

    // Dam bao khong co hai tuyen cung XANH
    TrafficLight_Set(WAY_1, TL_OFF);
    TrafficLight_Set(WAY_2, TL_RED);

    // Bat dau chu ky nhap nhay
    SoftwareTimer_Start(
        SOFT_TIMER_TUNING_BLINK,
        TUNING_BLINK_TICKS
    );
}

// Dung timer khi thoat che do Tuning
void FSM_Tuning_Exit(void) {
    SoftwareTimer_Stop(SOFT_TIMER_TUNING_BLINK);
    blink_on = 0;
}

// Duoc Scheduler goi moi 10ms
void FSM_Tuning_Run(void) {
    uint16_t candidate_red;

    // 1. BTN2: Chon mau can dieu chinh
    if (Is_Button_Pressed(BTN_INDEX_2)) {

        // Khoi tao lai pha nhap nhay
        blink_on = 0;

        TrafficLight_Set(WAY_1, TL_OFF);
        TrafficLight_Set(WAY_2, TL_RED);

        switch (tuning_state) {

            case TUNING_RED:
                tuning_state = TUNING_YELLOW;
                current_blink_color = TL_YELLOW;
                temp_tuning_value = time_yellow;
                break;

            case TUNING_YELLOW:
                tuning_state = TUNING_GREEN;
                current_blink_color = TL_GREEN;
                temp_tuning_value = time_green;
                break;

            case TUNING_GREEN:
            default:
                tuning_state = TUNING_RED;
                current_blink_color = TL_RED;
                temp_tuning_value = time_red;
                break;
        }

        SoftwareTimer_Start(
            SOFT_TIMER_TUNING_BLINK,
            TUNING_BLINK_TICKS
        );
    }

    // 2. Nhap nhay moi 250ms
    if (SoftwareTimer_IsExpired(SOFT_TIMER_TUNING_BLINK)) {

        blink_on = !blink_on;

        TrafficLight_Set(
            WAY_1,
            blink_on ? current_blink_color : TL_OFF
        );

        // Tuyen 2 luon DO
        TrafficLight_Set(WAY_2, TL_RED);

        SoftwareTimer_Start(
            SOFT_TIMER_TUNING_BLINK,
            TUNING_BLINK_TICKS
        );
    }

    // 3. BTN3: Tang thoi gian, ho tro nhan giu
    uint8_t button3_pressed =
        Is_Button_Pressed(BTN_INDEX_3);

    uint8_t button3_held =
        Is_Button_Held(BTN_INDEX_3);

    if (button3_pressed || button3_held) {

        temp_tuning_value++;

        if (temp_tuning_value > 99) {
            temp_tuning_value = 1;
        }
    }

    // 4. BTN4: Luu thoi gian
    if (Is_Button_Pressed(BTN_INDEX_4)) {

        switch (tuning_state) {

            case TUNING_RED:
                if (temp_tuning_value >= 1 &&
                    temp_tuning_value <= 99 &&
                    time_yellow >= 1 &&
                    temp_tuning_value > time_yellow) {

                    time_red = temp_tuning_value;
                    time_green = time_red - time_yellow;

                } else {
                    temp_tuning_value = time_red;
                }
                break;

            case TUNING_YELLOW:
                candidate_red =
                    (uint16_t)time_green +
                    (uint16_t)temp_tuning_value;

                if (temp_tuning_value >= 1 &&
                    time_green >= 1 &&
                    candidate_red <= 99) {

                    time_yellow = temp_tuning_value;
                    time_red = (uint8_t)candidate_red;

                } else {
                    temp_tuning_value = time_yellow;
                }
                break;

            case TUNING_GREEN:
                candidate_red =
                    (uint16_t)temp_tuning_value +
                    (uint16_t)time_yellow;

                if (temp_tuning_value >= 1 &&
                    time_yellow >= 1 &&
                    candidate_red <= 99) {

                    time_green = temp_tuning_value;
                    time_red = (uint8_t)candidate_red;

                } else {
                    temp_tuning_value = time_green;
                }
                break;

            default:
                break;
        }
    }
}