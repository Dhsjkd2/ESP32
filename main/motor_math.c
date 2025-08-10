#include "motor_math.h"

float speeds[4] = {0.5f, 0.5f, 0.5f, 0.5f}; // NOTE: Stored in order, MOTORA, MOTORB, MOTORC, MOTORD
const uint16_t angles[4] = {
    0, 0, 0, 0
};

mcpwm_timer_handle_t core_motor_timer;
mcpwm_oper_handle_t core_motor_operator_1;
mcpwm_oper_handle_t core_motor_operator_2;
//Generator pair number 1
mcpwm_gen_handle_t motora_generator;
mcpwm_gen_handle_t motorb_generator;
//Generator pair number 2
mcpwm_gen_handle_t motorc_generator;
mcpwm_gen_handle_t motord_generator;
// comparators
mcpwm_cmpr_handle_t motora_cmpr;
mcpwm_cmpr_handle_t motorb_cmpr;
mcpwm_cmpr_handle_t motorc_cmpr;
mcpwm_cmpr_handle_t motord_cmpr;

// dribbler stuff
mcpwm_timer_handle_t dribbler_timer;
mcpwm_oper_handle_t dribbler_operator;
mcpwm_cmpr_handle_t dribbler_comparator;
mcpwm_gen_handle_t dribbler_generator;

void set_pwm_dc(void);

