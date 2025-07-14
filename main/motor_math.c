#include "motor_math.h"

static float speeds[4]; // NOTE: Stored in order, MOTORA, MOTORB, MOTORC, MOTORD
const uint16_t angles[4]; // to add

mcpwm_timer_handle_t core_motor_timer;
mcpwm_oper_handle_t core_motor_operator_1;
mcpwm_oper_handle_t core_motor_operator_2;
//Generator pair number 1
mcpwm_gen_handle_t motora_generator;
mcpwm_gen_handle_t motorb_generator;
//Generator pair number 2
mcpwm_gen_handle_t motorc_generator;
mcpwm_gen_handle_t motord_generator;
mcpwm_cmpr_handle_t motora_cmpr;
mcpwm_cmpr_handle_t motorb_cmpr;
mcpwm_cmpr_handle_t motorc_cmpr;
mcpwm_cmpr_handle_t motord_cmpr;

// dribbler stuff
mcpwm_timer_handle_t dribbler_timer;
mcpwm_oper_handle_t dribbler_operator;
mcpwm_cmpr_handle_t dribbler_comparator;
mcpwm_gen_handle_t dribbler_generator;

// SMA stuff
gptimer_handle_t SMA_timer;

void motors_init(){
    memset(&speeds, 0, (sizeof(speeds) / sizeof(float)));
    memset(&SMA_timer, 0, sizeof(SMA_timer) / sizeof(gptimer_handle_t));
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
    
    // setup SMA timer
    /*
    gptimer_config_t SMA_timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = GPTIMER_RESOLUTION, // set this so each tick is exactly 1ms
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&SMA_timer_config, &SMA_timer));
    ESP_ERROR_CHECK(gptimer_enable(SMA_timer)); // remember to enable the timer!!
    ESP_ERROR_CHECK(gptimer_start(SMA_timer)); // but did you remember to start the timer???
    */
}

void move_polar(int16_t direction, float pwr, int16_t* yaw){
    float speeds_buf[4];
    // implement
    direction %= 360; // make sure 0<=angle<360
    // for yaw, use the CORRECTION_RATE macro to determine. 
    if(ISBETWEEN(0, 90, direction)){
        speeds_buf[0] = 0.0f;
        speeds_buf[1] = 0.0f;
        speeds_buf[2] = 0.0f;
        speeds_buf[3] = 0.0f;
    }else if(ISBETWEEN(90, 180, direction)){
        speeds_buf[0] = 0.0f;
        speeds_buf[1] = 0.0f;
        speeds_buf[2] = 0.0f;
        speeds_buf[3] = 0.0f;
    }else if(ISBETWEEN(180, 270, direction)){
        speeds_buf[0] = 0.0f;
        speeds_buf[1] = 0.0f;
        speeds_buf[2] = 0.0f;
        speeds_buf[3] = 0.0f;
    }else if(ISBETWEEN(270, 360, direction)){
        speeds_buf[0] = 0.0f;
        speeds_buf[1] = 0.0f;
        speeds_buf[2] = 0.0f;
        speeds_buf[3] = 0.0f;
    }
    control(&speeds_buf[0], sizeof(speeds_buf)); // SMA
    memcpy(&speeds_buf, &speeds, sizeof(speeds_buf)/sizeof(float));
    set_pwm_dc(); // RUN!
}
void move_vector(int8_t x, int8_t y, int16_t* yaw){
    float speeds_buf[4];
    // 0.7071 is basically sin(45)
    // simple P controller for the yaw
    // need to adjust the constant
    speeds_buf[0] = x * -cosf(55) + y * sinf(55) + *yaw * 0.7;
    speeds_buf[1] = x * -cosf(55) + y * -sinf(55) + *yaw * 0.7;
    speeds_buf[2] = x * cosf(55) + y * -sinf(55) + *yaw * 0.7;
    speeds_buf[3] = x * cosf(55) + y * sinf(55) + *yaw * 0.7;

    control(&(speeds_buf[0]), sizeof(speeds_buf));
    memcpy(&speeds_buf, &speeds, sizeof(speeds_buf)/sizeof(float));
    set_pwm_dc();
}
void control(float* speedsBuffer, size_t size){
    // need to set up a timer for the motor algorithm too
    // set timer to 1000Hz resolution because time for one tick = 1/resolution in seconds
    // therefore, set each tick to be in msec
    // need to debug this function though, may have many an issue with the time calculation
    static uint64_t tmsec_old;
    uint64_t tmsec = 0;
    static int iter;
    if(iter != 0){
        gptimer_get_raw_count(SMA_timer, &tmsec); // need to add a macro to convert ticks to MSEC in the case it is changed
    }
    tmsec = GPTIMER_TICKS_TO_MS(tmsec); // spicyyyy 
    for(int i = 0; i < SPEED_SIZE; i++){
        
    }
    // updated the old time for next function call
    tmsec_old = tmsec;
    // reset the timer count to 0
    ESP_ERROR_CHECK(gptimer_set_raw_count(SMA_timer, 0));
    // increment iter
    iter++;
    // clamp the values using the scaling function
    float scale = 1 / fabsf(max_in_arr(speedsBuffer, sizeof(speedsBuffer)));
    // loop to apply this for all values in speedsBuffer
    for(int i = 0; i < size; i++){
        *(speedsBuffer + i) *= scale;
    }
}

void update_speeds(float* pMtrSpeeds){
    // assumes speeds is 4 in length
    for(int i = 0; i < 4; i++){
        speeds[i] = *(pMtrSpeeds + i);
    }
}

void set_pwm_dc(void){
    // dc to ticks(on) = dc * ticks / 100
    // but we have 100 ticks meaning ticks(on) is just dc
    // need to typecast into U32 because it expects it. This means that the DC value loses some "resolution" / accuracy
    ESP_LOGI("Motors", "Settings Speeds. A");
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motora_cmpr, (uint32_t) ((speeds[0])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorb_cmpr, (uint32_t) ((speeds[1])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motorc_cmpr, (uint32_t) ((speeds[2])*PERIOD_TICKS/100)));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(motord_cmpr, (uint32_t) ((speeds[3])*PERIOD_TICKS/100)));
}

void set_speed(int tmsec){
    // since most are controlled like a servo, we need to control with pulse width rather than duty cycle.
    // to be used ONLY with the dribbler function, though realistically *could* be used with the motors (to no merit however)
    // NEEDS TO BE TESTED
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(dribbler_comparator, (uint32_t) (PW_TO_DC(tmsec) * PERIOD_TICKS/100)));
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

    // To-Do:
    // Arming command:
    // so here is the deal - ESP32servo actually uses LEDC, which is kinda wierd, so we are gonna make our own "servo.h" library :3
    // according to "research", the cheap ESCs should be a BLHeli knock-off, meaning the sequence should be:
    // [INSERT RESEARCH HERE]
    
    vTaskDelay(pdMS_TO_TICKS(50)); // need a small delay after sending arming sequence
    // Set speed to 0 (no movement) by default 
    
}

