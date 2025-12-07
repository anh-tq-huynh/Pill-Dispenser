//
// Created by baotr on 11/14/2025.
//
#include "calibrate.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "hardware/i2c.h"


//global variable - be careful when implementing code together
int current_step = 0;
int average_steps; //define first, it will be calculated in calibration process
bool calibrated = false;
int previous_state; //define first, initialize in main

const uint stepper_pins[PIN_AMOUNT] = {A_PIN, B_PIN, C_PIN, D_PIN};
const int sequences[SEQUENCES_AMOUNT][PIN_AMOUNT] = {
    {1,0,0,0},
    {1,1,0,0},
    {0,1,0,0},
    {0,1,1,0},
    {0,0,1,0},
    {0,0,1,1},
    {0,0,0,1},
    {1,0,0,1}
};


//moving the motor
void set_coils(int step) {
    for (int i = 0; i < PIN_AMOUNT; i++) {
        gpio_put(stepper_pins[i], sequences[step][i]);
    }
}

//dir = 1 -> rotate 1 step clockwise, = -1 -> rotate 1 step counterclockwise
void step(int direction) {
    if (direction == 1) {
        current_step = (current_step + 1) % SEQUENCES_AMOUNT;
    }
    if (direction == -1) {
        current_step = (current_step - 1 + SEQUENCES_AMOUNT) % SEQUENCES_AMOUNT;
    }
    if (direction != 1 && direction != -1) {
        return;
    }
    set_coils(current_step);
    sleep_ms(SMALL_DEBOUNCE_TIME);
}

bool detect_falling(void) {
    int current_state = gpio_get(OPTO);
    bool edge = false;
    if (previous_state == 1 && current_state == 0) {
        sleep_ms(20);
        edge = true;
    }
    previous_state = current_state;
    return edge;
}

bool detect_rising(void) {
    int current_state = gpio_get(OPTO);
    bool edge = false;
    if (previous_state == 0 && current_state == 1) {
        sleep_ms(DEBOUNCE_TIME);
        edge = true;
    }
    previous_state = current_state;
    return edge;
}

//including pre-process (rotate until meeting the falling edge) and 3 full rounds
void calibration_process(void) {
    bool edge_detected = false;
    int step_count = 0;
    do {
        step(1);
        edge_detected = detect_falling();
        sleep_ms(SMALL_DEBOUNCE_TIME);
        step_count++;
    } while (!edge_detected && step_count < MAX_STEPS);

    if (step_count >= MAX_STEPS) {
        printf("Error: Initial max steps exceed.\n");
        return;
    }

    printf("Falling edge is detected.\n");

    int counts[CALIB_TIMES];

    for (int i = 0; i < CALIB_TIMES;) {
        int count = 0;

        bool rising_detected = false;

        while (!rising_detected && count < MAX_STEPS) {
            step(1);
            rising_detected = detect_rising();
            sleep_ms(SMALL_DEBOUNCE_TIME);
            count++;
        }
        if (count >= MAX_STEPS) {
            printf("Error: Max steps exceeded waiting for rising.\n");
            return;
        }

        edge_detected = false;
        while (!edge_detected && count < MAX_STEPS) {
            step(1);
            bool potential_edge = detect_falling();
            sleep_ms(SMALL_DEBOUNCE_TIME);
            count++;
            if (potential_edge) {
               edge_detected = true;
            }
        }
        if (count >= MAX_STEPS) {
            printf("Error: Max steps exceeded during calibration.\n");
        }

        counts[i] = count;
        printf("Falling edge is detected.\n");
        printf("Round %d: %d steps.\n", i+1, count);
        i++;
        sleep_ms(SMALL_DEBOUNCE_TIME);
    }

    average_steps = ((counts[0] + counts[1] + counts[2]) / 3);
    printf("Average steps: %d\n", average_steps);
    calibrated = true;
}

void dispenser_process(void) {
    int total_steps = (average_steps / SEQUENCES_AMOUNT); //this equal to run 1 (1 tray on the motor)
    //for loop to rotating total_steps clockwise
    for (int i = 0; i < total_steps; i++) {
        step(1);
    }
}

void dispenser_reverse_process(void) {
    int total_steps = (average_steps / SEQUENCES_AMOUNT);
    //for loop to rotating total_steps counter clockwise
    for (int i = 0; i < total_steps; i++) {
        step(-1);
    }
}

/*
void eeprom_read_log(LogEntry *log)
{
    log->state = eeprom_read_byte(LOG_START);
    log->position = eeprom_read_byte(LOG_START + 1);
    log->position = eeprom_read_byte(LOG_START + 1);
}
*/

bool check_recalibration(LogEntry *log)
{
    if (log == NULL) {
        printf("Error: Log is NULL\n");
        return false;
    }
    //boot
    if (log->state == 0)
    {
        printf("Status: boot\n");
        return false;
    }

    if (log->state == 1)
    {
        printf("Current round: %d\n", log->position);

        if (log->position == 7)
        {
            if (log->pill_dispensed)
            {
                printf("Status: last pill has already dispensed\n");
                return false;
            }
            else
            {
                printf("Status: last pill didn't dispense\n");
                return true;
            }
        }
        else
        {
            printf("Status: stop at round %d\n", log->position);
            return true;
        }
    }
    printf("Status: unknown\n");
    return false;
}



void recalibration_process(LogEntry *log)
{
    if (log == NULL) {
        printf("Error: Log is NULL\n");
        return;
    }
    bool edge_detected = false;
    int step_count = 0;
    do {
        step(-1);
        edge_detected = detect_falling();
        sleep_ms(SMALL_DEBOUNCE_TIME);
        step_count++;
    } while (!edge_detected && step_count < MAX_STEPS);
    if (edge_detected)
    {
        printf("Falling edge is detected.\n");
        printf("Now return to the position before power off.\n");
        int turn_back_rounds;
        if (log->pill_dispensed)
        {
            turn_back_rounds = log->position;
        }
        else
        {
            turn_back_rounds = log->position - 1;
        }
        for (int i = 0; i < turn_back_rounds; i++)
        {
            dispenser_process();
        }
        printf("Finish recalibrating!.\n");
    }
    else
    {
        printf("Error: Falling edge not detected within max steps.\n");
    }

}
