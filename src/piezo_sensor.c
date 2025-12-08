//
// Created by Tran Lan Anh on 13.11.2025.
//
#include "pico/util/queue.h"
#include "hardware/gpio.h"
#define PIEZO 27
#include "piezo_sensor.h"

#include <stdio.h>

//queue_t events;
uint32_t last_time = 0;
bool piezo_flag = false;
int piezo_previous_state = 0;


bool piezo_detect_falling(void) {
	int piezo_current_state = gpio_get(PIEZO);
	printf("Piezo read: %d", piezo_current_state);
	bool edge = false;
	if (piezo_previous_state == 1 && piezo_current_state == 0) {
		sleep_ms(20);
		edge = true;
	}
	piezo_previous_state = piezo_current_state;
	return edge;
}

bool piezo_callback (void)
{
	uint64_t now = time_us_64();
	printf("Start piezo callback\n");
	while (now - last_time < 3000000)
	{
		printf("Run piezo detect loop");
		if (piezo_detect_falling())
		{
			piezo_flag = true;
		}
	}
	last_time = now;
	return piezo_flag;

	/*
	while (piezo_flag == false)
	{
		printf("Run piezo detect loop");
		if (now - last_time > 80000 && piezo_detect_falling())
		{
			piezo_flag = true;
			last_time = now;
		}
		return piezo_flag;
	}
	*/
}
void piezo_init(void)
{
	//queue_init(&events, sizeof(int), 100);
	gpio_init(PIEZO);
	//gpio_set_dir(PIEZO, GPIO_IN);
	//gpio_pull_up(PIEZO);
	//gpio_set_irq_enabled_with_callback(PIEZO, GPIO_IRQ_EDGE_FALL, true, piezo_callback);
}

/*
void(piezo_callback)(uint gpio, uint32_t event)
{
    if (gpio == PIEZO)
    {

        if ((event & GPIO_IRQ_EDGE_FALL) != 0)
        {
            uint32_t now = time_us_32();
            if (now - last_time >7000)
            {
                piezo_flag = 1;
                queue_try_add(&events, &piezo_flag);
                last_time = now;
            }
        }

    }
}
void piezo_init(void)
{
	//queue_init(&events, sizeof(int), 100);

	gpio_init(PIEZO);
	gpio_set_dir(PIEZO, GPIO_IN);
	//gpio_pull_up(PIEZO);

	//gpio_set_irq_enabled_with_callback(PIEZO, GPIO_IRQ_EDGE_FALL, true, piezo_callback);
}
/* add to the part that wheel is working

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
    }
    else
    {
        printf("No pill detected\n");
    }
    */

/* main part
queue_init(&events, sizeof(int), 100);

gpio_init(PIEZO);
gpio_set_dir(PIEZO, GPIO_IN);
gpio_pull_up(PIEZO);

gpio_set_irq_enabled_with_callback(PIEZO, GPIO_IRQ_EDGE_FALL, true, piezo_callback);

*/