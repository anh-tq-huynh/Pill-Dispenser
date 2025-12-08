
#include "eeprom_i2c.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/unistd.h>

#include "hardware/gpio.h"
#include "pico/time.h"
#include "state_machine.h"

#define SDA_PIN 14
#define SCL_PIN 15
#define I2C_NR i2c1
#define BAUDRATE 100000
#define SLAVE_ADDR 0x50
#define ERASE_SIZE 1

//Functions
bool check_first_char (const uint8_t *array);
bool check_null (const uint8_t *array, int payload_size);
bool check_crc (const uint8_t *array, int payload_size);
void convert_str_to_uint (const char *array_to_convert, uint8_t *converted_array, int payload_size);
int find_position (const char *array);
int get_position_x_page_ahead_from_eeprom( int current_rd_addr,  int page_ahead);
void update_state_after_dispense_check (pill_dispenser_sm *this_dispenser, const char *dispense_status, int current_mem_addr);
int erase_memory (void);
int get_ave_step_x_page_ahead_from_eeprom (const int current_rd_addr, const int page_ahead);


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
	//printf("Array to check: %s \n", array);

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
	/*printf("Memory %d: [", rd_mem_addr);

	for (int i = 0; i < read_size; i++)
	{
		printf("%c ",temp_buffer[i]);
	}
	printf("]\n");*/
	bool read_is_valid = check_read(temp_buffer, read_size);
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
			//printf("Memory %d: %s\n", rd_mem_addr, temp_buffer);
			strcpy((char*) array, (char*) temp_buffer);
			rd_mem_addr = update_addr(rd_mem_addr, PAGE_SIZE);
		}
	} //at this point rd_mem_addr stores the next empty memory slot
	//we want to return the latest read memory
	if (rd_mem_addr > EEPROM_LIMIT)
	{
		rd_mem_addr = EEPROM_LIMIT;
	}

	else if (rd_mem_addr != START_EEPROM)
	{
		rd_mem_addr -= PAGE_SIZE;
	}

	//As the latest state is always "Boot" from the start of the program, we check the value right before it
	//i2c_read_byte(array, PAGE_SIZE,rd_mem_addr - PAGE_SIZE);
	printf("Stop reading at %d\n", rd_mem_addr);
	if (array != NULL)
	{
		printf("\nLast state: %s\n", (char* )array);
	}
	return rd_mem_addr;
}

