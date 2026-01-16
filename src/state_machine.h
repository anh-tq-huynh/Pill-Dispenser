//
// Created by baotr on 12/3/2025.
//

#ifndef PILL_DISPENSER_STATE_MACHINE_H
#define PILL_DISPENSER_STATE_MACHINE_H

#include "pico/util/queue.h"
/*Tram's state machine logic
State 0: Boot/Init (new entry point, replaces your state 6)
 - Read status from EEPROM.
 - Join LoRaWAN if not joined (send commands 1-5, retry on fail).
 - Send LoRaWAN: "boot".
 - If last status was "motor is turning" (mid-turn):
 - Check_recalibrate()  # Turn to find opto opening, without dispensing.
    + Send LoRaWAN: "power off during turning".
    + Update EEPROM: "calibration done".
    + Go to State 3.
 -Else:
    + Update EEPROM: "wait for calibration".
    + Go to State 1.


State 1: Wait for Calibration Button
 - Blink LED (e.g., every 500ms).
 - On button press: Go to State 2.

State 2: Calibrating
 - Turn wheel at least one full turn until opto sensor detects opening.
 - Update EEPROM: "calibrating".
 - Send LoRaWAN: "calibrating".
 - On success: Update EEPROM: "calibration done".
 - Go to State 3.

State 3: Calibration Done - Wait for Start Button
 - LED on steady.
 - On button press: Reset current_round to 1 in EEPROM.
 - Go to State 4.

State 4: Dispensing
 - For current_round in 1 to 7:
 - Update EEPROM: "round {current_round}/7 motor is turning".
 - Send LoRaWAN: "round {current_round}/7 motor is turning".
 - Rotate wheel 1/8th turn (one compartment).
 - Wait 30 seconds (timer/delay).
 - Check piezo for falling edge(s) (pill fall time ~3.5cm drop).
 - If pill detected:
   + Update EEPROM: "round {current_round}/7 pill dispensed".
   + Send LoRaWAN: "round {current_round}/7 pill dispensed".
 - Else:
   + Blink LED 5 times.
   + Update EEPROM: "round {current_round}/7 pill not dispensed".
   + Send LoRaWAN: "round {current_round}/7 pill not dispensed".
 - Increment current_round in EEPROM.
 - After 7: Go to State 5.
State 5: Finished Dispensing
 - Update EEPROM: "done dispensed process".
 - Send LoRaWAN: "dispenser empty".
 - Go to State 1.  # Restart cycle.
 */

#include "calibrate.h"
extern bool lorawant_is_connected;
typedef enum {
    stBoot,
    stWaitForCalibrationButton,
	stCheckRecalibration,
    stCalibrating,
	stRecalibrating,
    stWaitForStartButton,
    stDispensing,
    stFinishedDispensing,
} pill_dispenser_st;

typedef struct {
	uint8_t state;
	uint8_t position;
	bool pill_dispensed;
} LogEntry;

typedef struct pill_dispenser_sm {
	pill_dispenser_st state;
	LogEntry log;
	int available_wr_mem;
	int latest_rd_mem;
	int average_step;

} pill_dispenser_sm;

void run_pill_dispenser_sm(pill_dispenser_sm *smi);
void led_init(const int led_pin);
extern queue_t events;

//void set_lights(bool red, bool yellow, bool green);

#endif //PILL_DISPENSER_STATE_MACHINE_H