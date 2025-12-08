//
// Created by Tran Lan Anh on 3.12.2025.
//

#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>
#include <ctype.h>
#include "pico/stdlib.h"
#include "iuart_lorawan.h"

#include "pico/util/queue.h"
#include "hardware/uart.h"

#define STRLEN 80
#define BUFFER_SIZE 1024
#define DEBOUNCE_TIME 200
#define TIME_OUT 330
#define TIME_JOIN 20000

typedef struct {
	queue_t tx;
	queue_t rx;
	uart_inst_t *uart;
	int irqn;
	irq_handler_t handler;
} uart_t;

void uart_irq_rx(uart_t *u);
void uart_irq_tx(uart_t *u);
void uart0_handler(void);
void uart1_handler(void);

static uart_t *uart_get_handle(int uart_nr);

static uart_t u0 = { .uart = uart0, .irqn = UART0_IRQ, .handler = uart0_handler };
static uart_t u1 = { .uart = uart1, .irqn = UART1_IRQ, .handler = uart1_handler };

// We are using pins 0 and 1, but see the GPIO function select table in the
// datasheet for information on which other pins can be used.
#if 0
#define UART_NR 0
#define UART_TX_PIN 0
#define UART_RX_PIN 1
#else
#define UART_NR 1
#define UART_TX_PIN 4
#define UART_RX_PIN 5
#endif

#define BAUD_RATE 9600

uint32_t timeout_start = 0;
char line_buffer[BUFFER_SIZE];
int line_pos = 0;

bool read_line_time_out(int uart_nr, char *buf, int max_len, uint32_t timeout_ms);

typedef enum
{
    STATE_CONNECTION_MODULE = 0,
    STATE_WAIT_AT_RESPONSE,
    STATE_JOIN_NETWORK,
} state_t;

state_t state = STATE_CONNECTION_MODULE;

typedef enum {
    JOIN_STEP_MODE,
    JOIN_STEP_KEY,
    JOIN_STEP_CLASS,
    JOIN_STEP_PORT,
    JOIN_STEP_JOIN,
} JoinStep_t;

JoinStep_t join_step = JOIN_STEP_MODE;

/*
typedef enum
{
    JOIN_NETWORK,
    SEND_MESSAGE,
} Lora_processing;

Lora_processing processing = JOIN_NETWORK;
*/


