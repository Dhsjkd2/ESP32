#include "utils.h"

/* PID profiles */
static PID_context_t default_pid = {
    .kp = 0.7f,
    .ki = 0.0f,
    .kd = 0.02f,
    .differentiator = 0,
    .integrator = 0,
    .limMaxInt = 10.0f,
    .limMinInt = -10.0f,
    .output = 0.0f,
    .prev_error = 0.0f,
    .prev_input = 0.0f,
    .T = 0.0f,
    .tau = 0.02f,
    .outMin = -20.0f,
    .outMax = 20.0f,
    // config
    .p_enabled = true,
    .i_enabled = false,
    .d_enabled = false
};

static PID_context_t goal_pid = {
    .kp = 0.5f,
    .ki = 0.01f,
    .kd = 0.02f,
    .differentiator = 0,
    .integrator = 0,
    .limMaxInt = 10.0f,
    .limMinInt = -10.0f,
    .output = 0.0f,
    .prev_error = 0.0f,
    .prev_input = 0.0f,
    .T = 0.0f,
    .tau = 0.02f,
    .outMin = -10.0f,
    .outMax = 10.0f,
    // config
    .p_enabled = true,
    .i_enabled = true,
    .d_enabled = true
};

static PID_context_t ball_pid = {
    .kp = 0.35f,
    .ki = 0.01f,
    .kd = 0.0f,
    .differentiator = 0,
    .integrator = 0,
    .limMaxInt = 10,
    .limMinInt = 0,
    .output = 0,
    .prev_error = 0,
    .prev_input = 0,
    .T = 0.0f,
    .tau = 0.02f,
    .outMin = -10.0f,
    .outMax = 10.0f,
    // config
    .p_enabled = true,
    .i_enabled = true,
    .d_enabled = false,
};
/* Functions */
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
static float ufmodf(float a, float b){
    // mathematical modulo with no sign
    return fmodf(a, b) < 0 ? fmodf(a, b) + b : fmodf(a, b);
}

float imu_correction(pid_target_t desired_pid_target, float desired_yaw, float input){
    float yaw_wrapped = ufmodf(ufmodf(input, 360.0f) + 180.0f, 360.0f) - 180.0f; // wrap yaw to -180 to 180
    float desired_wrapped = ufmodf(ufmodf(desired_yaw, 360.0f) + 180.0f, 360.0f) - 180.0f;
    float correction = 0.0f;
    // different PID profiles hard coded (WOW)
    switch (desired_pid_target){
        case PID_ENEMY:
            correction = get_pid(&goal_pid, yaw_wrapped, desired_wrapped);
            break;
        case PID_DEFAULT:
            correction = get_pid(&default_pid, yaw_wrapped, desired_wrapped);
            break;
        default:
            correction = get_pid(&default_pid, yaw_wrapped, desired_wrapped);
            break;
    }
    correction /= 100.0f;
    ESP_LOGI("IMU correction", "yaw wrapped: %f desired wrapped: %f correction: %f", yaw_wrapped, desired_yaw, correction);
    return correction;
}

void reset_yaw(float angle){
    RD_LOCK
    current_robot.yaw_offset = angle;
    RD_UNLOCK
}
