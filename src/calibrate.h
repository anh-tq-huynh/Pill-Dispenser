#ifndef CALIBRATE_H
#define CALIBRATE_H

#include "pico/stdlib.h"
#include "eeprom_i2c.h"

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


//Fix status report
#define BOOT_STATUS "Boot"
#define START_STATUS "Starting"
#define DONE_STATUS "Done"
#define WAIT_STATUS "Waiting to start"
#define DISPENSING_STATUS "Dispensing"
#define CYCLE_1_STATUS "1/8"
#define CYCLE_2_STATUS "2/8"
#define CYCLE_3_STATUS "3/8"
#define CYCLE_4_STATUS "4/8"
#define CYCLE_5_STATUS "5/8"
#define CYCLE_6_STATUS "6/8"
#define CYCLE_7_STATUS "7/8"
#define TURNING_STATUS "Turning"
#define DISPENSED_STATUS "Dispensed"
#define NOT_DISPENSED_STATUS "Not dispensed"
#define EMPTY_STATUS "The pill slot was empty"
#define OFF_WHEN_TURNING_STATUS "Power off when turning"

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
void recalibration_process(LogEntry *log);


#endif // CALIBRATE_H