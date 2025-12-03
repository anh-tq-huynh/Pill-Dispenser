#include <stdio.h>
#include "pico/stdlib.h"
#include "src/calibrate.h"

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