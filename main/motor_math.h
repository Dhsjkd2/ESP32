#ifndef MOTOR_MATH_H
#define MOTOR_MATH_H


#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "driver/mcpwm_timer.h"
#include "driver/mcpwm_oper.h"
#include "driver/mcpwm_gen.h"
#include "driver/mcpwm_cmpr.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "utils.h"
#include "statedefs.h"
#include "comms_i2c.h"

// defines
// move motors
#define FREQ_PWM 200000 // need quite a high PWM frequency for desired control scheme, though this is just for future people to understand
#define FREQ_RESOLUTION 80000000
#define MOTORA GPIO_NUM_38
#define MOTORB GPIO_NUM_48
#define MOTORC GPIO_NUM_42
#define MOTORD GPIO_NUM_40
#define SPEED_SIZE sizeof(speeds)
#define PERIOD_TICKS FREQ_RESOLUTION / (FREQ_PWM) // period in ticks
// dribbler motors
#define DRIBBLER_TARGET_FREQ 50 // only need a 50hz signal
// Note: when the minimum pulse width (high for this time) is reached, the speed is at a minimum and vice versa is true for maximum PW as well
#define MIN_PW 1000 // in microseconds
#define MAX_PW 2000 // in microseconds
#define DRIBBLER_PIN GPIO_NUM_3
#define DRIBBLER_RESOLUTION 1000000
#define DRIBBLER_TICKS 20000
// these are defined to prevent overheating, given in dc %
#define MIN_DRIBBLER_SPEED 20
#define MAX_DRIBBLER_SPEED 70
#define DRIBBLER_MIN_MS  1.0f
#define DRIBBLER_MAX_MS  2.0f

#define DRIBBLER_DELAY_MS
#define ARM_TIME 500
//useful macros
#define PW_TO_DC(X) (X / (1/DRIBBLER_TARGET_FREQ)) * 100
#define CONSTRAIN(x, low, high) ((x < low) ? low: (x > high) ? high: x)
#define SMOOTHSTEP(t) (t * t * (3.0f - 2.0f * t)) // t is the time constant, must be invoked like SMOOTHSTEP(CONSTRAIN(x, 0, 1))
// lower bound inclusive, upperbound exclusive (needed for infamously good motor maths formula :3)
#define ISBETWEEN(LOW, HIGH, X) (( LOW < X || LOW == X) ? ((X < HIGH) ? true: false): false)
// are calculated by compiler which will be very fast for use :3
#define DELAYRCMS (uint32_t) 50 // used for the SMA to map to the correct value for smoothstep
#define DEGTORAD M_PI/180.0f
#define RADTODEG 180.0f/M_PI
#define PLACEHOLDER NULL
#define MOTORS_BRAKE(x) speeds_clr(x);
#define MOTOR_BRAKE_DIR -1.0f
#define MAP(IN_LOW, IN_HIGH, OUT_LOW, OUT_HIGH, VAL) ((((VAL-IN_LOW) * (OUT_HIGH-OUT_LOW)) / ((IN_HIGH-IN_LOW))) + OUT_LOW)
#define CORRECTION_RATE 0.7
#define M_ANGLE 35
// external functions


// yaw must be in degrees
void motors_init();
void move_motors(void); // just a wrapper for setting the motor speeds to the actual generator
void move_polar(float direction, float pwr, float orientation);
void move_vector(float x, float y, float yaw, float line_dir, bool lctrl);
void control(float* speedsBuffer, size_t size);
void line_control(float line_dir, float* speeds, size_t size);
void update_speeds(float* pMtrSpeeds); // used for unit tests
void speeds_clr(float orientation); // clears the speeds to a default value, used for braking

// The ESC functions will also be implemented here. (Very similar)
// Will use group_id = 1 (other MPCWM block)
// Note: the dribbler only needs a 50hz signal
void dribbler_init(void); // basically the servo.attach() function, but custom :3
void set_dribbler_speed(float dc); // just a decorator over the set pwm


#endif