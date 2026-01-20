#ifndef HCSR04_H
#define HCSR04_H

#include "cgstd.h"

#define HC04_CM_PER_MICROSEC 0.01715f

float get_hcsr04_distance_cm(void);
bool update_hcsr04_distance(void);

#endif