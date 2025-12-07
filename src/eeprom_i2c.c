
#include "eeprom_i2c.h"

#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>

#include "hardware/gpio.h"
#include "pico/time.h"
#include "state_machine.c"

#define SDA_PIN 14
#define SCL_PIN 15
#define I2C_NR i2c1
#define BAUDRATE 100000
#define SLAVE_ADDR 0x50
#define PAGE_SIZE 64


//Fix status report
#define BOOT_STATUS "Boot"
#define START_STATUS "Start calibrating"
#define DONE_STATUS "Done calibrating"
#define WAIT_STATUS "Waiting for calibration"
#define DISPENSE_WAIT_STATUS "Wating to dispense"
#define DISPENSING_STATUS "Dispensing"
#define CYCLE_1_STATUS "1/8"
#define CYCLE_2_STATUS "2/8"
#define CYCLE_3_STATUS "3/8"
#define CYCLE_4_STATUS "4/8"
#define CYCLE_5_STATUS "5/8"
#define CYCLE_6_STATUS "6/8"
#define CYCLE_7_STATUS "7/8"
#define CYCLE_8_STATUS "8/8"
#define TURNING_STATUS "Turning"
#define DISPENSED_STATUS "Dispensed"
#define NOT_DISPENSED_STATUS "Not dispensed"
#define EMPTY_STATUS "The pill slot was empty"
#define OFF_WHEN_TURNING_STATUS "Power off when turning"

//Functions
bool check_first_char (const uint8_t *array);
bool check_null (const uint8_t *array, int payload_size);
bool check_crc (const uint8_t *array, int payload_size);
void convert_str_to_uint (const char *array_to_convert, uint8_t *converted_array, int payload_size);
int find_position (const char *array);


void reset_i2c (void)
{
	//Clock up to 9 cycles
	for (int i = 0; i < 9 ; i++)
	{
		gpio_put(SCL_PIN, 0);
		sleep_us(5);
		gpio_put(SCL_PIN,1);
		sleep_us(5);
	}

	//Create START condition as SDA is high
	gpio_put(SDA_PIN,0);
	sleep_us(5);
	gpio_put(SCL_PIN, 1);
	sleep_us(5);
	gpio_put(SDA_PIN,1);
	sleep_us(5);
}

void i2c_setup (void)
{
	//Initialise
	gpio_init(SCL_PIN);
	gpio_init(SDA_PIN);

	//Memory reset
	reset_i2c();

	//Assign GPIO pins to the I2C
	gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
	gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
	gpio_pull_up(SCL_PIN);
	gpio_pull_up(SDA_PIN);

	i2c_init(I2C_NR,BAUDRATE);
}

int i2c_write_byte(const uint8_t *src, int payload_size, int wr_mem_addr)
{
	uint8_t data_reg[payload_size + 2];
	data_reg[0] = (uint8_t) (wr_mem_addr >> 8);
	data_reg[1] = (uint8_t) (wr_mem_addr);

	int index = 2;
	int src_index = 0;
	for (; index < payload_size + 2; index ++)
	{
		data_reg[index] = src[src_index];
		src_index++;
	}

	int result = i2c_write_blocking(I2C_NR,SLAVE_ADDR,data_reg,payload_size +2,false);

	sleep_ms(10);

	if (result < payload_size)
	{
		return 0;
	}
	return 1;
}


int i2c_read_byte(uint8_t *dest, int read_size, int rd_mem_addr)
{
	uint8_t data_reg[2];
	data_reg[0] = (uint8_t) (rd_mem_addr >> 8);
	data_reg[1] = (uint8_t) rd_mem_addr;

	i2c_write_blocking(I2C_NR, SLAVE_ADDR, data_reg, 2,true);
	int result = i2c_read_blocking(I2C_NR, SLAVE_ADDR, dest,read_size, false);

	if (result < 0 || result < read_size)
	{
		return 0;
	}
	return 1;
}

uint16_t crc16(const uint8_t *data_p, size_t length) {
	uint8_t x;
	uint16_t crc = 0xFFFF;
	while (length--) {
		x = crc >> 8 ^ *data_p++;
		x ^= x >> 4;
		crc = (crc << 8) ^ ((uint16_t) (x << 12)) ^ ((uint16_t) (x << 5)) ^ ((uint16_t) x);
	}
	return crc;
}