bool lora_join_network()
{
    bool final_connected = false;
    while (!final_connected)
    {
        switch (state)
	    {
	    case STATE_CONNECTION_MODULE:
	        iuart_send(UART_NR, "AT\r\n");
	        timeout_start = time_us_32();
	        line_pos = 0;
	        state = STATE_WAIT_AT_RESPONSE;
	        break;
	    case STATE_WAIT_AT_RESPONSE:
	        bool received_at = read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT);
	        if (received_at)
	        {
	            if (strstr(line_buffer, "OK")!= NULL)
	            {
	                printf("Connected to LoRa\n");
	                printf("AT line received: [%s]\n", line_buffer);
	                state = STATE_JOIN_NETWORK;
	            }
        		else
	            {
	                printf("Retry to connect to LoRa\n");
	                state = STATE_CONNECTION_MODULE;
	            }
	        }
	        else
	        {
	            printf("Timing out waiting AT response. Retry to connect to network\n");
	            state = STATE_CONNECTION_MODULE;

	        }
	        break;

	    case STATE_JOIN_NETWORK:
	        switch(join_step)
	        {
	        case JOIN_STEP_MODE:
	            iuart_send(UART_NR, "AT+MODE=LWOTAA\r\n");
	            if (read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT))
	            {

	                if (strstr(line_buffer, "+MODE: ")!= NULL)
	                {
	                    printf("Found MODE: %s\n", line_buffer);
	                    join_step = JOIN_STEP_KEY;
	                }else
	                {

	                    printf("Error: AT+MODE failed: %s\n", line_buffer);
	                }
	            }
	            break;

	    case JOIN_STEP_KEY:
	            iuart_send(UART_NR, "AT+KEY=APPKEY,\"ba41c7739a254ba6e0b4c383e66e553e\"\r\n");
	            if (read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT))
	            {
	                if (strstr(line_buffer, "+KEY: APPKEY")!= NULL)
	                {
	                    printf("Found Key: %s\n", line_buffer);
	                    join_step = JOIN_STEP_CLASS;
	                }else
	                {
	                    printf("Error: AT+KEY failed: %s\n", line_buffer);
	                }
	            }
	            break;

	    case JOIN_STEP_CLASS:
	            iuart_send(UART_NR, "AT+CLASS=A\r\n");
	            if (read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT))
	            {
	                if (strstr(line_buffer, "+CLASS: ")!= NULL)
	                {
	                    join_step = JOIN_STEP_PORT;
	                }else
	                {
	                    printf("Error: AT+KEY failed: %s\n", line_buffer);
	                }
	            }
	            break;

	    case JOIN_STEP_PORT:
	            iuart_send(UART_NR, "AT+PORT=8\r\n");
	            if (read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT))
	            {
	                if (strstr(line_buffer, "+PORT")!= NULL)
	                {
	                    printf("Found Port: %s\n", line_buffer);
	                    join_step = JOIN_STEP_JOIN;
	                }else
	                {
	                    printf("Error: AT+PORT=8 failed: %s\n", line_buffer);
	                }

	            }
	            break;

	    case JOIN_STEP_JOIN:
	            printf("Attempt to connect\n");
	            iuart_send(UART_NR, "AT+JOIN\r\n");
	            bool is_connected = false;
	            while (!is_connected)
	            {
	                read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT);
	                printf(" %s\n", line_buffer);
	                if (strstr(line_buffer, "+JOIN: Joined already")!= NULL)
	                {
	                	is_connected = true;
	                    final_connected = true;

	                }
	            	if (strstr(line_buffer, "+JOIN: Network joined")!= NULL)
	            	{
	            		is_connected = true;
	            		final_connected = true;

	            	}
	                if (strstr(line_buffer, "+JOIN: Join failed")!= NULL)
	                {
	                    printf("Join failed, retry now\n");
	                    join_step = JOIN_STEP_JOIN;
	                	is_connected = false;
	                	final_connected = false;
	                }
	            }
	            break;
	        }
	    }
    }
	return final_connected;
}

void lora_send_message(char* message)
    {
        char send_message[256];
        printf("Sending: %s", send_message);
        snprintf(send_message, sizeof(send_message), "AT+MSG=%s\r\n", message);
        iuart_send(UART_NR, send_message);
        bool connected = false;
        while (!connected)
        {
            read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_JOIN);
            printf(" %s\n", line_buffer);
            if (strstr(line_buffer, "+MSG: Done")!= NULL)
            {
                connected = true;
            }
        }
    }

bool read_line_time_out(int uart_nr, char *buf, int max_len, uint32_t timeout_ms)
    {
        line_pos = 0;
        uint32_t start = time_us_32();

        while (true)
        {
            // check time out
            if ((time_us_32() - start)/1000>timeout_ms)
            {
                buf[line_pos] = '\0';
                return false;
            }

            // check line
            uint8_t ch;
            int read_count = iuart_read(uart_nr, &ch, 1);
            if (read_count == 1)
            {
                if (ch == '\n')
                {
                    buf[line_pos] = 0;
                    return true;
                }
                else if (ch == '\r'){}
                else if (line_pos < max_len-1)
                {
                    buf[line_pos] = ch;
                    line_pos++;
                }
            }
            else
            {
                sleep_ms(1);
            }
        }
    }

static uart_t *uart_get_handle(int uart_nr) {
    return uart_nr ? &u1 : &u0;
}


