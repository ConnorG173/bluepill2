
#include "hcsr04.h"
#include "main.h"
#include "tim.h"

#define HCSR04_MIN_PERIOD_MS 60

typedef enum edgetype {
    RISING,
    FALLING
} edgetype;

volatile ui16 t_rising;
volatile ui16 t_falling;
volatile ui16 t_pulse_width;
volatile edgetype edgetype_curr; //The edge type we are currently looking for
volatile bool distance_ready;
static float distance_last;

void delay_us(ui8 us) //Blocking delay, keep delay time short!
{
    ui16 start = TIM3->CNT;
    while (TIM3->CNT - start < us)
    {
        asm volatile ("nop");
    }
}

float get_hcsr04_distance_cm(void) //This function consumes the latest measurement
{
    if (distance_ready) //Only updates if ready
    {
    if (t_pulse_width < 100 || t_pulse_width > 30000) { return distance_last; } //between 1.7cm and 514cm
    distance_last = (t_pulse_width) * HC04_CM_PER_MICROSEC;
    }
    distance_ready = false;
    return distance_last;
}

bool send_trig_pulse(void) 
{
    static ui32 last_time_triggered;
    if (HAL_GetTick() - last_time_triggered < HCSR04_MIN_PERIOD_MS) { return false; } //need more than 60ms between trigger pulses

    edgetype_curr = RISING;
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim1, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
    distance_ready = false;

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    delay_us(2);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    delay_us(11);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    last_time_triggered = HAL_GetTick();
    return true;
}

bool update_hcsr04_distance(void)
{
    return send_trig_pulse();
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM1) {return;}
    if (htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1) {return;}
    GPIOC->ODR ^= (1 << 13);
    if (edgetype_curr == RISING)
    {
        t_rising = TIM1->CCR1;
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim1, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
        edgetype_curr = FALLING;
    }
    else
    {
        t_falling = TIM1->CCR1;
        t_pulse_width = t_falling - t_rising; //unsigned subtraction handles wrap
        distance_ready = true;
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim1, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
        edgetype_curr = RISING;
        // __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_CC1);
    }
}
