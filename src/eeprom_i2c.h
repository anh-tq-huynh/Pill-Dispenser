//
// Created by Anh Huynh on 2.12.2025.
//

#ifndef PILL_DISPENSER_EEPROM_H
#define PILL_DISPENSER_EEPROM_H

#include "hardware/i2c.h"

#define EEPROM_LIMIT 4096 //max 64 pages
#define MAX_START 1984
#define START_EEPROM 0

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
void reset_i2c (void);
void i2c_setup (void);
int read_all_entries(uint8_t *array, int rd_mem_addr);
int write_new_entry(const char *array, int write_size, int wr_mem_addr);
int i2c_write_byte(const uint8_t *src, int payload_size, int wr_mem_addr);
int i2c_read_byte(uint8_t *dest, int read_size, int rd_mem_addr);

#endif //PILL_DISPENSER_EEPROM_H