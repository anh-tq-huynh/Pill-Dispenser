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

typedef struct {
    uint8_t state;
    uint8_t position;
	bool pill_dispensed;
} LogEntry;

extern int current_step;
extern int average_steps;
extern bool calibrated;

extern const uint stepper_pins[PIN_AMOUNT];
extern const int sequences[SEQUENCES_AMOUNT][PIN_AMOUNT];
extern int previous_state;

void calibration_process(void);
void dispenser_process(void);
void dispenser_reverse_process(void);
bool check_recalibration(LogEntry *log);
void recalibration_process();


#endif // CALIBRATE_H