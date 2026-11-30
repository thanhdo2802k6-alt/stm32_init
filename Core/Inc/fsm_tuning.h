

#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_
#include "global.h"
#include "software_timer.h"
#include "traffic_light.h"

typedef enum {
    TUNING_FEEDBACK_NONE = 0,
    TUNING_FEEDBACK_INVALID,
    TUNING_FEEDBACK_SAVED
} TuningFeedback;

void fsm_tuning_init(void);
void fsm_tuning_run(void);
TuningFeedback fsm_tuning_get_feedback(void);
uint8_t fsm_tuning_get_setting_red(void);
uint8_t fsm_tuning_get_setting_green(void);
uint8_t fsm_tuning_get_setting_amber(void);

#endif /* INC_FSM_TUNING_H_ */
