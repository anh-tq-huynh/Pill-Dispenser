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


typedef struct machine_state
{
	operating_state operating_at;
	turning_state turning_at;
	bool turn_slot_is_empty;
};


#endif //PILL_DISPENSER_EEPROM_H