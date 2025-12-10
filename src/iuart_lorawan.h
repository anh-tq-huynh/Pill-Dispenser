//
// Created by Tran Lan Anh on 1.12.2025.
//

#ifndef PILL_DISPENSER_IUART_H
#define PILL_DISPENSER_IUART_H

void iuart_setup(int uart_nr, int tx_pin, int rx_pin, int speed);
int iuart_read(int uart_nr, uint8_t *buffer, int size);
int iuart_write(int uart_nr, const uint8_t *buffer, int size);
int iuart_send(int uart_nr, const char *str);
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

void lora_send_message(char* message);
bool lora_join_network();
#endif //PILL_DISPENSER_IUART_H