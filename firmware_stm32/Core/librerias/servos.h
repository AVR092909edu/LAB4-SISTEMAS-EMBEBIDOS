/*
 * servos.h
 *
 *  Created on: Apr 8, 2023
 *      Author: Alcides Ramos
 *  Adaptada para el Laboratorio 4: servo SG90 en TIM3_CH1 (PA6), rango 0 a 180 grados.
 */

#ifndef LIBRERIAS_SERVOS_H_
#define LIBRERIAS_SERVOS_H_

#include "main.h"

// limites del pulso en ms (calibrados para el SG90)
#define ser_lim_inf_ms  0.5
#define ser_lim_sup_ms  2.4

// rango de movimiento del servo en grados
#define ser_inf         0.0
#define ser_sup         180.0

// estructura del servo: timer, registro de comparacion y canal PWM
typedef struct {
    TIM_HandleTypeDef *htim;
    volatile uint32_t *ccr;
    uint32_t channel;
} SERVOS;

extern SERVOS SERVO1;

void SERVO_init(SERVOS *servo);
void SERVO_ANG(SERVOS *servo, float posi);

#endif /* LIBRERIAS_SERVOS_H_ */
