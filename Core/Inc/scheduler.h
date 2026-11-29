#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#define SCH_MAX_TASKS       40
#define NO_TASK_ID          0

#include <stdint.h>
#include <main.h>

typedef struct {
    void   (*pTask)(void);   // con trỏ tới hàm task
    uint32_t NextRun;         // deadline tuyệt đối theo bộ đếm tick
    uint32_t Period;          // chu kỳ, 0 = one-shot task
    uint8_t  RunMe;           // cờ báo task đang được dispatch
    uint32_t TaskID;
} sTask;

void     SCH_Init(void);
/* DELAY và PERIOD tính theo tick; giá trị phải nhỏ hơn 2^31 tick. */
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Update(void);          // gọi trong ngắt timer
void     SCH_Dispatch_Tasks(void);  // gọi trong while(1)

#endif /* __SCHEDULER_H__ */