int write_new_entry(const char *array, int write_size, int wr_mem_addr)
{
	uint8_t to_write[PAGE_SIZE];
	int payload_size = (int) strlen(array);
	convert_str_to_uint(array, to_write, payload_size +1);
	encapsulate_i2c_frame(to_write,payload_size);
	//printf("To write %s\n", to_write);
	/*printf("To write to Memory %d: [", wr_mem_addr);
	for (int i = 0; i < payload_size+3; i++)
	{
		printf("%c ",to_write[i]);
	}
	printf("]\n");*/

	if (wr_mem_addr <= MAX_START)
	{
		i2c_write_byte(to_write,payload_size +3,wr_mem_addr);
		wr_mem_addr = update_addr(wr_mem_addr, PAGE_SIZE);
	}

	else
	{
		printf("Erasing memory\n");
		wr_mem_addr = erase_memory();
		i2c_write_byte(to_write,payload_size +3,wr_mem_addr);
		wr_mem_addr = update_addr(wr_mem_addr, PAGE_SIZE);
	}
	//printf("Next write memory %d\n", wr_mem_addr);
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

int check_latest_state_from_eeprom (pill_dispenser_sm *this_dispenser, char *state_array, int rd_mem_addr)
{
	rd_mem_addr = read_all_entries((uint8_t *)state_array,rd_mem_addr);
	//printf("Array :%s\n", state_array);

	if (strcmp(state_array, BOOT_STATUS) == 0)
	{
		this_dispenser ->state = stWaitForCalibrationButton;
		this_dispenser ->log.position = 1;
		this_dispenser ->log.state = 0;

		return rd_mem_addr + PAGE_SIZE;
	}

	if (strcmp(state_array,WAIT_STATUS) == 0)
	{
		this_dispenser ->state = stWaitForCalibrationButton;
		this_dispenser ->log.state = 0;
		this_dispenser ->log.position = 1;
		return rd_mem_addr + PAGE_SIZE;
	}

	if (strcmp(state_array,START_STATUS) == 0)
	{
		//printf("Start calibrating\n");
		this_dispenser ->state = stWaitForCalibrationButton;
		this_dispenser ->log.state = 0;
		this_dispenser ->log.position = 1;
		return rd_mem_addr + PAGE_SIZE;
	}

	if (strcmp (state_array, DONE_STATUS) == 0)
	{
		this_dispenser ->state = stWaitForStartButton;
		this_dispenser ->log.state = 0;
		this_dispenser ->log.position = 1;
		return rd_mem_addr + PAGE_SIZE;
	}
	if (strcmp(state_array, DISPENSE_WAIT_STATUS) == 0)
	{
		//printf("Waiting to dispense\n");
		this_dispenser ->state = stWaitForStartButton;
		this_dispenser ->log.state = 0;
		this_dispenser ->log.position = 1;
		return rd_mem_addr + PAGE_SIZE;
	}

	if (strcmp(state_array, OFF_WHEN_TURNING_STATUS) == 0)
	{
		//2 cases (Dispensed/Not dispensed/Turning)
		char turning_data[PAGE_SIZE];
		int check_addr = rd_mem_addr - PAGE_SIZE;

		read_an_entry((uint8_t*) turning_data, check_addr);
		//printf("Read: %s", turning_data);

		if (strcmp(turning_data, TURNING_STATUS) == 0)
		{
			int position = get_position_x_page_ahead_from_eeprom(check_addr, 1);
			int ave_step = get_ave_step_x_page_ahead_from_eeprom(rd_mem_addr,2);
			this_dispenser ->log.state = 1;
			this_dispenser ->log.position = position;
			this_dispenser->average_step = ave_step;
			this_dispenser -> log.pill_dispensed = false;
		}
		if (strcmp(turning_data, NOT_DISPENSED_STATUS) == 0|| strcmp(turning_data, DISPENSED_STATUS) == 0 )
		{
			update_state_after_dispense_check(this_dispenser,turning_data,check_addr);
		}
		this_dispenser ->state = stCalibrating;
		return rd_mem_addr + PAGE_SIZE;
	}
	if (strcmp(state_array, DISPENSED_STATUS) == 0 || strcmp(state_array, NOT_DISPENSED_STATUS) == 0)
	{
		update_state_after_dispense_check(this_dispenser,state_array,rd_mem_addr);
		return rd_mem_addr + PAGE_SIZE;
	}
	if (strcmp(state_array, TURNING_STATUS) == 0)
	{
		int position = get_position_x_page_ahead_from_eeprom(rd_mem_addr, 1);
		int ave_step = get_ave_step_x_page_ahead_from_eeprom(rd_mem_addr,2);
		this_dispenser ->log.state = 1;
		this_dispenser ->log.position = position;
		this_dispenser->average_step = ave_step;
		this_dispenser -> log.pill_dispensed = false;
		return rd_mem_addr + PAGE_SIZE;
	}
	if (strcmp(state_array,FINISHED_STATUS) == 0)
	{
		this_dispenser -> state = stBoot;
		return rd_mem_addr + PAGE_SIZE;
	}
	if (find_position(state_array) != 0)
	{
		int position = find_position(state_array);
		int ave_step = get_ave_step_x_page_ahead_from_eeprom(rd_mem_addr,1);
		this_dispenser ->log.state = 1;
		this_dispenser ->log.position = position;
		this_dispenser -> log.pill_dispensed = false;
		this_dispenser ->average_step = ave_step;
		return rd_mem_addr + PAGE_SIZE;
	}
	return -1;
}

void update_state_after_dispense_check (pill_dispenser_sm *this_dispenser, const char *dispense_status, const int current_mem_addr)
{
	int position = get_position_x_page_ahead_from_eeprom(current_mem_addr, 2);
	int ave_step = get_ave_step_x_page_ahead_from_eeprom(current_mem_addr,3);
	this_dispenser ->log.state = 1;
	this_dispenser ->log.position = position;
	this_dispenser ->average_step = ave_step;
	this_dispenser -> log.pill_dispensed = (strcmp(dispense_status, DISPENSED_STATUS) == 0) ? true : false;
}



int get_position_x_page_ahead_from_eeprom(const int current_rd_addr, const int page_ahead)
{
	char cycle_info[PAGE_SIZE];
	int cycle_check_addr = current_rd_addr - PAGE_SIZE * page_ahead;
	i2c_read_byte((uint8_t *)cycle_info, PAGE_SIZE, cycle_check_addr);
	//printf("Position is read at memory %d: %s", cycle_check_addr, cycle_info);
	//printf("Position: %s\n", cycle_info);

	int position = find_position(cycle_info);
	printf("Position in number: %d\n", position);
	return position;
}

int get_ave_step_x_page_ahead_from_eeprom (const int current_rd_addr, const int page_ahead)
{
	char ave_step_info[PAGE_SIZE];
	int ave_step_check_addr = current_rd_addr - PAGE_SIZE * page_ahead;
	i2c_read_byte((uint8_t *)ave_step_info, PAGE_SIZE, ave_step_check_addr);

	return atoi(ave_step_info);
}

int find_position (const char *array)
{

	int size = 8;
	for (int i = 0; i < size; i ++)
	{
		char *cycles[] = {CYCLE_1_STATUS,CYCLE_2_STATUS,CYCLE_3_STATUS,CYCLE_4_STATUS,CYCLE_5_STATUS,CYCLE_6_STATUS,CYCLE_7_STATUS,CYCLE_8_STATUS};
		if (strcmp(array, cycles[i]) == 0)
		{

			return i + 1;
		}
	}
	return 0;
}

int erase_memory (void)
{
	printf("Clearing memory\n");
	//Save the last 256 bytes (4 latest states) and overwrite values into the beginning of memory
	int number_of_states_to_save = 4;
	int rd_state_mem_addr = EEPROM_LIMIT - PAGE_SIZE * number_of_states_to_save;
	int wr_state_mem_addr = START_EEPROM;

	for (int i = 0; i < number_of_states_to_save; i++)
	{
		char state[PAGE_SIZE];
		i2c_read_byte((uint8_t*)state, PAGE_SIZE,rd_state_mem_addr);
		rd_state_mem_addr += PAGE_SIZE;
		wr_state_mem_addr = write_new_entry(state, PAGE_SIZE, wr_state_mem_addr);
	}

	uint8_t clear[ERASE_SIZE] = {0XFF};
	int wr_mem = wr_state_mem_addr;
	for (uint16_t addr = 0; addr <= EEPROM_LIMIT; addr += PAGE_SIZE)
	{
		i2c_write_byte(clear, ERASE_SIZE, wr_mem);
		wr_mem += PAGE_SIZE;
	}
	return wr_state_mem_addr ;
}

void clear_all_memory (void)
{
	uint8_t clear[ERASE_SIZE] = {0XFF};
	int wr_mem = START_EEPROM;
	for (uint16_t addr = 0; addr <= EEPROM_LIMIT; addr += PAGE_SIZE)
	{
		i2c_write_byte(clear, ERASE_SIZE, wr_mem);
		wr_mem += PAGE_SIZE;
	}
}
