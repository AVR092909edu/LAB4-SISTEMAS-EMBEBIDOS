/*
 * servos.c
 *
 *  Created on: Apr 8, 2023
 *      Author: Alcides Ramos
 *  Adaptada para el Laboratorio 4: servo SG90 en TIM3_CH1 (PA6), rango 0 a 180 grados.
 *  El timer cuenta en microsegundos (PSC = 16-1, ARR = 20000-1 -> 50 Hz).
 */

#include "servos.h"

extern TIM_HandleTypeDef htim3;

SERVOS SERVO1 = {&htim3, &(TIM3->CCR1), TIM_CHANNEL_1};

// inicia el PWM del servo
void SERVO_init(SERVOS *servo)
{
    HAL_TIM_PWM_Start(servo->htim, servo->channel);
}

// lleva el servo al angulo indicado (ser_inf..ser_sup)
void SERVO_ANG(SERVOS *servo, float posi)
{
    float calcu;
    calcu = (ser_lim_sup_ms - ser_lim_inf_ms) / (ser_sup - ser_inf);
    calcu = calcu * (posi - ser_inf);
    calcu = (calcu + ser_lim_inf_ms) * 1000.0;   // ms -> us (ticks del timer)
    *servo->ccr = calcu;
}
