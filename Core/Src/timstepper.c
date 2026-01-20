
#include "timstepper.h"
#include "main.h"
#include "tim.h"
#include <math.h>

#define TIM2_TICK_HZ 2000U //2KHz
#define DEADBAND_SPS 5

typedef enum direction {
    FORWARD,
    BACKWARD,
    STOPPED,
    HOLDING
} DIRECTION;

const ui8 steptable[8] = {0b1000, 0b1100, 0b0100, 0b0110, 0b0010, 0b0011, 0b0001, 0b1001};
//0b(PhaseA, PhaseB, PhaseC, PhaseD) | ex. B+C ON would be 0b0110

volatile DIRECTION Direction = FORWARD;
DIRECTION Prev_Direction = FORWARD;
volatile ui8 current_step_idx = 0;
bool is_motor_dir_toggled = false;
volatile i32 desired_speed_int;

bool is_near(float x, float y, float tolerance)
{
    if (fabsf(x - y) < tolerance) { return true; }
    return false;
}

void output_phase_state(ui8 state)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, (state & 0b1000) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, (state & 0b0100) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, (state & 0b0010) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, (state & 0b0001) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void toggle_absolute_motor_dir(void) //toggles between +rps/sps being clockwise or counter clockwise
{
    is_motor_dir_toggled = !is_motor_dir_toggled;
}

void stepper_stop(void)
{
    Prev_Direction = Direction;
    Direction = STOPPED;
    HAL_TIM_Base_Stop_IT(&htim2);
    output_phase_state(0);
    HAL_TIM_GenerateEvent(&htim2, TIM_EVENTSOURCE_UPDATE);
}

void stepper_start(void)
{
    Direction = Prev_Direction;
    TIM2->CNT = 0;
    HAL_TIM_Base_Start_IT(&htim2);
    HAL_TIM_GenerateEvent(&htim2, TIM_EVENTSOURCE_UPDATE);
}

void stepper_hold(void) //Stops the interrupt, but not the timer
{
    Prev_Direction = Direction;
    Direction = HOLDING;
    HAL_NVIC_DisableIRQ(TIM2_IRQn);
    HAL_TIM_GenerateEvent(&htim2, TIM_EVENTSOURCE_UPDATE);
}
void stepper_unhold(void) //restarts the interrupt, but not the timer
{
    Direction = Prev_Direction;
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
    HAL_TIM_GenerateEvent(&htim2, TIM_EVENTSOURCE_UPDATE);
}

void set_vel_steps_per_sec(float sps)
{
    // if (Direction == FORWARD && sps < 0) { Direction = BACKWARD; sps *= -1.0; } //Handle Direction
    // else if (Direction == BACKWARD && sps > 0) { Direction = FORWARD; }

    if (sps < 0) { sps *= -1.0; } //Handle Direction
    ui32 arr_val = (ui32)(TIM2_TICK_HZ / sps);
    if ((arr_val - 1) < 0) { arr_val = 0; } //Clamp to range 0-65535 in a way that is closer to what user wants
    else if ((arr_val - 1) > 0xFFFFUL) { arr_val = 0xFFFFUL; } // ex. if they put sps more than the max, spin at the max speed
    else { arr_val--; } //arr_val is 1 less than the period in cycles
    desired_speed_int = (i32)sps;
    __HAL_TIM_SET_AUTORELOAD(&htim2, arr_val);

}

void set_vel_rotations_per_sec(float rps)
{
    set_vel_steps_per_sec(2048 * rps);
}

void set_vel_rads_per_sec(float rps)
{
    set_vel_steps_per_sec(rps * 2048 / (2 * 3.1415));
}

void stepper_tick(void)
{
    ui8 intermediate;
    if (Direction == FORWARD && !is_motor_dir_toggled)
    {
        intermediate = current_step_idx + 1;
        if (intermediate > 7) { intermediate = 0; }
        current_step_idx = intermediate;
    }
    else 
    {
        intermediate = current_step_idx - 1;
        if (intermediate > 7) { intermediate = 7; } //unsigned subtraction. If it goes from 0->-1, it will become 255 (255 > 7)
        current_step_idx = intermediate;
    }
    output_phase_state(steptable[current_step_idx]);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        if ((ui32)desired_speed_int > DEADBAND_SPS) { stepper_tick(); }
    }
}
