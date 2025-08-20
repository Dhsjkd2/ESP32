#include "PID.h"

void pid_init(PID_context_t* pPID){
    if(pPID == NULL){
        return; // handle null pointer
    }
    // clear the PID context
    pPID->integrator = 0.0f;
    pPID->differentiator = 0.0f;
    pPID->prev_error = 0.0f;
    pPID->prev_input = 0.0f;
    pPID->output = 0.0f;
    pPID->T = (float) esp_timer_get_time() / TO_SECONDS;
}

float get_pid(PID_context_t* pPID, float input, float set_point){
    if(pPID == NULL){
        return pPID->output; // handle null pointer
    }
    // clear output first
    pPID->output = 0.0f;
    // update time
    uint64_t now_time = esp_timer_get_time();
    float dt = (float) (now_time - pPID->T) / TO_SECONDS; // seconds
    pPID->T = dt;
    
    float error = set_point - input; // calculate error
    /* -- P term -- */
    float p_term = pPID->kp * error; 
    /* -- I term -- */
    pPID->integrator = pPID->integrator + 0.5f * pPID->ki * pPID->T * (error + pPID->prev_error); 
    // clamp the integrator
    if(pPID->integrator > pPID->limMaxInt){
        pPID->integrator = pPID->limMaxInt;
    }else if(pPID->integrator < pPID->limMinInt){
        pPID->integrator = pPID->limMinInt;
    }

    /* -- D term -- */
    pPID->differentiator = -(2.0f * pPID->kd * (input - pPID->prev_input) 
    + (2.0f * pPID->tau - pPID->T) * pPID->differentiator) 
    / (pPID->T + 2.0f * pPID->tau);

    // check which terms we want
    if(pPID->p_enabled){
        // proportional term
        pPID->output += p_term;
    }
    if(pPID->i_enabled){
        // integral term
        pPID->output += pPID->integrator;
    }
    if(pPID->d_enabled){
        // derivative term
        pPID->output += pPID->differentiator;
    }
    // clamp output
    if(pPID->output > pPID->outMax){
        pPID->output = pPID->outMax;
    }else if(pPID->output < pPID->outMin){
        pPID->output = pPID->outMin;
    }
    // store the terms
    return pPID->output;
}   

void clr_pid(PID_context_t* pPID){
    // the same as init lol
    pid_init(pPID);
}