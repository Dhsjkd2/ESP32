#ifndef UTILS_H
#define UTILS_H

    #include <stdlib.h>
    #include <inttypes.h>
    #include <math.h>
    #include <stdbool.h>
    #include "freertos/FreeRTOS.h"
    #include "freertos/timers.h"
    #include "driver/gpio.h"
    #include "statedefs.h"
    #include "PID.h"
    #include "esp_log.h"
    // useful constants for orbit
    #define ORBIT_RADIUS_CM 
    #define DIRECTION_SCALE 1.5
    // macros
    #define MOTORS_OFF if(!gpio_get_level(GPIO_NUM_39)){gpio_set_level(GPIO_NUM_39, 0);ESP_LOGI("Motors", "Off");}
    #define MOTORS_ON  if(!gpio_get_level(GPIO_NUM_39)){gpio_set_level(GPIO_NUM_39, 1);ESP_LOGI("Motors", "On");}

    typedef enum {
        PID_ENEMY,
        PID_DEFAULT,
        PID_BALL,
    } pid_target_t;


    // useful functions
    float max_in_arr(float* pX, size_t size);
    float orbit(int ball_dir, int radius, int ball_dist); // left constants as a pointer because havent decided them yet
    void imu_init(void);
    float imu_correction(pid_target_t desired_pid_target, float desired_yaw, float input);
    void reset_yaw(float angle); // to-do

#endif