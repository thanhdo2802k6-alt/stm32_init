#include "fsm_tuning.h"
#include "button.h"
#include "fsm_automatic.h"
#include "traffic_light.h"
#include "software_timer.h"

#define A_SECOND_HOLD_UP (500U / BUTTON_SCAN_MS)
#define TUNING_FEEDBACK_TIMER 2
#define TUNING_FEEDBACK_TICKS (1500U / BUTTON_SCAN_MS)

static ButtonState modeButtonState;
static ButtonState upButtonState;
static ButtonState setButtonState;
static ButtonState downButtonState;

static uint8_t setting_duration_red;
static uint8_t setting_duration_amber;
static uint8_t setting_duration_green;
static TuningFeedback tuning_feedback = TUNING_FEEDBACK_NONE;

static void update_setting_countdown(void);

static void clear_tuning_feedback(void)
{
    tuning_feedback = TUNING_FEEDBACK_NONE;
    setTimer(TUNING_FEEDBACK_TIMER, 0);
}

static void discard_setting_changes(void)
{
    setting_duration_red = duration_red;
    setting_duration_amber = duration_amber;
    setting_duration_green = duration_green;
}

static void advance_setting_mode(void)
{
    clear_tuning_feedback();
    setTimer(6, 0);
    setTimer(7, 0);

    switch (app_mode) {
        case MODE_MANUAL:
            app_mode = MODE_SET_RED;
            break;
        case MODE_SET_RED:
            app_mode = MODE_SET_AMBER;
            break;
        case MODE_SET_AMBER:
            app_mode = MODE_SET_GREEN;
            break;
        case MODE_SET_GREEN:
        default:
            discard_setting_changes();
            app_mode = MODE_NORMAL;
            fsm_automatic_start_current_phase();
            return;
    }

    update_setting_countdown();
    traffic_light_render();
}

static void increase_selected_duration(void)
{
    clear_tuning_feedback();

    switch (app_mode) {
        case MODE_SET_RED:
            if (setting_duration_red < MAX_DURATION_SECONDS) {
                setting_duration_red++;
            } else {
                setting_duration_red = MIN_DURATION_SECONDS;
            }
            break;
        case MODE_SET_AMBER:
            if (setting_duration_amber < MAX_DURATION_SECONDS) {
                setting_duration_amber++;
            } else {
                setting_duration_amber = MIN_DURATION_SECONDS;
            }
            break;
        case MODE_SET_GREEN:
            if (setting_duration_green < MAX_DURATION_SECONDS) {
                setting_duration_green++;
            } else {
                setting_duration_green = MIN_DURATION_SECONDS;
            }
            break;
        default:
            break;
    }

    update_setting_countdown();
}

static void decrease_selected_duration(void)
{
    clear_tuning_feedback();

    switch (app_mode) {
        case MODE_SET_RED:
            if (setting_duration_red > MIN_DURATION_SECONDS) {
                setting_duration_red--;
            } else {
                setting_duration_red = MAX_DURATION_SECONDS;
            }
            break;
        case MODE_SET_AMBER:
            if (setting_duration_amber > MIN_DURATION_SECONDS) {
                setting_duration_amber--;
            } else {
                setting_duration_amber = MAX_DURATION_SECONDS;
            }
            break;
        case MODE_SET_GREEN:
            if (setting_duration_green > MIN_DURATION_SECONDS) {
                setting_duration_green--;
            } else {
                setting_duration_green = MAX_DURATION_SECONDS;
            }
            break;
        default:
            break;
    }

    update_setting_countdown();
}

static void save_selected_duration(void)
{
    if ((uint16_t)setting_duration_red !=
        (uint16_t)setting_duration_green + (uint16_t)setting_duration_amber) {
        tuning_feedback = TUNING_FEEDBACK_INVALID;
        setTimer(TUNING_FEEDBACK_TIMER, (int)TUNING_FEEDBACK_TICKS);
        return;
    }

    duration_red = setting_duration_red;
    duration_amber = setting_duration_amber;
    duration_green = setting_duration_green;
    update_duration = 1U;
    tuning_feedback = TUNING_FEEDBACK_SAVED;
    setTimer(TUNING_FEEDBACK_TIMER, (int)TUNING_FEEDBACK_TICKS);
}

