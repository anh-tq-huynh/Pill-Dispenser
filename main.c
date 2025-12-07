#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>

#include "pico/stdlib.h"
#include "src/calibrate.h"
#include "src/eeprom_i2c.h"
#if 1
int main() {

    const uint led_pin = 22;
    uint count = 0;

    // Initialize LED pin
    gpio_init(led_pin);
    gpio_set_dir(led_pin, GPIO_OUT);

    // Initialize stepper pins
    gpio_init(A_PIN);
    gpio_init(B_PIN);
    gpio_init(C_PIN);
    gpio_init(D_PIN);
    gpio_set_dir(A_PIN, GPIO_OUT);
    gpio_set_dir(B_PIN, GPIO_OUT);
    gpio_set_dir(C_PIN, GPIO_OUT);
    gpio_set_dir(D_PIN, GPIO_OUT);

    // Initialize opto sensor
    gpio_init(OPTO);
    gpio_set_dir(OPTO, GPIO_IN);
    gpio_pull_up(OPTO);
    previous_state = gpio_get(OPTO);  // Access global calibrate.h

    // Initialize chosen serial port
    stdio_init_all();

    // Loop forever
    while (true) {

        // Blink LED
        printf("Blinking! %u\r\n", ++count);
        gpio_put(led_pin, true);
        sleep_ms(1000);
        gpio_put(led_pin, false);
        sleep_ms(1000);
        // Tram's function
        /*
        calibration_process();
        dispenser_process();
        dispenser_reverse_process();
        */
    }
}

#endif

#if 0 //test EEPROM
int main()
{
	stdio_init_all();
	i2c_setup();

	while (true)
	{
		char test_array [64] = "Boot\0";
		//int size = strlen(test_array);
		//i2c_write_byte((uint8_t *)test_array,size,0);
		write_new_entry(test_array,64,0);

		char test_array2 [64] = "Boot2\0";
		write_new_entry(test_array2,64,0);

		char read_array[64];
		read_all_entries((uint8_t *) read_array,0);
		//i2c_read_byte((uint8_t *)read_array,64,0);
		printf("Read: %s\n", read_array);

		sleep_ms(1000);
	}



}
#endif
