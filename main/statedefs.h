#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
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


} current_data_robot_t;

// actual state defs

#endif