int update_addr (int mem_addr, int add_how_much)
{
	int new_mem_addr = mem_addr + add_how_much;
	return new_mem_addr;
}

void encapsulate_i2c_frame (uint8_t *array, int payload_size)
{
	array [payload_size] = '\0';
	uint16_t crc = crc16((uint8_t *)array, payload_size +1);
	uint8_t crc_high_byte = (uint8_t) (crc >>8);
	uint8_t crc_low_byte = (uint8_t) crc;


	array [payload_size + 1] = crc_high_byte;
	array [payload_size + 2] = crc_low_byte;

	//printf("CRC high byte: %u\n", crc_high_byte);
	//printf("CRC low byte: %u\n", crc_low_byte);
}

bool check_read (const char *array, int payload_size)
{
	printf("Array to check: %s [", array);
	for (int i = 0; i < payload_size; i++)
	{
		printf("%u ", array[i]);
	}
	printf("\n]");
	const bool array_not_empty = check_first_char((uint8_t*)array);
	const bool null_exist = check_null((uint8_t*)array, payload_size);
	const bool crc_is_valid = check_crc((uint8_t*)array, payload_size);

	//printf("Array %s is not empty: %d\n",array, array_not_empty);
	//printf("Array %s has null terminator %d\n",array, null_exist);
	//printf("Array %s has valid crc: %d\n", array, crc_is_valid);
	return array_not_empty && null_exist && crc_is_valid;
}

bool check_first_char (const uint8_t *array)
{
	return array[0] != 0xFF;
}

bool check_null (const uint8_t *array, int payload_size)
{

	for (int i = 0; i < payload_size; i++)
	{
		if (array[i] == 0x00)
		{
			return true;
		}
	}
	return false;
}

bool check_crc (const uint8_t *array, int payload_size)
{
	return crc16( (uint8_t*)array, payload_size) == 0;
}

void print_entry (const uint8_t *array)
{
	for (int i = 0; array[i] != 0x00; i++)
	{
		printf("%c", array[i]);
	}
}

bool read_an_entry (uint8_t *array, int rd_mem_addr)
{
	char temp_buffer[PAGE_SIZE];
	i2c_read_byte((uint8_t*)temp_buffer,PAGE_SIZE,rd_mem_addr);

	int read_size = (int) strlen(temp_buffer) + 3;
	//temp_buffer[strlen(temp_buffer)] = '\0';
	printf("Memory %d: [", rd_mem_addr);

	for (int i = 0; i < read_size; i++)
	{
		printf("%u ",temp_buffer[i]);
	}
	printf("]\n");
	bool read_is_valid = check_read(temp_buffer, read_size);

	if (read_is_valid)
	{
		convert_str_to_uint(temp_buffer, array,read_size);
		print_entry(array);
	}
	return read_is_valid;
}

int read_all_entries(uint8_t *array, int rd_mem_addr) //keep reading until invalid entry or full memory (rd_mem_addr == EEPROM_LIMIT)
{
	bool read_is_valid = true;
	uint8_t temp_buffer[PAGE_SIZE];

	while (read_is_valid && rd_mem_addr < EEPROM_LIMIT)
	{
		i2c_read_byte(temp_buffer, PAGE_SIZE,rd_mem_addr);
		read_is_valid = read_an_entry(temp_buffer, rd_mem_addr);
		if (read_is_valid)
		{
			strcpy(array, temp_buffer);
			rd_mem_addr = update_addr(rd_mem_addr, PAGE_SIZE);
		}
	} //at this point rd_mem_addr stores the next empty memory slot
	//we want to return the latest read memory
	if (rd_mem_addr > EEPROM_LIMIT)
	{
		rd_mem_addr = EEPROM_LIMIT;
	}
	else
	{
		rd_mem_addr -= PAGE_SIZE;
	}
	printf("Stop reading at %d\n", rd_mem_addr);
	printf("Current state %s\n", temp_buffer);
	return rd_mem_addr;
}

