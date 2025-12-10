#include "motor_math.h"

volatile float motora_speed = 0.5f;
volatile float motorb_speed = 0.5f;
volatile float motorc_speed = 0.5f;
volatile float motord_speed = 0.5f;


const float correction_motors[4] = {-1.0f, 1.0f, -1.0f, 1.0f}; // correction for the motors, used to correct the direction of the motors

mcpwm_timer_handle_t core_motor_timer = NULL;
mcpwm_oper_handle_t core_motor_operator_1 = NULL;
mcpwm_oper_handle_t core_motor_operator_2 = NULL;
//Generator pair number 1
mcpwm_gen_handle_t motora_generator = NULL;
mcpwm_gen_handle_t motorb_generator = NULL;
//Generator pair number 2
mcpwm_gen_handle_t motorc_generator = NULL;
mcpwm_gen_handle_t motord_generator = NULL;
// comparators
mcpwm_cmpr_handle_t motora_cmpr = NULL;
mcpwm_cmpr_handle_t motorb_cmpr = NULL;
mcpwm_cmpr_handle_t motorc_cmpr = NULL;
mcpwm_cmpr_handle_t motord_cmpr = NULL;

// dribbler stuff
mcpwm_timer_handle_t dribbler_timer = NULL;
mcpwm_oper_handle_t dribbler_operator = NULL;
mcpwm_cmpr_handle_t dribbler_comparator = NULL;
mcpwm_gen_handle_t dribbler_generator = NULL;

static void motors_move(float fr, float fl, float bl, float br){

    //printf("Motors: %u, %u, %u, %u\n", (unsigned int) (fr * PERIOD_TICKS), (unsigned int) (fl * PERIOD_TICKS), (unsigned int) (bl * PERIOD_TICKS), (unsigned int) (br * PERIOD_TICKS));
    //ESP_LOGI("PWM check", "Motors: %f, %f, %f, %f", fr, fl, bl, br);
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motora_cmpr, (uint32_t) (fr * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorb_cmpr, (uint32_t) (fl * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorc_cmpr, (uint32_t) (bl * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motord_cmpr, (uint32_t) (br * PERIOD_TICKS)));
}


void move_motors(void){
    motors_move(motora_speed, motorb_speed, motorc_speed, motord_speed);
}

void motors_init(){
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
    

    mcpwm_timer_config_t core_motor_timer_config = {
        .group_id = 0, // use first group
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = FREQ_RESOLUTION,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP, // Right aligned pwm waves
        .period_ticks = PERIOD_TICKS,
        // sets the PWM frequency to 200khz (required). period = res/ 2*freq
    };
    ESP_ERROR_CHECK(mcpwm_new_timer(&core_motor_timer_config, &core_motor_timer));

    //Operator
    //Note: we need 2 operators as each operator can have 2 generators

    mcpwm_operator_config_t core_motor_oper_config_1 = {
        .group_id = 0,
        .intr_priority = 0, // set to a lower priority than the main task
    };
    mcpwm_operator_config_t core_motor_oper_config_2 = {
        .group_id = 0,
        .intr_priority = 0,
    };
    ESP_ERROR_CHECK(mcpwm_new_operator(&core_motor_oper_config_1, &core_motor_operator_1));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(core_motor_operator_1, core_motor_timer));
    ESP_ERROR_CHECK(mcpwm_new_operator(&core_motor_oper_config_2, &core_motor_operator_2));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(core_motor_operator_2, core_motor_timer));


    //Generator
   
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
    ESP_ERROR_CHECK(mcpwm_new_generator(core_motor_operator_1, &motora_generator_config, &motora_generator));
    ESP_ERROR_CHECK(mcpwm_new_generator(core_motor_operator_1, &motorb_generator_config, &motorb_generator));
    ESP_ERROR_CHECK(mcpwm_new_generator(core_motor_operator_2, &motorc_generator_config, &motorc_generator));
    ESP_ERROR_CHECK(mcpwm_new_generator(core_motor_operator_2, &motord_generator_config, &motord_generator));

    // Comparators
    

    mcpwm_comparator_config_t motora_cmpr_config = {
        //.flags.update_cmp_on_tez = true,
    };
    mcpwm_comparator_config_t motorb_cmpr_config = {
        ///.flags.update_cmp_on_tez = true,
    };
    mcpwm_comparator_config_t motorc_cmpr_config = {
        //.flags.update_cmp_on_tez = true,
    };
    mcpwm_comparator_config_t motord_cmpr_config = {
        //.flags.update_cmp_on_tez = true,
    };
    
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_1, &motora_cmpr_config, &motora_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_1, &motorb_cmpr_config, &motorb_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_2, &motorc_cmpr_config, &motorc_cmpr));
    ESP_ERROR_CHECK(mcpwm_new_comparator(core_motor_operator_2, &motord_cmpr_config, &motord_cmpr));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motora_cmpr, (uint32_t) (motora_speed * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorb_cmpr, (uint32_t) (motorb_speed * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorc_cmpr, (uint32_t) (motorc_speed * PERIOD_TICKS)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motord_cmpr, (uint32_t) (motord_speed * PERIOD_TICKS)));

    // setup generator actions (Need a timer action and a comparator action) -> To set DC, we can just change the compare value lol
    //timer action
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motora_generator, 
                    MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motorb_generator, 
                    MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motorc_generator, 
                    MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(motord_generator, 
                    MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    //comparator action

    // compare actions
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motora_generator, 
                    MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motora_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motorb_generator, 
                    MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motorb_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motorc_generator, 
                    MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motorc_cmpr, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(motord_generator, 
                    MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, motord_cmpr, MCPWM_GEN_ACTION_LOW)));

    // setup the timer to start
    ESP_ERROR_CHECK(mcpwm_timer_enable(core_motor_timer)); // enable the timer to actually start it up
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(core_motor_timer, MCPWM_TIMER_START_NO_STOP)); // infinite timer
    // config the motor reset GPIO
    gpio_config_t mtr_rst = {
        .pin_bit_mask = 1ULL << GPIO_NUM_39,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 0,
        .pull_down_en = 1,
    };
    gpio_config(&mtr_rst);
    gpio_set_level(GPIO_NUM_39, 0);
    move_motors(); // set the initial speeds to 0.5f (50% duty cycle)
}

