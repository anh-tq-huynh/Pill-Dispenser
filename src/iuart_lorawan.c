//
// Created by Tran Lan Anh on 1.12.2025.
//


#include <stdio.h>
#include <string.h>
#include <sys/unistd.h>
#include <ctype.h>
#include "pico/stdlib.h"
#include "iuart_lorawan.h"

#define STRLEN 80
#define BUFFER_SIZE 1024
#define DEBOUNCE_TIME 200
#define TIME_OUT 500
#define TIME_JOIN 20000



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



typedef enum
{
    STATE_CONNECTION_MODULE = 0,
    STATE_WAIT_AT_RESPONSE,
    STATE_JOIN_NETWORK,
    STATE_SEND_MSG,

} state_t;

state_t state = STATE_CONNECTION_MODULE;

typedef enum {
    JOIN_STEP_MODE,
    JOIN_STEP_KEY,
    JOIN_STEP_CLASS,
    JOIN_STEP_PORT,
    JOIN_STEP_JOIN,
    JOIN_SEND_MSG,
} JoinStep_t;

JoinStep_t join_step = JOIN_STEP_MODE;

uint32_t timeout_start = 0;
char line_buffer[BUFFER_SIZE];
int line_pos = 0;

bool read_line_time_out(int uart_nr, char *buf, int max_len, uint32_t timeout_ms);

int main()
{
    // Initialize stdio serial port
    stdio_init_all();

    printf("Boot\r\n");

    // setup our own UART
    iuart_setup(UART_NR, UART_TX_PIN, UART_RX_PIN, BAUD_RATE);

    while (true)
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

                }else
                {
                    printf("Retry to connect to LoRa\n");
                    state = STATE_CONNECTION_MODULE;
                }
            }else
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
                    iuart_send(UART_NR, "AT+KEY=APPKEY,\"F4E1BACE16FF1F084ECC00E3E41287B3\"\r\n");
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
                        read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_JOIN);
                        printf(" %s\n", line_buffer);
                        if (strstr(line_buffer, "+JOIN: Done")!= NULL)
                        {
                            is_connected = true;
                            join_step = JOIN_SEND_MSG;
                        }
                        else if (strstr(line_buffer, "+JOIN: Join failed")!= NULL)
                        {
                            printf("Join failed, retry now\n");
                            join_step = JOIN_STEP_JOIN;

                        }
                    }
                    break;

            case JOIN_SEND_MSG:
                    iuart_send(UART_NR, "AT+MSG=\"test\"\r\n");
                    if (read_line_time_out(UART_NR, line_buffer, BUFFER_SIZE, TIME_OUT))
                    {
                        if (strstr(line_buffer, "+MSG: ")!= NULL)
                        {
                            printf("%s", line_buffer);
                        }else
                        {
                            printf("Error: AT+MSG failed: %s\n", line_buffer);
                        }
                    }
                    break;
                }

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