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
#include "pico/util/queue.h"

#define LED 22
#define SW0 9

queue_t btn_events;


void btn_callback(uint gpio, uint32_t event_mask)
{
	if (gpio == SW0)
	{
		int value = 1;
		if (!gpio_get(SW0))
		{
			queue_try_add(&btn_events, &value);
		}
	}
}
void led_init(const int led_pin)
{
	gpio_init(led_pin);
	gpio_set_dir(led_pin, GPIO_OUT);
	gpio_init(SW0);
	gpio_pull_up(SW0);
	queue_init(&btn_events, sizeof(int), 1);
	gpio_set_irq_enabled_with_callback(SW0,GPIO_IRQ_EDGE_FALL, true, btn_callback);
}

void wait_for_btn(void)
{
	int btn_value;
	while (queue_is_empty(&btn_events))
	{
		gpio_put(LED, true);
		sleep_ms(500);
		gpio_put(LED, false);
		sleep_ms(500);
	}

	while (queue_try_remove(&btn_events, &btn_value))
	{}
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
		printf("Status: boot\n");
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
	char write_buffer[PAGE_SIZE];
	strcpy(write_buffer,to_write);
	wr_mem = write_new_entry(write_buffer,PAGE_SIZE,wr_mem);

	//send to LoraWan
	char to_send_lorawan[PAGE_SIZE];
	remove_blank_space(to_write, to_send_lorawan);
	lora_send_message(to_send_lorawan);

	return wr_mem;
}

void state_boot (pill_dispenser_sm *smi )
{

	//join LORAWAN
	printf("Connecting to LoraWan\n");
	bool lora_is_connected = false;
	while (lora_is_connected == false)
	{
		lora_is_connected = lora_join_network();
		printf("Lora is connected %d\n", lora_is_connected);
	}
	char state_array[PAGE_SIZE];
	int next_available_mem = check_latest_state_from_eeprom(smi,state_array,START_EEPROM);

	//Write BOOT_STATUS to memory and LoraWan
	printf("Booting program...\n");



	//Update memory address nad log state based on the memory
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
	printf("Log position: %d\n", smi ->log.position);
	smi -> state = stCheckRecalibration;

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
    		printf("\nWait for calibration, press SW0 to continue\n");
    		smi -> available_wr_mem = report_status(WAIT_STATUS, smi -> available_wr_mem);
    		wait_for_btn();
    		smi -> state = stCalibrating;
    		break;

    	case stRecalibrating:
    		printf("Re - Calibrating\n");
    		smi -> available_wr_mem = report_status(OFF_WHEN_TURNING_STATUS, smi -> available_wr_mem);
    		average_steps = 4096;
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
    		break;
    	case stWaitForStartButton:
			printf("\nWaiting to dispense, press SW0 to continue\n");
    		int btn_pressed;
    		while (queue_is_empty(&btn_events))
    		{
    			gpio_put(LED, true);
    			sleep_ms(500);
    		}
    		while (queue_try_remove(&btn_events, &btn_pressed))
    		{}
    		gpio_put(LED, false);
    		smi -> state = stDispensing;
    		break;
    	case stDispensing:
    		for (int i = smi->log.position ; i < 8; i++)
    		{
    			printf("From %d/8 turning to next slot\n",i);
    			char *cycles[] = {CYCLE_1_STATUS,CYCLE_2_STATUS,CYCLE_3_STATUS,CYCLE_4_STATUS,CYCLE_5_STATUS,CYCLE_6_STATUS,CYCLE_7_STATUS,CYCLE_8_STATUS};
				smi -> available_wr_mem = report_status(cycles[i -1], smi ->available_wr_mem);
    			smi ->available_wr_mem = report_status(TURNING_STATUS, smi ->available_wr_mem);
    			smi -> log.state = 1;
    			smi -> log.position = i;
    			//Update EEPROM: "round {i}/7 motor is turning".
    			//Send LoRaWAN: "round {i}/7 motor is turning".
    			dispenser_process();
    			sleep_ms(300);
    			//int flag = 0;
    			//int count = 0;
    			/*while (queue_try_remove(&events, &flag))
    			{
    				count ++;
    			}*/
    			bool pill_dispensed = false;
    			pill_dispensed = piezo_callback();
    			if (pill_dispensed)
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
    		}

    		smi->state = stFinishedDispensing;
    		break;
    	case stFinishedDispensing:
    		printf("Finished the dispensing process, clear memory and restart the program\n");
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