static void update_setting_countdown(void)
{
    uint8_t duration;
    switch (app_mode) {
        case MODE_SET_RED:
            duration = setting_duration_red;
            break;
        case MODE_SET_AMBER:
            duration = setting_duration_amber;
            break;
        case MODE_SET_GREEN:
            duration = setting_duration_green;
            break;
        default:
            return;
    }

    count1 = duration;
    count2 = duration;
}

static ButtonState process_button(ButtonId button, ButtonState buttonState)
{
    switch (buttonState) {
        case BUTTON_RELEASED:
            if (is_button_pressed(button)) {
                switch (button) {
                    case BTN_MODE:
                        advance_setting_mode();
                        break;
                    case BTN_UP:
                        increase_selected_duration();
                        break;
                    case BTN_DOWN:
                        decrease_selected_duration();
                        break;
                    case BTN_SET:
                        save_selected_duration();
                        break;
                    default:
                        break;
                }
                return BUTTON_PRESSED;
            }
            return BUTTON_RELEASED;
        case BUTTON_PRESSED:
            if (!is_button_pressed(button)) {
                return BUTTON_RELEASED;
            }
            else if (is_button_pressed_1s(button)) {
                if (button == BTN_UP) {
                    setTimer(6, (int)A_SECOND_HOLD_UP);
                }
                else if (button == BTN_DOWN) {
                    setTimer(7, (int)A_SECOND_HOLD_UP);
                }
                return BUTTON_PRESSED_MORE_THAN_1_SECOND;
            }
            return BUTTON_PRESSED;
        case BUTTON_PRESSED_MORE_THAN_1_SECOND:
            if (!is_button_pressed(button)) {
                if (button == BTN_UP) {
                    setTimer(6, 0);
                }
                else if (button == BTN_DOWN) {
                    setTimer(7, 0);
                }
                return BUTTON_RELEASED;
            }
            if (button == BTN_UP && isTimerExpired(6)) {
                increase_selected_duration();
                setTimer(6, (int)A_SECOND_HOLD_UP);
            }
            else if (button == BTN_DOWN && isTimerExpired(7)) {
                decrease_selected_duration();
                setTimer(7, (int)A_SECOND_HOLD_UP);
            }
            return BUTTON_PRESSED_MORE_THAN_1_SECOND;
        default:
            return BUTTON_RELEASED;
    }
}

static void fsm_tuning_input_processing(void)
{
    modeButtonState = process_button(BTN_MODE, modeButtonState);
    if (app_mode == MODE_NORMAL || app_mode == MODE_MANUAL) {
        return;
    }
    upButtonState = process_button(BTN_UP, upButtonState);
    downButtonState = process_button(BTN_DOWN, downButtonState);
    setButtonState = process_button(BTN_SET, setButtonState);
}

TuningFeedback fsm_tuning_get_feedback(void)
{
    return tuning_feedback;
}

uint8_t fsm_tuning_get_setting_red(void)
{
    return setting_duration_red;
}

uint8_t fsm_tuning_get_setting_green(void)
{
    return setting_duration_green;
}

uint8_t fsm_tuning_get_setting_amber(void)
{
    return setting_duration_amber;
}

void fsm_tuning_init(void)
{
    app_mode = MODE_SET_RED;
    discard_setting_changes();
    clear_tuning_feedback();

    modeButtonState = is_button_pressed(BTN_MODE) ? BUTTON_PRESSED : BUTTON_RELEASED;
    upButtonState   = is_button_pressed(BTN_UP)   ? BUTTON_PRESSED : BUTTON_RELEASED;
    downButtonState = is_button_pressed(BTN_DOWN) ? BUTTON_PRESSED : BUTTON_RELEASED;
    setButtonState  = is_button_pressed(BTN_SET)  ? BUTTON_PRESSED : BUTTON_RELEASED;

    setTimer(6, 0);
    setTimer(7, 0);

    update_setting_countdown();
    traffic_light_render();
}

void fsm_tuning_run(void)
{
    if (tuning_feedback != TUNING_FEEDBACK_NONE &&
        isTimerExpired(TUNING_FEEDBACK_TIMER)) {
        tuning_feedback = TUNING_FEEDBACK_NONE;
    }

    fsm_tuning_input_processing();

    if (app_mode == MODE_NORMAL || app_mode == MODE_MANUAL) {
        return;
    }

    traffic_light_render();
    update_setting_countdown();
}
