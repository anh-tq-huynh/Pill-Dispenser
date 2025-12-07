//
// Created by baotr on 12/03/2025.
//
#include "calibrate.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "hardware/i2c.h"

#include "state_machine.h"
/*
void run_pill_dispenser_sm(pill_dispenser_sm *smi){
    switch (smi->state) {
    case stBoot:
        //read status from EEPROM
        //join LORAWAN
        //send LORAWAN "Boot"
        LogEntry log;
        //eeprom_read_log(&log); //Q thay function đọc của Q zô đây nha
        if (check_recalibration(&log))
        {
            //Send LoRaWAN: "power off during turning"
            //Update EEPROM: "calibration done".
            recalibration_process(&log);
            smi->state = stWaitForStartButton;
        }
        else
        {
            //Update EEPROM: "wait for calibration".
            printf("No need to recalibration");
            smi->state = stWaitForCalibrationButton;
        }
        break;
    case stWaitForCalibrationButton:
        while (!gpio_get(SW0))
        {
            printf("Blinking! %u\r\n", ++count);
            gpio_put(led_pin, true);
            sleep_ms(500);
            gpio_put(led_pin, false);
            sleep_ms(500);
        }
        smi->state = stCalibrating;
        break;
    case stCalibrating: //đoạn này có nên tính tới trường hợp calibrate fail thì quay lại stWaitForCalirationButton ko?
        //Update EEPROM: "calibrating".
        //Send LoRaWAN: "calibrating".
        calibration_process();
        //Update EEPROM: "calibration done".
        smi->state = stWaitForStartButton;
        break;
    case stWaitForStartButton:
        gpio_put(led_pin, true);
        if (!gpio_get(SW0))
        {
            // Reset current_round to 1 in EEPROM.
            gpio_put(led_pin, false);
        }
        smi->state = stDispending;
        break;
    case stDispending:
        for (int i = 0; i < 7; i++)
        {
            //Update EEPROM: "round {i}/7 motor is turning".
            //Send LoRaWAN: "round {i}/7 motor is turning".
            dispenser_process();
            sleep_ms(300);
            int flag = 0;
            int count = 0;
            while (queue_try_remove(&events, &flag))
            {
                count ++;
            }
            if (count > 0)
            {
                printf("pill detected (%d falling edges)\n", count);
                //Update EEPROM: "round {current_round}/7 pill dispensed".
                //Send LoRaWAN: "round {current_round}/7 pill dispensed".
            }
            else
            {
                printf("No pill detected\n");
                for (int i = 0; i <5; i++)
                {
                    gpio_put(led_pin, true);
                    sleep_ms(500);
                    gpio_put(led_pin, false);
                    sleep_ms(500);
                }
                //Update EEPROM: "round {current_round}/7 pill not dispensed".
                //Send LoRaWAN: "round {current_round}/7 pill not dispensed".
                //Increment current_round in EEPROM.
            }
        }
        smi->state = stFinishedDispending;
        break;
    case stFinishedDispending:
        //Update EEPROM: "done dispensed process".
        //Send LoRaWAN: "dispenser empty".
        smi->state = stBoot;
        break;
    }
}*/