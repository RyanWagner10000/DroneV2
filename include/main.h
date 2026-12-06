/*
 * file: main.h
 * description: header file for main
 * author: Ryan Wagner
 * date: November 10, 2025
 * notes:
 */

#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include "fpu.h"
#include "rcc.h"
#include "gpio.h"
#include "timer2.h"
#include "timer3.h"
#include "timer5.h"
#include "timer10.h"
#include "lsm9ds1.h"
#include "usart.h"
#include "exti.h"
#include "nrf24.h"
#include "bmp388.h"
#include "diskio.h"

typedef struct
{
    uint8_t capacity;
    uint8_t head;
    uint8_t count;
    float sum;
    float *buffer;
} RollingAverage;

typedef struct
{
    union
    {
        int16_t xyz[3];
        uint8_t bytes[6];
    } data;
} AccelGyroData;

typedef struct
{
    float pressure;
    union
    {
        float height;
        uint8_t bytes[4];
    } data;
} BaroData;

typedef enum
{
    RELATIVE_HEIGHT,
    ACCELEROMETER,
    GYROSCOPE,
    RADIO,
    MOTOR_PWM,

} RecordType;

typedef struct __attribute__((packed))
{
    uint32_t time;
    RecordType type;
    uint8_t length;
    uint8_t payload[32];
} Record;

enum CONTROLLER_BUTTON
{
    BUTTON_A = 0,
    BUTTON_B = 1,
    BUTTON_X = 2,
    BUTTON_Y = 3,
    BUTTON_LB = 4,
    BUTTON_RB = 5,
    BUTTON_L3 = 9,
    BUTTON_R3 = 10
};

#endif // MAIN_H