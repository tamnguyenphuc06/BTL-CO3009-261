
#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define SOFTWARE_TIMER_TICKS_PER_SECOND 100U

typedef enum {
    SOFT_TIMER_AUTO = 0,
    SOFT_TIMER_MANUAL_YELLOW,
    SOFT_TIMER_TUNING_BLINK,
    SOFT_TIMER_COUNT
} SoftwareTimerId_t;

void SoftwareTimer_Init(void);
void SoftwareTimer_Update(void);

void SoftwareTimer_Start(
    SoftwareTimerId_t id,
    uint32_t ticks
);

void SoftwareTimer_Stop(SoftwareTimerId_t id);

uint8_t SoftwareTimer_IsExpired(
    SoftwareTimerId_t id
);

uint32_t SoftwareTimer_GetRemainingTicks(
    SoftwareTimerId_t id
);

#endif /* INC_SOFTWARE_TIMER_H_ */
