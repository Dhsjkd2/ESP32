#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "utils.h"
// one struct to store all the robot data



typedef struct {
    // Line sensor stuff
    bool is_on_line;
    bool is_out;
    float line_dir;
    float line_dist;
    bool control;
    // localisation
    int32_t self_pos[2];
    // Motors
    float robot_move_dir;
    float robot_move_pwr;
    float x_comp;
    float y_comp;
    bool running;
    // kicker stuff
    bool can_kick_f;
    bool can_kick_b;
    // gyro
    float yaw_offset;
    float yaw;
    float orientation;
    // leds
    uint32_t desired_colour;
    float desired_threshold; // line sensor threshold
    // dribbler
    float dribbler_dc;
    // target goal
    bool target_yellow;
    // light gates
    bool ball_front;
    bool ball_back;
} current_data_robot_t;

typedef struct {
    int nums_checksum_failed_line;
    int nums_checksum_failed_cam;
    float control_loop_freq_hz;
}robot_diagnostics_t;

typedef struct {
    TimerHandle_t timer;
    bool running;
} robot_timer_t;

extern current_data_robot_t current_robot;
extern SemaphoreHandle_t robot_data_semaphore;
extern _Atomic bool reset_flag;
#define MAX_ROBOT_SEM_TIMEOUT_MS 500
#define MAX_CAMERA_CMD_TIMEOUT_MS 500 // 1s for current camera command to expire
#define RD_LOCK if(xSemaphoreTake(robot_data_semaphore, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS))){
#define RD_UNLOCK xSemaphoreGive(robot_data_semaphore);}else{ESP_LOGE("FSM", "Failed to acquire robot data semaphore. Failed in task: %s. Mutex held by: %s", pcTaskGetName(NULL), pcTaskGetName(xSemaphoreGetMutexHolder(robot_data_semaphore)));}
#define ROBOT_STRUCT_INIT_DEFAULT {false, false, 0.0f, 0.0f, false, {0, 0}, 0.0f, 0.0f, 0.0f, 0.0f, false, false, false, 0.0f, 0.0f, 0.0f, 0xFF, 0xFFFFFFFF, -1.0f, true, false, false};

void robot_init(void);
void robot_data_clr(void);
void init_robot_timer(robot_timer_t* pTimer);
void restart_timer(robot_timer_t* pTimer);
void reset_timer(robot_timer_t* pTimer);

#endif