void move_polar(float direction, float pwr, float orientation){
    //ESP_LOGI("Motors", "Chose move polar");
    float speeds_buf[4];

    direction = fmodf(direction + 360.0f, 360.0f);
    speeds_buf[0] = pwr * sinf((direction - 35.0f) * DEGTORAD) + orientation;
    speeds_buf[1] = pwr * sinf((direction - 145.0f) * DEGTORAD) - orientation;
    speeds_buf[2] = pwr * sinf((direction + 145.0f) * DEGTORAD) + orientation;
    speeds_buf[3] = pwr * sinf((direction + 35.0f) * DEGTORAD) - orientation;
    // scale the speeds so they do not exceed max duty cycle (1.0f)
    float scale = fmaxf(fmaxf(fabsf(speeds_buf[0]), fabsf(speeds_buf[1])), fmaxf(fabsf(speeds_buf[2]), fabsf(speeds_buf[3])));

    ESP_LOGI("Move polar", "Speeds: %f, %f, %f, %f", speeds_buf[0], speeds_buf[1], speeds_buf[2], speeds_buf[3]);
    motora_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[0] : 0.5f + 0.5f * ((speeds_buf[0] / scale)* pwr);
    motorb_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[1] : 0.5f + 0.5f * ((speeds_buf[1] / scale) * pwr);
    motorc_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[2] : 0.5f + 0.5f * ((speeds_buf[2] / scale) * pwr);
    motord_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[3] : 0.5f + 0.5f * ((speeds_buf[3] / scale) * pwr);
}
void move_vector(float x, float y, float orientation, float line_dir, bool lctrl){
    
    float speeds_buf[4];
    // simple P controller for the yaw
    // need to adjust the constant
    /*
    // ideal
    speeds_buf[0] = x - y + orientation; 
    speeds_buf[1] = x + y - orientation;
    speeds_buf[2] = - x + y + orientation;
    speeds_buf[3] = x - y - orientation;
    */
    
    speeds_buf[0] = x - y + orientation; 
    speeds_buf[1] = - x - y - orientation;
    speeds_buf[2] = - x + y + orientation;
    speeds_buf[3] = x + y - orientation;
    /*
    speeds_buf[0] = x * cosf(35.0f * DEGTORAD) + y * -sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[1] = x * cosf(35.0f * DEGTORAD) + y * sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[2] = x * -cosf(35.0f * DEGTORAD) + y * sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    speeds_buf[3] = x * -cosf(35.0f * DEGTORAD) + y * -sinf(35.0f * DEGTORAD) + yaw * CORRECTION_RATE;
    */
    // scale the speeds so they do not exceed max duty cycle (1.0f)
    float scale = fmaxf(fmaxf(fabsf(speeds_buf[0]), fabsf(speeds_buf[1])), fmaxf(fabsf(speeds_buf[2]), fabsf(speeds_buf[3])));

    // apply line control
    if(lctrl){
        line_control(line_dir, &speeds_buf[0], sizeof(speeds_buf) / sizeof(float));
    }
    ESP_LOGI("Move vector", "Speeds: %f, %f, %f, %f", speeds_buf[0], speeds_buf[1], speeds_buf[2], speeds_buf[3]);
    motora_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[0] : 0.5f + 0.5f * (speeds_buf[0] / scale);
    motorb_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[1] : 0.5f + 0.5f * (speeds_buf[1] / scale);
    motorc_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[2] : 0.5f + 0.5f * (speeds_buf[2] / scale);
    motord_speed = (fabsf(scale) == 0) ? 0.5f + 0.5f * speeds_buf[3] : 0.5f + 0.5f * (speeds_buf[3] / scale);
}
void control(float* speedsBuffer, size_t size){

}

