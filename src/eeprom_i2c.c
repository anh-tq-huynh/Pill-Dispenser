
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
#define START_STATUS "Starting"
#define DONE_STATUS "Done"
#define WAIT_STATUS "Waiting to start"
#define DISPENSING_STATUS "Dispensing"
#define CYCLE_1_STATUS "1/8"
#define CYCLE_2_STATUS "2/8"
#define CYCLE_3_STATUS "3/8"
#define CYCLE_4_STATUS "4/8"
#define CYCLE_5_STATUS "5/8"
#define CYCLE_6_STATUS "6/8"
#define CYCLE_7_STATUS "7/8"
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
	uint16_t crc = crc16((uint8_t *)array, payload_size);
	uint8_t crc_high_byte = (uint8_t) (crc >>8);
	uint8_t crc_low_byte = (uint8_t) crc;

	array [payload_size + 1] = crc_high_byte;
	array [payload_size + 2] = crc_low_byte;
}

bool check_read (const char *array, int payload_size)
{
	const bool array_not_empty = check_first_char((uint8_t*)array);
	const bool null_exist = check_null((uint8_t*)array, payload_size);
	const bool crc_is_valid = check_crc((uint8_t*)array, payload_size);

	return array_not_empty && null_exist && crc_is_valid;
}

bool check_first_char (const uint8_t *array)
{
	return array[0] == 0xFF;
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

	int read_size = (int) strlen(temp_buffer) +1;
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

	while (read_is_valid && rd_mem_addr < EEPROM_LIMIT)
	{
		i2c_read_byte(array, PAGE_SIZE,rd_mem_addr);
		read_is_valid = read_an_entry(array, rd_mem_addr);
		update_addr(rd_mem_addr, PAGE_SIZE);
	}
	if (rd_mem_addr >= EEPROM_LIMIT)
	{
		rd_mem_addr = START_EEPROM;
	}
	return rd_mem_addr; //return the next available memory to read
}

int write_new_entry(const char *array, int write_size, int wr_mem_addr)
{
	uint8_t to_write[PAGE_SIZE];
	int payload_size = (int) strlen(array) +1 ;
	convert_str_to_uint(array, to_write, payload_size);
	encapsulate_i2c_frame(to_write,payload_size);
	printf("To write %s\n", to_write);
	i2c_write_byte(to_write,payload_size,wr_mem_addr);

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

void check_latest_state_from_eeprom ()