void motors_init(){
    memset(&speeds, 0, (sizeof(speeds) / sizeof(float)));
    // implement
    // General work-flow for MCPWM
    /*
    1. Create timer + Operator
    2. Create Generator-> Can generate two PWM signals INDEPENDENTLY (see esp-idf docs)
    3. Create comparator (to generate a PWM signal, you need a comparator + timer). Should need 2 (each can generate 2 signals)
    4. Add dead-time decorator (500+ ns)
    5. Set Carrier Modulation
    6. Define output pin(s)
    7. Define the necessary "handles" for the move function(s) to use

    Note: may need a sync to ensure good movement
    */
    //Timer
    
    memset(&core_motor_timer, 0, sizeof(core_motor_timer)/sizeof(mcpwm_timer_handle_t)); // clear the block
    mcpwm_timer_config_t core_motor_timer_config = {
        .group_id = 0, // use first group
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = FREQ_RESOLUTION,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP, // Right aligned pwm waves
        .period_ticks = PERIOD_TICKS,
        .intr_priority = 0,
        // sets the PWM frequency to 200khz (required). period = res/ 2*freq
    };
    ESP_ERROR_CHECK(mcpwm_new_timer(&core_motor_timer_config, &core_motor_timer));


    //Operator
    //Note: we need 2 operators as each operator can have 2 generators
    
    memset(&core_motor_operator_1, 0, sizeof(core_motor_operator_1)/sizeof(mcpwm_oper_handle_t));
    memset(&core_motor_operator_2, 0, sizeof(core_motor_operator_2)/sizeof(mcpwm_oper_handle_t));

    mcpwm_operator_config_t core_motor_oper_config_1 = {
        .group_id = 0,
        .intr_priority = 0,
    };
    mcpwm_operator_config_t core_motor_oper_config_2 = {
        .group_id = 0,
        .intr_priority = 0,
    };
    mcpwm_new_operator(&core_motor_oper_config_1, &core_motor_operator_1);
    mcpwm_operator_connect_timer(core_motor_operator_1, core_motor_timer);
    mcpwm_new_operator(&core_motor_oper_config_2, &core_motor_operator_2);
    mcpwm_operator_connect_timer(core_motor_operator_2, core_motor_timer);


    //Generator
   
    memset(&motora_generator, 0, sizeof(motora_generator) / sizeof(mcpwm_gen_handle_t));
    memset(&motorb_generator, 0, sizeof(motorb_generator) / sizeof(mcpwm_gen_handle_t));
    memset(&motorc_generator, 0, sizeof(motorc_generator)/sizeof(mcpwm_gen_handle_t));
    memset(&motorc_generator, 0, sizeof(motord_generator)/sizeof(mcpwm_gen_handle_t));
    mcpwm_generator_config_t motora_generator_config = {
        .gen_gpio_num = MOTORA,
    };
    mcpwm_generator_config_t motorb_generator_config = {
        .gen_gpio_num = MOTORB,
    };
    mcpwm_generator_config_t motorc_generator_config = {
        .gen_gpio_num = MOTORC,
    };
    mcpwm_generator_config_t motord_generator_config = {
        .gen_gpio_num = MOTORD,
    };
    // create the generators
    mcpwm_new_generator(core_motor_operator_1, &motora_generator_config, &motora_generator);
    mcpwm_new_generator(core_motor_operator_1, &motorb_generator_config, &motorb_generator);
    mcpwm_new_generator(core_motor_operator_2, &motorc_generator_config, &motorc_generator);
    mcpwm_new_generator(core_motor_operator_2, &motord_generator_config, &motord_generator);

    // Comparators
    
    memset(&motora_cmpr, 0, sizeof(motora_cmpr)/sizeof(mcpwm_cmpr_handle_t));
    memset(&motorb_cmpr, 0, sizeof(motorb_cmpr)/sizeof(mcpwm_cmpr_handle_t));
    memset(&motorc_cmpr, 0, sizeof(motorc_cmpr)/sizeof(mcpwm_cmpr_handle_t));
    memset(&motord_cmpr, 0, sizeof(motord_cmpr)/sizeof(mcpwm_cmpr_handle_t));

    mcpwm_comparator_config_t motora_cmpr_config = {
        .intr_priority = 0,
    };
    mcpwm_comparator_config_t motorb_cmpr_config = {
        .intr_priority = 0,
    };
    mcpwm_comparator_config_t motorc_cmpr_config = {
        .intr_priority = 0,
    };
    mcpwm_comparator_config_t motord_cmpr_config = {
        .intr_priority = 0,
    };
    
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_1, &motora_cmpr_config, &motora_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_1, &motorb_cmpr_config, &motorb_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_2, &motorc_cmpr_config, &motorc_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_2, &motord_cmpr_config, &motord_cmpr));

    // setup generator actions (Need a timer action and a comparator action) -> To set DC, we can just change the compare value lol
    //timer action
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motora_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motorb_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motorc_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motord_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    //comparator action
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motora_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motora_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motorb_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motorb_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motorc_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motorc_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motord_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motord_cmpr, MCPWM_GEN_ACTION_LOW)));

    // setup the timer to start
    ESP_ERROR_CHECK(mcpwm_timer_enable(core_motor_timer)); // enable the timer to actually start it up
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(core_motor_timer, MCPWM_TIMER_START_NO_STOP)); // infinite timer
    // config the motor reset GPIO
    // configure as push/pull
    gpio_config_t mtr_rst = {};
    mtr_rst.intr_type = GPIO_INTR_DISABLE;
    mtr_rst.mode = GPIO_MODE_OUTPUT;
    mtr_rst.pin_bit_mask = 1ULL << 39;
    mtr_rst.pull_down_en = 0;
    mtr_rst.pull_up_en = 0;
    gpio_config(&mtr_rst);

}

void motors_move(){
    set_pwm_dc();
}

