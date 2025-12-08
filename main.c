#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>

#include "pico/stdlib.h"
#include "src/calibrate.h"
#include "src/eeprom_i2c.h"
#include "src/iuart_lorawan.h"
#include "src/state_machine.h"
#include "src/piezo_sensor.h"
#define LED 22
#define SW0 9




#if 1
int main() {

    // Initialize LED pin
	led_init(LED);

    // Initialize stepper pins & opto sensor
    stepper_motor_init();
	previous_state = gpio_get(OPTO); // Access global calibrate.h

	//Initialize Piezo
	piezo_init();

	//Initialize I2C
	i2c_setup();

	//Initialize UART
	iuart_setup(UART_NR, UART_TX_PIN, UART_RX_PIN, BAUD_RATE);

    // Initialize chosen serial port
    stdio_init_all();
	//clear_all_memory();

	pill_dispenser_sm dispenser;
	dispenser.state = stBoot;

    // Loop forever
    while (true) {
		run_pill_dispenser_sm(&dispenser);
    	sleep_ms(10);
    }
}

#endif

#if 0 //test EEPROM
int main()
{
	stdio_init_all();
	i2c_setup();

	pill_dispenser_sm this_dispenser;

	while (true)
	{
		char test_array [64];
		strcpy(test_array, BOOT_STATUS);
		//int size = strlen(test_array);
		//i2c_write_byte((uint8_t *)test_array,size,0);
		int wr_mem = write_new_entry(BOOT_STATUS,64,0);

		char test_array2 [64];
		strcpy(test_array2, WAIT_STATUS);
		wr_mem = write_new_entry(test_array2,64,wr_mem);

		strcpy(test_array2, CYCLE_3_STATUS);
		wr_mem = write_new_entry(test_array2,64,wr_mem);

		strcpy(test_array2, TURNING_STATUS);
		wr_mem = write_new_entry(test_array2,64,wr_mem);

		strcpy(test_array2, NOT_DISPENSED_STATUS);
		wr_mem = write_new_entry(test_array2,64,wr_mem);

		strcpy(test_array2, OFF_WHEN_TURNING_STATUS);
		wr_mem = write_new_entry(test_array2,64,wr_mem);

		char read_array[64];
		check_latest_state_from_eeprom(&this_dispenser, read_array,0);

		printf("Result: \n");
		printf("This machine state: %s\n", this_dispenser .state);
		printf("Log state: %d\n", this_dispenser.log.state);
		printf("Log position: %d\n", this_dispenser.log.position);
		printf("Log dispensed? - %d\n", this_dispenser.log.pill_dispensed);
		break;


		sleep_ms(1000);
	}



}
#endif