void update_speeds(float* pMtrSpeeds){
    motora_speed = *(pMtrSpeeds);
    motorb_speed = *(pMtrSpeeds + 1);
    motorc_speed = *(pMtrSpeeds + 2);
    motord_speed = *(pMtrSpeeds + 3);
}

static void set_speed(float pwmsec){
    if (pwmsec == 0.0f)     pwmsec = 0.0f;
    else if (pwmsec < 1.0f) pwmsec = 1.0f;
    else if (pwmsec > 2.0f) pwmsec = 2.0f;

    const float pulse_width_s = pwmsec * 1e-3f;
    uint32_t compare_ticks = (uint32_t)(pulse_width_s * (float)DRIBBLER_RESOLUTION);

    if (compare_ticks >= DRIBBLER_TICKS) compare_ticks = DRIBBLER_TICKS - 1;

    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(dribbler_comparator, compare_ticks));
}

// Decorator function
void set_dribbler_speed(float dc){
    // clamp
    if (dc < 0.0f)   dc = 0.0f;
    if (dc > 100.0f) dc = 100.0f;

    // linear map over [DRIBBLER_MIN_MS, DRIBBLER_MAX_MS]
    float pulse_width_ms = DRIBBLER_MIN_MS + (dc / 100.0f) * (DRIBBLER_MAX_MS - DRIBBLER_MIN_MS);

    set_speed(pulse_width_ms);
}

static inline void gen_actions_pwm_active_high(void) {
  // Normal PWM: HIGH at EMPTY, LOW at COMPARE
  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
      dribbler_generator,
      MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP,
                                   MCPWM_TIMER_EVENT_EMPTY,
                                   MCPWM_GEN_ACTION_HIGH)));
  ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
      dribbler_generator,
      MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP,
                                     dribbler_comparator,
                                     MCPWM_GEN_ACTION_LOW)));
}