void set_pwm_dc(void){
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motora_cmpr, (uint32_t) ((speeds[0])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorb_cmpr, (uint32_t) ((speeds[1])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorc_cmpr, (uint32_t) ((speeds[2])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motord_cmpr, (uint32_t) ((speeds[3])*PERIOD_TICKS/100)));
}

void move_polar(float direction, float pwr, float yaw){
    float speeds_buf[4];
    // implement
    direction = fmodf(direction, 360.0f); // make sure 0<=angle<360
    // for yaw, use the CORRECTION_RATE macro to determine. 
    if(ISBETWEEN(0, 90, direction)){
        speeds_buf[0] = pwr * (cosf(55 * DEGTORAD) - tanf(direction * DEGTORAD) * sinf(55 * DEGTORAD)) / (cosf(55 * DEGTORAD) + tanf(direction * DEGTORAD) * sinf(55 * DEGTORAD));
        speeds_buf[1] = -pwr;
        speeds_buf[2] = -pwr * (cosf(55 * DEGTORAD) - tanf(direction * DEGTORAD) * sinf(55 * DEGTORAD)) / (cosf(55 * DEGTORAD) + tanf(direction * DEGTORAD) * sinf(55 * DEGTORAD));
        speeds_buf[3] = pwr;   
    }else if(ISBETWEEN(90, 180, direction)){
        speeds_buf[0] = -pwr;
        speeds_buf[1] = -pwr * (cosf(35 * DEGTORAD) - tanf((direction - 90.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 90.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
        speeds_buf[2] = pwr;
        speeds_buf[3] = pwr * (cosf(35 * DEGTORAD) - tanf((direction - 90.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 90.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
    }else if(ISBETWEEN(180, 270, direction)){
        speeds_buf[0] = -pwr * (cosf(35 * DEGTORAD) - tanf((direction - 180.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 180.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
        speeds_buf[1] = pwr;
        speeds_buf[2] = pwr * (cosf(35 * DEGTORAD) - tanf((direction - 180.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 180.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
        speeds_buf[3] = -pwr;
    }else if(ISBETWEEN(270, 360, direction)){
        speeds_buf[0] = pwr;
        speeds_buf[1] = pwr * (cosf(35 * DEGTORAD) - tanf((direction - 270.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 270.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
        speeds_buf[2] = -pwr;
        speeds_buf[3] = -pwr * (cosf(35 * DEGTORAD) - tanf((direction - 270.0f) * DEGTORAD) * sinf(35 * DEGTORAD)) / (cosf(35 * DEGTORAD) + tanf((direction - 270.0f) * DEGTORAD) * sinf(35 * DEGTORAD));
    }
    // apply the yaw correction
    for(int i = 0; i < 4; i++){
        speeds_buf[i] += yaw * CORRECTION_RATE;
    }
    // scale the speeds so they do not exceed max duty cycle (1.0f)
    float scale = 1 / max_in_arr(&speeds_buf[0], sizeof(speeds_buf)/sizeof(float));
    for(int i = 0; i < 4; i++){
        speeds_buf[i] *= scale;
        if(speeds_buf[i] < 0){
            speeds_buf[i] = MAP(-1, 0, 0.5, 0, speeds_buf[i]);
        }else if(speeds_buf[i] > 0){
            speeds_buf[i] = MAP(0, 1, 0.5, 1, speeds_buf[i]);
        }else{
            speeds_buf[i] = 0.5f; // if speed is 0, set to 50% duty cycle (brake)
        }
    }
    memcpy(&speeds_buf[0], &speeds, sizeof(speeds_buf)/sizeof(float));
}
void move_vector(float x, float y, float yaw, bool lctrl){
    float speeds_buf[4];
    // simple P controller for the yaw
    // need to adjust the constant
    RD_LOCK
    if(lctrl && !(current_robot.line_dir == (float) 0xFFFFFFFF)){
        // apply line avoidance
        float theta_rad = -current_robot.line_dir * DEGTORAD;
        float vx = cosf(theta_rad), vy = sinf(theta_rad);
        
        float dot = x * vx + y * vy;
        // projection
        x *= dot;
        y *= dot;
    }
    RD_UNLOCK
    speeds_buf[0] = x * -cosf(35.0f * DEGTORAD) + y * sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[1] = x * -cosf(35.0f * DEGTORAD) + y * -sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[2] = x * cosf(35.0f * DEGTORAD) + y * -sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[3] = x * cosf(35.0f * DEGTORAD) + y * sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;

    // scale the speeds so they do not exceed max duty cycle (1.0f)
    float scale = 1 / max_in_arr(&speeds_buf[0], sizeof(speeds_buf)/sizeof(float));
    for(int i = 0; i < 4; i++){
        speeds_buf[i] *= scale;
        if(speeds_buf[i] < 0){
            speeds_buf[i] = MAP(-1, 0, 0.5, 0, speeds_buf[i]);
        }else if(speeds_buf[i] > 0){
            speeds_buf[i] = MAP(0, 1, 0.5, 1, speeds_buf[i]);
        }else{
            speeds_buf[i] = 0.5f; // if speed is 0, set to 50% duty cycle (brake)
        }
    }
    memcpy(&speeds_buf[0], &speeds, sizeof(speeds_buf)/sizeof(float));
}
void control(float* speedsBuffer, size_t size){

}

void set_speed(int pw){
    // since most are controlled like a servo, we need to control with pulse width rather than duty cycle.
    // to be used ONLY with the dribbler function, though realistically *could* be used with the motors (to no merit however)
    // NEEDS TO BE TESTED
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(dribbler_comparator, (uint32_t) (PW_TO_DC(pw) * PERIOD_TICKS/100)));
}

void dribbler_init(void){
    
    // setup timer, comparators, generator, operator 
    // basically the same thing as the set_pwm_dc function but strictly for the dribbler
    memset(&dribbler_timer, 0, sizeof(dribbler_timer) / sizeof(mcpwm_timer_handle_t));
    memset(&dribbler_operator, 0, sizeof(dribbler_operator)/sizeof(mcpwm_oper_handle_t));
    memset(&dribbler_generator, 0, sizeof(dribbler_generator)/sizeof(mcpwm_gen_handle_t));
    memset(&dribbler_comparator, 0, sizeof(dribbler_comparator)/sizeof(mcpwm_oper_handle_t));
    mcpwm_timer_config_t dribbler_config = {
        .group_id = 1,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .intr_priority = 0,
        .resolution_hz = DRIBBLER_RESOLUTION,
        .period_ticks = DRIBBLER_TICKS,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
    };
    mcpwm_operator_config_t dribbler_operator_config = {
        .group_id = 1,
        .intr_priority = 0,
    };
    mcpwm_comparator_config_t dribbler_comparator_config = {
        .intr_priority = 0,
    };
    mcpwm_generator_config_t dribbler_generator_config = {
        .gen_gpio_num = DRIBBLER_PIN,
    };
    // timer
    ESP_ERROR_CHECK(mcpwm_new_timer(&dribbler_config, &dribbler_timer));
    // operator
    ESP_ERROR_CHECK(mcpwm_new_operator(&dribbler_operator_config, &dribbler_operator));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(dribbler_operator, dribbler_timer));
    // comparator
    ESP_ERROR_CHECK(mcpwm_new_comparator(dribbler_operator, &dribbler_comparator_config, &dribbler_comparator));
    // generator
    ESP_ERROR_CHECK(mcpwm_new_generator(dribbler_operator, &dribbler_generator_config, &dribbler_generator));

    // set compare + timer actions
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(dribbler_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(dribbler_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, dribbler_comparator, MCPWM_GEN_ACTION_LOW)));

    // start timer
    ESP_ERROR_CHECK(mcpwm_timer_enable(dribbler_timer));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(dribbler_timer, MCPWM_TIMER_START_NO_STOP));

    
    vTaskDelay(pdMS_TO_TICKS(50)); // need a small delay before sending arming sequence
    // arming sequence
    // Send lowest throttle signal, then send max throttle signal, then don't send any signal (no throttle)
    set_speed(1);
    vTaskDelay(pdMS_TO_TICKS(500));
    set_speed(2);
    vTaskDelay(pdMS_TO_TICKS(500));
    set_speed(0);
}

void speeds_clr(void){
    // clear the speeds array
    memset(&speeds, 0, sizeof(speeds));
    // set the speeds to 50% duty cycle (brake)
    for(int i = 0; i < 4; i++){
        speeds[i] = 0.5f;
    }
    set_pwm_dc(); // update the PWM signals
}