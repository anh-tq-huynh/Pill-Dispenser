//
// Created by baotr on 12/03/2025.
//
#include "calibrate.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "eeprom_i2c.h"
#include "state_machine.h"
#include "iuart_lorawan.h"
#include "piezo_sensor.h"


#define LED 22
#define SW0 9
#define DISPENSE_TIME_OUT 30000000

bool lorawant_is_connected = false;

void led_init(const int led_pin)
{
	gpio_init(led_pin);
	gpio_set_dir(led_pin, GPIO_OUT);
	gpio_init(SW0);
	gpio_pull_up(SW0);
}

void wait_for_btn_blink(void)
{
	absolute_time_t timeout = make_timeout_time_ms(500);
	while (gpio_get(SW0))
	{
		if (time_reached(timeout))
		{
			gpio_put(LED, !gpio_get(LED));
			timeout = make_timeout_time_ms(500);
		}
		sleep_ms(10);
	}
	gpio_put(LED, false);
}


void wait_for_btn(void)
{
	absolute_time_t timeout = make_timeout_time_ms(500);
	while (gpio_get(SW0))
	{
		if (time_reached(timeout))
		{
			gpio_put(LED, true);
			timeout = make_timeout_time_ms(500);
		}
		sleep_ms(10);
	}
	gpio_put(LED, false);
}

void blink_5_times (void)
{
	for (int i = 0; i <5; i++)
	{
		gpio_put(LED, true);
		sleep_ms(500);
		gpio_put(LED, false);
		sleep_ms(500);
	}
}
bool check_recalibration(const pill_dispenser_sm *smi)
{
	if (smi ->log.state == 0)
	{
		//printf("Status: boot\n");
		return false;
	}

	if (smi ->log.state == 1)
	{
		printf("Current round: %d\n", smi -> log.position);

		if (smi -> log.position == 7)
		{
			if (smi -> log.pill_dispensed)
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
			printf("Status: stop at round %d\n", smi ->log.position);
			return true;
		}
	}
	printf("Status: unknown\n");
	return false;
}

void remove_blank_space (char *to_write,char *to_send_lorawan)
{
	int count = 0;
	for (int i = 0; to_write[i] != '\0'; i++)
	{
		if (to_write[i] == ' '||to_write[i] == '/')
		{
			to_send_lorawan[i] = '_' ;
		}
		else
		{
			to_send_lorawan[i] = to_write[i];
		}
		count++;
	}
	to_send_lorawan[count] = '\0';
	//printf("To send to LoraWan: %s\n", to_send_lorawan);
}
int report_status(char *to_write, int wr_mem)
{
	//send to EEPROM
	printf("[EEPROM] - To send to EEPROM %s\n", to_write);
	char write_buffer[PAGE_SIZE];
	strcpy(write_buffer,to_write);
	wr_mem = write_new_entry(write_buffer,PAGE_SIZE,wr_mem);

	//send to LoraWan
	if (lorawant_is_connected != false)
	{
		char to_send_lorawan[PAGE_SIZE];
		remove_blank_space(to_write, to_send_lorawan);
		printf("[LORA] - To send to LoraWan: %s\n", to_send_lorawan);
		lora_send_message(to_send_lorawan);
	}
	else
	{
		printf("%s\n", to_write);
	}
	return wr_mem;
}

int report_average_step(int average_step, int wr_mem)
{
	char write_buffer[PAGE_SIZE];
	sprintf(write_buffer, "%d", average_step);
	wr_mem = write_new_entry(write_buffer,PAGE_SIZE,wr_mem);
	return wr_mem;
}

void state_boot (pill_dispenser_sm *smi )
{

	//join LORAWAN
	if (!lorawant_is_connected)
	{
		printf("Connecting to LoraWan\n");
		lorawant_is_connected = lora_join_network();
		printf("---------------------------------------------------------\n");
	}

	char state_array[PAGE_SIZE];
	int next_available_mem = check_latest_state_from_eeprom(smi,state_array,START_EEPROM);

	//Write BOOT_STATUS to memory and LoraWan
	printf("Booting program...\n");

	//Update memory address and log state based on the memory
	if (next_available_mem == -1)
	{
		printf("Memory is empty. Starting the program\n");
		smi -> log.state = 0;
		smi -> log.position = 1;
		smi -> available_wr_mem = 0;
		smi -> latest_rd_mem = 0;

		smi -> state = stWaitForCalibrationButton;
	}
	else
	{
		smi -> available_wr_mem = next_available_mem;
		smi -> latest_rd_mem = next_available_mem - PAGE_SIZE;
	}


	smi -> available_wr_mem = report_status(BOOT_STATUS,smi->available_wr_mem);
	//printf("Log position: %d\n", smi ->log.position);
	smi -> state = stCheckRecalibration;
	printf("---------------------------------------------------------\n");

}