void dribbler_init(void){
    vTaskDelay(pdMS_TO_TICKS(2000)); // KEY FIX: 1 second delay is enough for ESC to disregard erroneous blip
    // setup timer, comparators, generator, operator 
    // basically the same thing as the set_pwm_dc function but strictly for the dribbler
    memset(&dribbler_timer, 0, sizeof(dribbler_timer));
    memset(&dribbler_operator, 0, sizeof(dribbler_operator));
    memset(&dribbler_generator, 0, sizeof(dribbler_generator));
    memset(&dribbler_comparator, 0, sizeof(dribbler_comparator));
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
        .flags.update_cmp_on_tez = true,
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
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(dribbler_generator, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_LOW)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(dribbler_generator, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, dribbler_comparator, MCPWM_GEN_ACTION_KEEP)));

    // start timer
    ESP_ERROR_CHECK(mcpwm_timer_enable(dribbler_timer));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(dribbler_timer, MCPWM_TIMER_START_NO_STOP));

    // Team I4C dribbler ESC arming code - First team to do it without Arduino lol
    
    // Documentation issue: Must set level to -1 to release properly while hold_on is still set to true
    ESP_ERROR_CHECK(mcpwm_generator_set_force_level(dribbler_generator, 1, true));
    vTaskDelay(pdMS_TO_TICKS(1534));
    ESP_ERROR_CHECK(mcpwm_generator_set_force_level(dribbler_generator, -1, true));

    ESP_ERROR_CHECK(mcpwm_generator_set_force_level(dribbler_generator, 0, true));
    vTaskDelay(pdMS_TO_TICKS(53));

    set_speed(1.5f);

    gen_actions_pwm_active_high();

    ESP_ERROR_CHECK(mcpwm_generator_set_force_level(dribbler_generator, -1, true));

    vTaskDelay(pdMS_TO_TICKS(10));
}

void speeds_clr(float orientation){
    float speeds_buf[4];
    /*
    //ESP_LOGI("Motors", "IMU correction: %f", current_robot.orientation);
    
    
    speeds_buf[0] = 0.5f + 0.5f * current_robot.orientation; // 50% duty cycle
    speeds_buf[1] = 0.5f - 0.5f * current_robot.orientation; // 50% duty cycle
    speeds_buf[2] = 0.5f + 0.5f * current_robot.orientation; // 50% duty cycle
    speeds_buf[3] = 0.5f - 0.5f * current_robot.orientation; // 50% duty cycle
    
    speeds[0] = speeds_buf[0];
    speeds[1] = speeds_buf[1];
    speeds[2] = speeds_buf[2];
    speeds[3] = speeds_buf[3];
    */
    
    speeds_buf[0] = orientation;
    speeds_buf[1] = orientation;
    speeds_buf[2] = orientation;
    speeds_buf[3] = orientation;
    // apply scaling to prevent exceeding duty cycle
    float scale = fmaxf(fmaxf(fabsf(speeds_buf[0]), fabsf(speeds_buf[1])), fmaxf(fabsf(speeds_buf[2]), fabsf(speeds_buf[3])));
    motora_speed = (fabsf(speeds_buf[0]) > 1) ? 0.5f + 0.5f * (speeds_buf[0] / scale) : 0.5f + 0.5f * speeds_buf[0];
    motorb_speed = (fabsf(speeds_buf[1]) > 1) ? 0.5f - 0.5f * (speeds_buf[1] / scale) : 0.5f - 0.5f * speeds_buf[1];
    motorc_speed = (fabsf(speeds_buf[2]) > 1) ? 0.5f + 0.5f * (speeds_buf[2] / scale) : 0.5f + 0.5f * speeds_buf[2];
    motord_speed = (fabsf(speeds_buf[3]) > 1) ? 0.5f - 0.5f * (speeds_buf[3] / scale) : 0.5f - 0.5f * speeds_buf[3];
    //ESP_LOGI("Motors", "IMU correction: %f, Speeds: %f, %f, %f, %f", orientation, motora_speed, motorb_speed, motorc_speed, motord_speed);
}

void line_control(float line_dir, float* speeds, size_t size){
    // in-place plz
    if(size != 4){
        ESP_LOGE("Line control", "Function is being used wrong...");
        return;
    }
    if(line_dir == -1.0f){
        // not on the line, nothing to be done
        return;
    }

}