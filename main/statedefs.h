#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include "statemachine.h"
#include "kicker.h"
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

extern current_data;
// actual state defs

// neutral
state_t neutral_state;
state_t idle; // return to center

// Attack
state_t move_to_ball;
state_t move_to_goal;
state_t score_goal;
state_t hide_ball;

// Defend
state_t trace_ball;
state_t kick_ball_away;
state_t push_enemy_away;

#endif