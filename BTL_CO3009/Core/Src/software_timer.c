#include "software_timer.h"

typedef struct {
    uint32_t remaining_ticks;
    uint8_t active;
    uint8_t expired;
} SoftwareTimer_t;

static SoftwareTimer_t timers[SOFT_TIMER_COUNT];

// Kiem tra ID hop le
static uint8_t SoftwareTimer_IsValid(SoftwareTimerId_t id) {
    return ((int)id >= 0 &&
            (int)id < (int)SOFT_TIMER_COUNT) ? 1 : 0;
}

// Khoi tao tat ca timer
void SoftwareTimer_Init(void) {
    for (uint8_t i = 0; i < SOFT_TIMER_COUNT; i++) {
        timers[i].remaining_ticks = 0;
        timers[i].active = 0;
        timers[i].expired = 0;
    }
}

// Duoc Scheduler goi moi 10ms
void SoftwareTimer_Update(void) {
    for (uint8_t i = 0; i < SOFT_TIMER_COUNT; i++) {

        if (timers[i].active == 0) {
            continue;
        }

        if (timers[i].remaining_ticks > 0) {
            timers[i].remaining_ticks--;
        }

        if (timers[i].remaining_ticks == 0) {
            timers[i].active = 0;
            timers[i].expired = 1;
        }
    }
}

// Bat dau hoac khoi dong lai timer
void SoftwareTimer_Start(
    SoftwareTimerId_t id,
    uint32_t ticks
) {
    if (!SoftwareTimer_IsValid(id)) {
        return;
    }

    timers[id].remaining_ticks = ticks;
    timers[id].active = (ticks > 0) ? 1 : 0;
    timers[id].expired = (ticks == 0) ? 1 : 0;
}

// Dung timer va xoa su kien het han
void SoftwareTimer_Stop(SoftwareTimerId_t id) {
    if (!SoftwareTimer_IsValid(id)) {
        return;
    }

    timers[id].remaining_ticks = 0;
    timers[id].active = 0;
    timers[id].expired = 0;
}

// Kiem tra su kien het han
// Tra ve 1 dung mot lan cho moi lan timer het han
uint8_t SoftwareTimer_IsExpired(SoftwareTimerId_t id) {
    if (!SoftwareTimer_IsValid(id)) {
        return 0;
    }

    if (timers[id].expired == 1) {
        timers[id].expired = 0;
        return 1;
    }

    return 0;
}

// Lay so tick con lai, khong thay doi timer
uint32_t SoftwareTimer_GetRemainingTicks(
    SoftwareTimerId_t id
) {
    if (!SoftwareTimer_IsValid(id)) {
        return 0;
    }

    return timers[id].remaining_ticks;
}