#include "fsm_manual.h"
#include "button.h"
#include "global.h"
#include "traffic_light.h"
#include "fsm_automatic.h"
#include "fsm_tuning.h"

static ButtonState modeButtonState;
static ButtonState upButtonState;
static ButtonState setButtonState;
static ButtonState downButtonState;

static void next_status(void)
{
	switch (status) {
	case PHASE_A_GREEN:
		status = PHASE_A_AMBER;
		break;
	case PHASE_A_AMBER:
		status = PHASE_B_GREEN;
		break;
	case PHASE_B_GREEN:
		status = PHASE_B_AMBER;
		break;
	case PHASE_B_AMBER:
		status = PHASE_A_GREEN;
		break;
	default:
		status = PHASE_A_GREEN;
		break;
	}
	traffic_light_render();
}

static void previous_status(void)
{
	switch (status) {
	case PHASE_A_GREEN:
		status = PHASE_B_AMBER;
		break;
	case PHASE_A_AMBER:
		status = PHASE_A_GREEN;
		break;
	case PHASE_B_GREEN:
		status = PHASE_A_AMBER;
		break;
	case PHASE_B_AMBER:
		status = PHASE_B_GREEN;
		break;
	default:
		status = PHASE_A_GREEN;
		break;
	}
	traffic_light_render();
}

static ButtonState process_button(ButtonId button, ButtonState buttonState)
{
    switch (buttonState) {
        case BUTTON_RELEASED:
            if (is_button_pressed(button)) {
                switch (button) {
                    case BTN_MODE:
                        app_mode = MODE_SET_RED;
                        fsm_tuning_init();
                        break;
                    case BTN_UP:
                        next_status();
                        break;
                    case BTN_DOWN:
                        previous_status();
                        break;
                    case BTN_SET:
                        app_mode = MODE_NORMAL;
                        fsm_automatic_start_current_phase();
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
                return BUTTON_PRESSED_MORE_THAN_1_SECOND;
            }
            return BUTTON_PRESSED;
        case BUTTON_PRESSED_MORE_THAN_1_SECOND:
            if (!is_button_pressed(button)) {
                return BUTTON_RELEASED;
            }
            return BUTTON_PRESSED_MORE_THAN_1_SECOND;
        default:
            return BUTTON_RELEASED;
    }
}

static void fsm_manual_input_processing(void)
{
    modeButtonState = process_button(BTN_MODE, modeButtonState);
    if (app_mode != MODE_MANUAL) {
        return;
    }
    setButtonState = process_button(BTN_SET, setButtonState);
    if (app_mode != MODE_MANUAL) {
        return;
    }
    upButtonState = process_button(BTN_UP, upButtonState);
    downButtonState = process_button(BTN_DOWN, downButtonState);
}

void fsm_manual_init(void)
{
    app_mode = MODE_MANUAL;
    if (status < PHASE_A_GREEN || status > PHASE_B_AMBER) {
        status = PHASE_A_GREEN;
    }

    modeButtonState = is_button_pressed(BTN_MODE) ? BUTTON_PRESSED : BUTTON_RELEASED;
    upButtonState   = is_button_pressed(BTN_UP)   ? BUTTON_PRESSED : BUTTON_RELEASED;
    downButtonState = is_button_pressed(BTN_DOWN) ? BUTTON_PRESSED : BUTTON_RELEASED;
    setButtonState  = is_button_pressed(BTN_SET)  ? BUTTON_PRESSED : BUTTON_RELEASED;

    traffic_light_render();
}

void fsm_manual_run(void)
{
    fsm_manual_input_processing();

    if (app_mode != MODE_MANUAL) {
        return;
    }

    traffic_light_render();
}
