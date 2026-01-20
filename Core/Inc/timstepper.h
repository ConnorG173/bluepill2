#ifndef TIMSTEPPER_H
#define TIMSTEPPER_H

#include "cgstd.h"


void stepper_stop(void);
void stepper_start(void);
void toggle_absolute_motor_dir(void);
void set_vel_steps_per_sec(float sps);
void set_vel_rotations_per_sec(float rps);
void set_vel_rads_per_sec(float rps);



#endif