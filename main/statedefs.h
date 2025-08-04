#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include "freertos/FreeRTOS.h"
// one struct to store all the robot data
typedef struct {
    // Line sensor stuff
    bool is_on_line;
    bool is_out;
    float line_dir;
    float line_dist;
    // localisation
    int32_t self_pos[2];
    // Motors
    int16_t robot_move_dir;
    float robot_move_pwr;
    // kicker stuff
    bool can_kick_f;
    bool can_kick_b;
    // gyro
    float yaw;
    // buttons
    uint8_t buttons_mask;
} current_data_robot_t;


extern current_data_robot_t current_robot;
extern SemaphoreHandle_t robot_data_sem;
#define MAX_ROBOT_SEM_TIMEOUT_MS 100
#define RD_LOCK if(xSemaphoreTake(robot_data_sem, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS))){
#define RD_UNLOCK xSemaphoreGive(robot_data_sem);}else{ESP_LOGE("FSM", "Failed to acquire robot data semaphore");}
extern TimerHandle_t robot_timer;

void robot_data_clr(void);

#endif