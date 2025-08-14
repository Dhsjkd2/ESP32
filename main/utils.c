#include "utils.h"

// unfortunately, the c max() function only gives the max of two inputs, meaning we need to implement our own
// pretty easy fortunately
float max_in_arr(float* pX, size_t size){
    float max = 0;
    for(int i = 0; i < size; i++){
        float val = fabsf(*(pX + i));
        if(val > max){
            max = val;
        }
    }
    return max;
}
/*
Left is - angle
Right is + angle
180 wraps around to negative angles
*/
float orbit(int ball_dir, int radius, int ball_dist){
    float move_dir;
    float theta;
    if(abs(ball_dir) < 15){ // move straight to it if it is in the fron
        move_dir = ball_dir * 1.5;
    }else if(abs(ball_dir > 170)){ // move straight to ball if it is behind
        move_dir = ball_dir;
    }else if(ball_dir < radius){
        theta = 90 + (radius - ball_dist) * 90 / radius;
        move_dir = ball_dir + (ball_dir > 0 ? theta : -theta);
    }else{
        theta = asin(radius / ball_dist);
        move_dir = ball_dir + (ball_dir > 0 ? theta : -theta);
    }
    return move_dir;
}