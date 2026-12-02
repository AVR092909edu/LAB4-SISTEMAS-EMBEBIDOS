/*
 * uart.c
 *
 *  Created on: 15/11/2021
 *      Author: Alcides Ramos
 */

#include "uart.h"

// envia un byte
void uartx_write(UART_HandleTypeDef *huart, uint8_t ch)
{
    HAL_UART_Transmit(huart, &ch, 1, 0xffff);
}

// envia un texto terminado en '\0'
void uartx_write_text(UART_HandleTypeDef *huart, const uint8_t *info)
{
    while (*info) uartx_write(huart, *info++);
}