void run_pill_dispenser_sm(pill_dispenser_sm *smi){
    switch (smi->state)
    {
	    case stBoot:
    		//Check memory
    		state_boot(smi);
    		break;

    	case stCheckRecalibration:
    		const bool need_recalibration = check_recalibration(smi);
    		if (need_recalibration)
    		{
    			printf("Need recalibrating\n");
    			smi -> state = stRecalibrating;
    		}else
    		{
    			smi -> state = stWaitForCalibrationButton;
    		}
    		break;

    	case stWaitForCalibrationButton:
    		smi -> available_wr_mem = report_status(WAIT_STATUS, smi -> available_wr_mem);
    		printf("\nWait for calibration, press SW0 to continue\n");
    		wait_for_btn_blink();
    		smi -> state = stCalibrating;
    		printf("---------------------------------------------------------\n");
    		break;

    	case stRecalibrating:
    		printf("Re-Calibrating\n");
    		smi -> available_wr_mem = report_status(OFF_WHEN_TURNING_STATUS, smi -> available_wr_mem);
    		average_steps = smi ->average_step;
    		printf("Average steps: %d\n", smi ->average_step);
    		recalibration_process(smi);
    		smi -> state = stDispensing;
    		break;
    	case stCalibrating:
    		printf("Calibrating\n");
    		smi ->available_wr_mem = report_status(START_STATUS, smi -> available_wr_mem);
    		calibration_process();
    		printf("Finished calibrating\n");
    		smi ->available_wr_mem = report_status(DONE_STATUS, smi ->available_wr_mem);
    		smi -> state = stWaitForStartButton;
    		printf("---------------------------------------------------------\n");
    		break;
    	case stWaitForStartButton:
    		printf("\nWaiting to dispense, press SW0 to continue\n");
    		wait_for_btn();
    		smi -> state = stDispensing;
    		printf("---------------------------------------------------------\n");
    		break;
    	case stDispensing:
    		for (int i = smi->log.position ; i < 8; i++)
    		{
    			uint64_t start_time = time_us_64();
    			printf("From %d/7 turning to next slot\n",i);
    			char *cycles[] = {CYCLE_1_STATUS,CYCLE_2_STATUS,CYCLE_3_STATUS,CYCLE_4_STATUS,CYCLE_5_STATUS,CYCLE_6_STATUS,CYCLE_7_STATUS,CYCLE_8_STATUS};
    			smi -> available_wr_mem = report_average_step(average_steps, smi ->available_wr_mem);
    			smi -> available_wr_mem =report_status(cycles[i -1], smi ->available_wr_mem);
    			smi ->available_wr_mem = report_status(TURNING_STATUS, smi ->available_wr_mem);
    			smi -> log.state = 1;
    			smi -> log.position = i;

    			int temp_value;
    			while (!queue_is_empty(&events))
    			{
    				queue_try_remove(&events, &temp_value);
    			}

    			dispenser_process();

    			int flag = 0;
    			int count = 0;
    			while (queue_try_remove(&events, &flag))
    			{
    				count ++;
    			}
    			if (count > 0)
    			{
    				printf("Pill detected \n");
    				smi ->available_wr_mem = report_status(DISPENSED_STATUS, smi ->available_wr_mem);
    				//Update EEPROM: "round {current_round}/7 pill dispensed".
    				//Send LoRaWAN: "round {current_round}/7 pill dispensed".
    			}
    			else
    			{

    				blink_5_times();
    				smi ->available_wr_mem = report_status(NOT_DISPENSED_STATUS, smi ->available_wr_mem);
    				printf("No pill detected\n");
    				//Update EEPROM: "round {current_round}/7 pill not dispensed".
    				//Send LoRaWAN: "round {current_round}/7 pill not dispensed".
    				//Increment current_round in EEPROM.
    			}
    			printf("---------------------------------------------------------\n");
    			uint64_t end_time = time_us_64();
    			uint64_t time_elapsed = end_time-start_time;
    			if (time_elapsed < DISPENSE_TIME_OUT)
    			{
    				sleep_us(DISPENSE_TIME_OUT-time_elapsed);
    			}
    		}

    		smi->state = stFinishedDispensing;
    		break;
    	case stFinishedDispensing:
    		printf("\nFinished the dispensing process, clear memory and restart the program\n");
    		smi ->available_wr_mem = report_status(FINISHED_STATUS, smi ->available_wr_mem);
			clear_all_memory();
    		smi ->state = stBoot;
    		break;
    		/*//Update EEPROM: "done dispensed process".
			//Send LoRaWAN: "dispenser empty".
			smi->state = stBoot;
			break;*/
    }
}