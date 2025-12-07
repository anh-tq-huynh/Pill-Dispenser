//
// Created by Anh Huynh on 2.12.2025.
//

#ifndef PILL_DISPENSER_EEPROM_H
#define PILL_DISPENSER_EEPROM_H

#include "hardware/i2c.h"

#define EEPROM_LIMIT 4096 //max 64 pages
#define MAX_START 4032
#define START_EEPROM 0
#define PAGE_SIZE 64
#include "state_machine.h"

typedef enum operation_state
{
	BOOT,
	CALIBRATE,
	RECALIBRATE,
	WAIT,
	DISPENSING,
	FINISHED,
} operating_state;

typedef struct turning_data
{
	int cycle_no;
	bool pill_is_dispensed;
} turning_state;

/*
typedef struct machine_state
{
	operating_state operating_at;
	turning_state turning_at;
	bool turn_slot_is_empty;
};*/

#define BOOT_STATUS "Boot"
#define START_STATUS "Start calibrating"
#define DONE_STATUS "Done calibrating"
#define WAIT_STATUS "Waiting for calibration"
#define DISPENSE_WAIT_STATUS "Waiting to dispense"
#define DISPENSING_STATUS "Dispensing"
#define CYCLE_1_STATUS "1/8"
#define CYCLE_2_STATUS "2/8"
#define CYCLE_3_STATUS "3/8"
#define CYCLE_4_STATUS "4/8"
#define CYCLE_5_STATUS "5/8"
#define CYCLE_6_STATUS "6/8"
#define CYCLE_7_STATUS "7/8"
#define CYCLE_8_STATUS "8/8"
#define TURNING_STATUS "Turning"
#define DISPENSED_STATUS "Dispensed"
#define NOT_DISPENSED_STATUS "Not dispensed"
#define FINISHED_STATUS "Finished dispensing"
#define OFF_WHEN_TURNING_STATUS "Power off when turning"


void reset_i2c (void);
void i2c_setup (void);
int read_all_entries(uint8_t *array, int rd_mem_addr);
int write_new_entry(const char *array, int write_size, int wr_mem_addr);
int i2c_write_byte(const uint8_t *src, int payload_size, int wr_mem_addr);
int i2c_read_byte(uint8_t *dest, int read_size, int rd_mem_addr);
int check_latest_state_from_eeprom (pill_dispenser_sm *this_dispenser, char *state_array, int rd_mem_addr);
void clear_all_memory (void);

#endif //PILL_DISPENSER_EEPROM_H