void iuart_setup(int uart_nr, int tx_pin, int rx_pin, int speed)
{
    uart_t *uart = uart_get_handle(uart_nr);

    // ensure that we don't get any interrupts from the uart during configuration
    irq_set_enabled(uart->irqn, false);

    // allocate space for ring buffers
    queue_init(&uart->rx, 1, 256);
    queue_init(&uart->tx, 1, 256);

    // Set up our UART with the required speed.
    uart_init(uart->uart, speed);

    // Set the TX and RX pins by using the function select on the GPIO
    // See datasheet for more information on function select
    gpio_set_function(tx_pin, GPIO_FUNC_UART);
    gpio_set_function(rx_pin, GPIO_FUNC_UART);

    irq_set_exclusive_handler(uart->irqn, uart->handler);

    // Now enable the UART to send interrupts - RX only
    uart_set_irq_enables(uart->uart, true, false);
    //uart_set_irq_enables(uart->uart, true, true);
    // enable UART0 interrupts on NVIC
    irq_set_enabled(uart->irqn, true);
}

int iuart_read(int uart_nr, uint8_t *buffer, int size)
{
    int count = 0;
    uart_t *u = uart_get_handle(uart_nr);
    while(count < size && !queue_is_empty(&u->rx)) {
        queue_remove_blocking(&u->rx, buffer++);
        ++count;
    }
    return count;
}

int iuart_write(int uart_nr, const uint8_t *buffer, int size)
{
    int count = 0;
    uart_t *u = uart_get_handle(uart_nr);
	for (int i = 0; buffer[i] != '\n'; i++)
	{
		printf("%c",buffer[i]);
	}
    // write data to ring buffer
    while(count < size && !queue_is_full(&u->tx)) {
        queue_add_blocking(&u->tx, buffer++);
        ++count;
    }
    // disable interrupts on NVIC while managing transmit interrupts
    irq_set_enabled(u->irqn, false);
#if 1
    // if transmit interrupt is not enabled we need to enable it and give fifo an initial filling
    if(!(uart_get_hw(u->uart)->imsc & (1 << UART_UARTIMSC_TXIM_LSB))) {
        // enable transmit interrupt
        uart_set_irq_enables(u->uart, true, true);
        // fifo requires initial filling
        uart_irq_tx(u);
    }
#else
    uart_irq_tx(u);
#endif
    // enable interrupts on NVIC
    irq_set_enabled(u->irqn, true);

    return count;
}

int iuart_send(int uart_nr, const char *str)
{
    return iuart_write(uart_nr, (const uint8_t *)str, strlen(str));
}


void uart_irq_rx(uart_t *u)
{
    while(uart_is_readable(u->uart)) {
        uint8_t c = uart_getc(u->uart);
        // ignoring return value for now
        queue_try_add(&u->rx, &c);
    }
}

void uart_irq_tx(uart_t *u)
{
    while(!queue_is_empty(&u->tx) && uart_is_writable(u->uart)) {
        uint8_t c;
        queue_try_remove(&u->tx, &c);
        uart_get_hw(u->uart)->dr = c;
    }
#if 1
    if (queue_is_empty(&u->tx)) {
        // disable tx interrupt if transmit buffer is empty
        uart_set_irq_enables(u->uart, true, false);
    }
#else
    // acknowledge transmit interrupt
    uart_get_hw(u->uart)->icr = (1 << UART_UARTIMSC_TXIM_LSB);
#endif
}

void uart0_handler(void)
{
    uart_irq_rx(&u0);
    uart_irq_tx(&u0);
}

void uart1_handler(void)
{
    uart_irq_rx(&u1);
    uart_irq_tx(&u1);
}

/*int main()
    {
        stdio_init_all();

        printf("Boot\r\n");

        char message[256];

        // setup our own UART
        iuart_setup(UART_NR, UART_TX_PIN, UART_RX_PIN, BAUD_RATE);
        //JOIN LORA
        lora_join_network();
        //send message "abc"
        char* message1 = "hello_world";
        lora_send_message(message1);

        while (true)
        {
            scanf("%s", message);
            //char* message1 = "HelloWorld!";
            lora_send_message(message);
        }
}
*/