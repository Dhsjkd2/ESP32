#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include "statemachine.h"
#include "kicker.h"
#include "freertos/FreeRTOS.h"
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
    // Motors
    int16_t robot_move_dir;
    float robot_move_pwr;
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
TimerHandle_t robot_timer;
// actual state defs

// neutral
void state_neutral_return_to_mid_enter();
void state_neutral_return_to_mid_update();
extern state_t neutral_state; // return to center

void state_neutral_do_nothing();
extern state_t idle; // do nothing

/* Attack */
void state_attack_orbit_enter();
void state_attack_orbit_update();
extern state_t move_to_ball;

void state_attack_move_to_goal_update();
extern state_t move_to_goal;

void state_attack_strafe_enter();
void state_attack_strafe_update();
extern state_t avoid_enemy;

extern state_t score_goal;

void state_attack_ballhide_enter();
void state_attack_ballhide_update();
extern state_t hide_ball;

void state_attack_trace_lines_enter();
void state_attack_trace_lines_update();
extern state_t trace_lines;

/* Defend */
void state_defence_trace_ball_update();
extern state_t trace_ball;

void state_defence_push_ball_update();
extern state_t kick_ball_away;

void state_defence_push_enter();
void state_defence_push_update();
void state_defence_push_exit();
extern state_t push_enemy_away;

void state_defence_move_goal_update();
extern state_t move_to_goal;


#endif