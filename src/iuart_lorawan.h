//
// Created by Tran Lan Anh on 1.12.2025.
//

#ifndef PILL_DISPENSER_IUART_H
#define PILL_DISPENSER_IUART_H

void iuart_setup(int uart_nr, int tx_pin, int rx_pin, int speed);
int iuart_read(int uart_nr, uint8_t *buffer, int size);
int iuart_write(int uart_nr, const uint8_t *buffer, int size);
int iuart_send(int uart_nr, const char *str);

#endif //PILL_DISPENSER_IUART_H