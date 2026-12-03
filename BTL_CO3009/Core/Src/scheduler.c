#include "scheduler.h"
#include "main.h"
#include <stddef.h>

static sTask SCH_tasks_G[SCH_MAX_TASKS];

static uint8_t current_task_count = 0;
static uint32_t next_task_id = 1;
static volatile uint32_t SCH_pendingTicks = 0;

// Kiem tra ID da ton tai trong hang doi hay chua
static uint8_t SCH_ID_Exists_Locked(uint32_t id) {
    for (uint8_t i = 0; i < current_task_count; i++) {
        if (SCH_tasks_G[i].TaskID == id) {
            return 1;
        }
    }
    return 0;
}

// Tao ID moi, khong phu thuoc vi tri mang
static uint32_t SCH_Generate_ID_Locked(void) {
    uint32_t id;

    do {
        id = next_task_id++;

        if (next_task_id == 0 ||
            next_task_id == SCH_INVALID_TASK_ID) {
            next_task_id = 1;
        }

    } while (
        id == 0 ||
        id == SCH_INVALID_TASK_ID ||
        SCH_ID_Exists_Locked(id)
    );

    return id;
}

// Chen task theo Delay tuong doi
// Ham nay phai duoc goi khi da khoa ngat
static uint8_t SCH_Insert_Locked(
    sTask task,
    uint32_t delay
) {
    if (current_task_count >= SCH_MAX_TASKS) {
        return 0;
    }

    uint8_t index = 0;

    while (index < current_task_count &&
           delay >= SCH_tasks_G[index].Delay) {

        delay -= SCH_tasks_G[index].Delay;
        index++;
    }

    // Dich task sang phai
    for (uint8_t i = current_task_count;
         i > index;
         i--) {

        SCH_tasks_G[i] = SCH_tasks_G[i - 1];
    }

    task.Delay = delay;
    task.RunMe = (delay == 0) ? 1 : 0;

    SCH_tasks_G[index] = task;

    // Dieu chinh Delay tuong doi cua task phia sau
    if (index < current_task_count) {
        SCH_tasks_G[index + 1].Delay -= delay;
    }

    current_task_count++;
    return 1;
}

// Xoa task tai vi tri index
// Chi goi khi da khoa ngat
static void SCH_Delete_At_Locked(uint8_t index) {

    if (index + 1 < current_task_count) {
        SCH_tasks_G[index + 1].Delay +=
            SCH_tasks_G[index].Delay;
    }

    for (uint8_t i = index;
         i + 1 < current_task_count;
         i++) {

        SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    }

    current_task_count--;

    SCH_tasks_G[current_task_count] = (sTask){0};

    if (current_task_count > 0 &&
        SCH_tasks_G[0].Delay == 0) {

        SCH_tasks_G[0].RunMe = 1;
    }
}

// Khoi tao Scheduler
void SCH_Init(void) {

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i] = (sTask){0};
    }

    current_task_count = 0;
    next_task_id = 1;
    SCH_pendingTicks = 0;

    __set_PRIMASK(primask);
}

// O(1): Chi xu ly task dau hang doi
void SCH_Update(void) {

    // Goi trong ngat TIM2 moi 10ms.
    if (SCH_pendingTicks < UINT32_MAX) {
        SCH_pendingTicks++;
    }
}

// Them task, tra ve ID co dinh
uint32_t SCH_Add_Task(
    void (*pFunction)(void),
    uint32_t DELAY,
    uint32_t PERIOD
) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (pFunction == NULL ||
        current_task_count >= SCH_MAX_TASKS) {

        __set_PRIMASK(primask);
        return SCH_INVALID_TASK_ID;
    }

    sTask task = {0};

    task.pTask = pFunction;
    task.Period = PERIOD;
    task.TaskID = SCH_Generate_ID_Locked();

    uint32_t id = task.TaskID;

    SCH_Insert_Locked(task, DELAY);

    __set_PRIMASK(primask);
    return id;
}

// Xoa task bang ID, khong dung index
uint8_t SCH_Delete_Task(uint32_t taskID) {

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (uint8_t i = 0; i < current_task_count; i++) {

        if (SCH_tasks_G[i].TaskID == taskID) {

            SCH_Delete_At_Locked(i);

            __set_PRIMASK(primask);
            return 1;
        }
    }

    __set_PRIMASK(primask);
    return 0;
}

// Thuc thi cac task da san sang
void SCH_Dispatch_Tasks(void) {

    while (1) {

        sTask task = {0};
        uint8_t has_ready_task = 0;

        uint32_t primask = __get_PRIMASK();
        __disable_irq();

        // 1. Uu tien task da den han
        if (current_task_count > 0 &&
            SCH_tasks_G[0].Delay == 0) {

            task = SCH_tasks_G[0];

            // Lay task ra khoi hang doi
            SCH_Delete_At_Locked(0);

            has_ready_task = 1;
        }

        // 2. Neu chua co task san sang,
        //    xu ly mot tick dang cho
        else if (SCH_pendingTicks > 0) {

            SCH_pendingTicks--;

            if (current_task_count > 0 &&
                SCH_tasks_G[0].pTask != NULL) {

                if (SCH_tasks_G[0].Delay > 0) {
                    SCH_tasks_G[0].Delay--;
                }

                if (SCH_tasks_G[0].Delay == 0) {
                    SCH_tasks_G[0].RunMe = 1;
                }
            }
        }

        // 3. Het task va tick can xu ly
        else {
            __set_PRIMASK(primask);
            break;
        }

        __set_PRIMASK(primask);

        // 4. Thuc thi task ngoai vung khoa ngat
        if (has_ready_task) {

            if (task.pTask != NULL) {
                task.pTask();
            }

            // 5. Task tuan hoan duoc them lai
            //    voi ID cu, Period giu nguyen
            if (task.Period > 0) {

                primask = __get_PRIMASK();
                __disable_irq();

                SCH_Insert_Locked(
                    task,
                    task.Period
                );

                __set_PRIMASK(primask);
            }

            // Period = 0: one-shot, khong them lai
        }
    }
}