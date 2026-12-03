
#include "fsm_automatic.h"
#include "software_timer.h"

void FSM_Automatic_Init(void) {

    // Khoi tao trang thai AUTO
    auto_state = AUTO_RED_GREEN;

    countdown_way1 = time_red;
    countdown_way2 = time_green;

    // Tao nhip 1 giay bang Software Timer
    SoftwareTimer_Start(
        SOFT_TIMER_AUTO,
        SOFTWARE_TIMER_TICKS_PER_SECOND
    );

    // Trang thai ban dau:
    // Tuyen 1 DO - Tuyen 2 XANH
    TrafficLight_Set(WAY_1, TL_RED);
    TrafficLight_Set(WAY_2, TL_GREEN);
}

// Scheduler goi FSM nay moi 10ms
void FSM_Automatic_Run(void) {

    // Chi xu ly khi du 1 giay
    if (!SoftwareTimer_IsExpired(SOFT_TIMER_AUTO)) {
        return;
    }

    // Bat dau dem cho giay tiep theo
    SoftwareTimer_Start(
        SOFT_TIMER_AUTO,
        SOFTWARE_TIMER_TICKS_PER_SECOND
    );

    // Giam thoi gian cua hai tuyen
    if (countdown_way1 > 0U) {
        countdown_way1--;
    }

    if (countdown_way2 > 0U) {
        countdown_way2--;
    }

    switch (auto_state) {

        // -----------------------------------------
        // TUYEN 1 DO - TUYEN 2 XANH
        // -----------------------------------------
        case AUTO_RED_GREEN:

            if (countdown_way2 == 0U) {

                auto_state = AUTO_RED_YELLOW;
                countdown_way2 = time_yellow;

                TrafficLight_Set(WAY_1, TL_RED);
                TrafficLight_Set(WAY_2, TL_YELLOW);
            }
            break;

        // -----------------------------------------
        // TUYEN 1 DO - TUYEN 2 VANG
        // -----------------------------------------
        case AUTO_RED_YELLOW:

            if (countdown_way2 == 0U) {

                auto_state = AUTO_GREEN_RED;

                countdown_way1 = time_green;
                countdown_way2 = time_red;

                // Dam bao tuyen 2 DO truoc
                // khi tuyen 1 bat XANH
                TrafficLight_Set(WAY_2, TL_RED);
                TrafficLight_Set(WAY_1, TL_GREEN);
            }
            break;

        // -----------------------------------------
        // TUYEN 1 XANH - TUYEN 2 DO
        // -----------------------------------------
        case AUTO_GREEN_RED:

            if (countdown_way1 == 0U) {

                auto_state = AUTO_YELLOW_RED;
                countdown_way1 = time_yellow;

                TrafficLight_Set(WAY_1, TL_YELLOW);
                TrafficLight_Set(WAY_2, TL_RED);
            }
            break;

        // -----------------------------------------
        // TUYEN 1 VANG - TUYEN 2 DO
        // -----------------------------------------
        case AUTO_YELLOW_RED:

            if (countdown_way1 == 0U) {

                auto_state = AUTO_RED_GREEN;

                countdown_way1 = time_red;
                countdown_way2 = time_green;

                // Dam bao tuyen 1 DO truoc
                // khi tuyen 2 bat XANH
                TrafficLight_Set(WAY_1, TL_RED);
                TrafficLight_Set(WAY_2, TL_GREEN);
            }
            break;

        default:
            FSM_Automatic_Init();
            break;
    }
}
