#ifndef PID_H
#define PID_H
    // taken from https://github.com/pms67/PID/blob/master/PID%20Controller%20Implementation%20in%20Software.pdf

    #include "esp_timer.h"

    #define clamp(x, low, high) ((x) < low ? (low) : ((x > high) ? (high) : (x)))
    #define TO_SECONDS 1000000.0f

    typedef struct {
        // control variables
        float kp;
        float ki;
        float kd;
        // state controls
        bool p_enabled;
        bool i_enabled;
        bool d_enabled;
        // memory
        float integrator;
        float prev_error;
        float differentiator;
        float prev_input;
        float output;
        // time
        float T;
        float tau;
        // integral limits
        float limMinInt;
        float limMaxInt;
        // output limits
        float outMin;
        float outMax;
    }PID_context_t;

    void pid_init(PID_context_t* pPID);
    float get_pid(PID_context_t* pPID, float input, float set_point);
    void clr_pid(PID_context_t* pPID);

#endif