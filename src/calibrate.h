#ifndef CALIBRATE_H
#define CALIBRATE_H

#include "pico/stdlib.h"  // Include necessary Pico headers here or in your main
#include "state_machine.h"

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
#define STRLEN 80
#define BUFFER_SIZE 256
#define TIME_OUT 500
#define SCL_pin 17
#define SDA_pin 16
#define EEPROM_ADDRESS 0x50
#define LED_STATE_ADDRESS 32766 //for state and 32767 for not_state
#define LOG_START 0
#define LOG_ENTRY_SIZE 64
#define LOG_ENTRIES 32
#define LOG_MAX_STR_LEN 61 //64-2CRC-1terminator





extern int current_step;
extern int average_steps;
extern bool calibrated;

extern const uint stepper_pins[PIN_AMOUNT];
extern const int sequences[SEQUENCES_AMOUNT][PIN_AMOUNT];
extern int previous_state;

typedef struct pill_dispenser_sm pill_dispenser_sm;
void calibration_process(void);
void dispenser_process(void);
void dispenser_reverse_process(void);
void recalibration_process(pill_dispenser_sm *smi);
void stepper_motor_init (void);


#endif // CALIBRATE_H