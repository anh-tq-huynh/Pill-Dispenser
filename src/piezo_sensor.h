//
// Created by Anh Huynh on 7.12.2025.
//

#ifndef PILL_DISPENSER_PIEZO_SENSOR_H
#define PILL_DISPENSER_PIEZO_SENSOR_H
#include "pico/util/queue.h"

extern queue_t events;
extern uint32_t last_time;
extern bool piezo_flag;
bool piezo_callback (void);
void piezo_init(void);

#endif //PILL_DISPENSER_PIEZO_SENSOR_H