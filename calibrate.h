#ifndef CALIBRATE_H
#define CALIBRATE_H

#include "pico/stdlib.h"  // Include necessary Pico headers here or in your main

#define OPTO 28
#define D_PIN 2
#define C_PIN 3
#define B_PIN 6
#define A_PIN 13

#define DEBOUNCE_TIME 20
#define SMALL_DEBOUNCE_TIME 1
#define MAX_STEPS 5000
#define SEQUENCES_AMOUNT 8
#define CALIB_TIMES 3
#define PIN_AMOUNT 4


extern int current_step;
extern int average_steps;
extern bool calibrated;

extern const uint stepper_pins[PIN_AMOUNT];
extern const int sequences[SEQUENCES_AMOUNT][PIN_AMOUNT];
extern int previous_state;

void calibration_process(void);
void dispenser_process(void);
void dispenser_reverse_process(void);

#endif // CALIBRATE_H