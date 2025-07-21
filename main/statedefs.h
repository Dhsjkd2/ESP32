#ifndef STATEDEFS_H
#define STATEDEFS_H

#include <inttypes.h>
#include "kicker.h"
// one struct to store all the robot data
typedef struct {
    // ball stuff (in degrees and mm)
    bool ball_found;
    int32_t ball_dir;
    int32_t ball_dir_other;

    int32_t ball_dist;
    int32_t ball_dist_other;
    // Line sensor stuff
    
} current_data_robot_t;

#endif