#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include "statemachine.h"
#include "kicker.h"
#include "freertos/FreeRTOS"
// one struct to store all the robot data
typedef struct {
    // ball stuff (in degrees and mm)
    bool ball_found;
    bool goal_y_found;
    bool goal_b_found;
    int32_t ball_dir;
    int32_t ball_dir_other;
    int32_t ball_dist;
    int32_t ball_dist_other;
    int32_t ball_field_pos[2];
    // Line sensor stuff
    bool is_on_line;
    bool is_out;
    float line_dir;
    int32_t line_vec[2];
    // localisation
    int32_t self_pos[2];
    // kicker stuff
    bool can_kick_f;
    bool can_kick_b;
    // gyro
    float yaw;
    // bluetooth
    // experimental for now
    bool other_detected;
} current_data_robot_t;


// state safety stuff
extern current_data_robot_t current_robot;
extern SemaphoreHandle_t robot_data_sem;
#define MAX_ROBOT_SEM_TIMEOUT_MS 100
#define RD_LOCK if(xSemaphoreTake(robot_data_sem, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS))){
#define RD_UNLOCK xSemaphoreGive(robot_data_sem);}else{ESP_LOGE("FSM", "Failed to acquire robot data semaphore");}
// actual state defs

// neutral
extern state_t neutral_state; // paused state
extern state_t idle; // return to center

// Attack
void state_attack_orbit_enter();
void state_attack_orbit_update();
extern state_t move_to_ball;
extern state_t move_to_goal;
extern state_t avoid_enemy_goal;
extern state_t avoid_enemy;
extern state_t score_goal;
extern state_t hide_ball;
extern state_t trace_lines;

// Defend
extern state_t trace_ball;
extern state_t kick_ball_away;
extern state_t push_enemy_away;
extern state_t move_to_goal;


#endif