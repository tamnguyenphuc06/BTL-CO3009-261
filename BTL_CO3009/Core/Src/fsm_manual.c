
#include "fsm_manual.h"
#include "software_timer.h"
#include <stdint.h>

ManualState_t manual_state = MANUAL_WAY1_PRIORITY;

void FSM_Manual_Init(void) {
    manual_state = MANUAL_WAY1_PRIORITY;

    // Xoa timer cu khi vao che do Manual
    SoftwareTimer_Stop(SOFT_TIMER_MANUAL_YELLOW);

    // Dua ca hai tuyen ve DO truoc
    TrafficLight_Set(WAY_1, TL_RED);
    TrafficLight_Set(WAY_2, TL_RED);

    // Uu tien tuyen 1
    TrafficLight_Set(WAY_1, TL_GREEN);
}

void FSM_Manual_Run(void) {

    // Doc su kien BTN2.
    // Neu dang pha VANG, bo qua lan nhan moi.
    uint8_t next_pressed = Is_Button_Pressed(BTN_INDEX_2);

    switch (manual_state) {

        case MANUAL_WAY1_PRIORITY:
            if (next_pressed) {

                // Tuyen 1: XANH -> VANG
                TrafficLight_Set(WAY_1, TL_YELLOW);
                TrafficLight_Set(WAY_2, TL_RED);

                // Bat dau dem thoi gian VANG
                SoftwareTimer_Start(
                    SOFT_TIMER_MANUAL_YELLOW,
                    (uint32_t)time_yellow *
                    SOFTWARE_TIMER_TICKS_PER_SECOND
                );

                manual_state = MANUAL_WAY1_YELLOW;
            }
            break;

        case MANUAL_WAY1_YELLOW:
            if (SoftwareTimer_IsExpired(
                    SOFT_TIMER_MANUAL_YELLOW)) {

                // Ket thuc VANG -> DO
                TrafficLight_Set(WAY_1, TL_RED);

                // Sau do moi bat XANH tuyen 2
                TrafficLight_Set(WAY_2, TL_GREEN);

                manual_state = MANUAL_WAY2_PRIORITY;
            }
            break;

        case MANUAL_WAY2_PRIORITY:
            if (next_pressed) {

                // Tuyen 2: XANH -> VANG
                TrafficLight_Set(WAY_2, TL_YELLOW);
                TrafficLight_Set(WAY_1, TL_RED);

                SoftwareTimer_Start(
                    SOFT_TIMER_MANUAL_YELLOW,
                    (uint32_t)time_yellow *
                    SOFTWARE_TIMER_TICKS_PER_SECOND
                );

                manual_state = MANUAL_WAY2_YELLOW;
            }
            break;

        case MANUAL_WAY2_YELLOW:
            if (SoftwareTimer_IsExpired(
                    SOFT_TIMER_MANUAL_YELLOW)) {

                // Ket thuc VANG -> DO
                TrafficLight_Set(WAY_2, TL_RED);

                // Sau do moi bat XANH tuyen 1
                TrafficLight_Set(WAY_1, TL_GREEN);

                manual_state = MANUAL_WAY1_PRIORITY;
            }
            break;

        default:
            FSM_Manual_Init();
            break;
    }
}