int write_new_entry(const char *array, int write_size, int wr_mem_addr)
{
	uint8_t to_write[PAGE_SIZE];
	int payload_size = (int) strlen(array);
	convert_str_to_uint(array, to_write, payload_size +1);
	encapsulate_i2c_frame(to_write,payload_size);
	//printf("To write %s\n", to_write);
	printf("To write to Memory %d: [", wr_mem_addr);
	for (int i = 0; i < payload_size+3; i++)
	{
		printf("%u ",to_write[i]);
	}
	printf("]\n");
	i2c_write_byte(to_write,payload_size +3,wr_mem_addr);

	update_addr(wr_mem_addr, PAGE_SIZE);
	if (wr_mem_addr > MAX_START)
	{
		return START_EEPROM;
	}
	return wr_mem_addr; //Return next available memory
}

void convert_uint_to_str (const uint8_t *array_to_convert, char *converted_array, int payload_size)
{
	int i= 0;
	while (i < payload_size)
	{
		converted_array[i] = (char) array_to_convert[i];
		i++;
	}
	converted_array[i] = '\0';
}

void convert_str_to_uint (const char *array_to_convert, uint8_t *converted_array, const int payload_size)
{
	int i = 0;
	while (i < payload_size)
	{
		converted_array[i] = (uint8_t) array_to_convert[i];
		i++;
	}
}

/*typedef struct pill_dispenser_sm {
	pill_dispenser_st state;
	LogEntry log;
	LogEntry - states:
	0 - Not dispensing (boot, wait for button, 1st calibration etc)
	1 - Dispensing
		position: 1,2,3,4,5,6,7,8
		pill_dispensed: true, false

} pill_dispenser_sm;



typedef enum {
	stBoot,
	stWaitForCalibrationButton,
	stCalibrating,
	stWaitForStartButton,
	stDispensing,
	stFinishedDispensing,
} pill_dispenser_st;*/
void check_latest_state_from_eeprom (pill_dispenser_sm *this_dispenser, char *state_array, int rd_mem_addr)
{
	rd_mem_addr = read_all_entries((uint8_t *)state_array,rd_mem_addr);


	if (strcmp(state_array, BOOT_STATUS) == 0)
	{
		printf("Booting\n");
		this_dispenser ->state = stWaitForCalibrationButton;
		this_dispenser ->log.state = 0;
	}

	if (strcmp(state_array,WAIT_STATUS) == 0)
	{
		printf("Waiting for calib button\n");
		this_dispenser ->state = stWaitForCalibrationButton;
		this_dispenser ->log.state = 0;
	}

	if (strcmp(state_array,START_STATUS) == 0)
	{
		printf("Start calibrating\n");
		this_dispenser ->state = stCalibrating;
		this_dispenser ->log.state = 0;
	}
	if (strcmp(state_array, DISPENSE_WAIT_STATUS) == 0)
	{
		printf("Waiting to dispense\n");
		this_dispenser ->state = stWaitForStartButton;
		this_dispenser ->log.state = 0;
	}

	if (strcmp(state_array, OFF_WHEN_TURNING_STATUS) == 0)
	{
		//3 cases (Dispensed/Not dispensed/Turning)
		char check_turning_data[PAGE_SIZE];
		int check_addr = rd_mem_addr - PAGE_SIZE;
		read_an_entry((uint8_t*) check_turning_data, check_addr);


		if (strcmp(check_turning_data, TURNING_STATUS))
		{
			char cycle_info[PAGE_SIZE];
			int cycle_check_addr = check_addr - PAGE_SIZE;
			read_an_entry((uint8_t *)cycle_info, cycle_check_addr);

			int position = find_position(cycle_info);

		}
		this_dispenser ->state = stCalibrating;
	}
}

int find_position (const char *array)
{
	char *cycles[] = {CYCLE_1_STATUS,CYCLE_2_STATUS,CYCLE_3_STATUS,CYCLE_4_STATUS,CYCLE_5_STATUS,CYCLE_6_STATUS,CYCLE_7_STATUS,CYCLE_8_STATUS};
	int size = 8;
	for (int i = 0; i < size; i ++)
	{
		if (strcmp(array, cycles[i]))
		{
			return i + 1;
		}
	}
}
