/*
 * xbee_uart.h
 *
 *  Created on: Nov. 19, 2026
 *      Author: yassine
 */

#ifndef XBEE_UART_H_
#define XBEE_UART_H_
#include <stdint.h>
#include "fsl_common.h"
/* Initialise UART2 sur D11/D12 à 115200 bauds. */
status_t XBEE_UART_Init(void);
/* Envoie une chaîne terminée par \ 0 vers le XBee. */
void XBEE_UART_SendString(const char *text);
/* Attend et lit exactement un octet reçu depuis le XBee. */
status_t XBEE_UART_ReadByte(uint8_t *data);
#endif /* XBEE_UART_H_ */
