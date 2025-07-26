#include <stdio.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_task_wdt.h"

// libraries
#include "comms_i2c.h"
#include "motor_math.h"
#include "comms_uart.h"
#include "statemachine.h"
#include "kicker.h"
// defines
#ifndef CAMMS_DEBUG
    #define CAMMS_DEBUG
#endif
#define FAST_MODE // for the BNO fast mode (400khz)

// static + const variables

// function declarations
inline void enable_motors(void);
inline void disable_motors(void);


void app_main(void)
{
    // setup
    float yaw = 0.0f;
    I2C_comms_init();
    
    // first actually init the comms
    vTaskDelay(pdMS_TO_TICKS(1000));
    bno_comms_init(BNO055_PORT);
        
    
    // then setup the BNO HAL
    vTaskDelay(pdMS_TO_TICKS(25));
    struct bno055_t config_settings = {0};
    init_bno055(&config_settings);
    
    //loop
    motors_init();
    int counter = 0;
    camera_comms_init();
    //uint8_t data[4] = {'A', 'B', 'C', 'D'};
    uint8_t recv_data;
    int increment = 1;
    enable_motors();
    init_kicker();

    // create tasks
    for(;;)
    {
        recv_data = 0;
        // update yaw + print
        bno055_convert_float_euler_h_deg(&yaw);
        ESP_LOGI("BNO_YAW", "Current yaw: %f", yaw);

        //__asm__ __volatile__("nop");
        if(counter == 0){
            increment = 1;
        }
        if(counter == 100){
            increment = -1;
        }
        counter = counter + increment;
        float current_speeds[4] = {counter, counter, counter, counter};
        //update_speeds(&current_speeds[0]);
        //set_pwm_dc();
        
        //ESP_LOGI("MOTORS", "SETTING SPEEDS...");
        counter = counter + increment;

        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
}

inline void enable_motors(void){
    gpio_set_level(GPIO_NUM_39, 1);
}

inline void disable_motors(void){
    gpio_set_level(GPIO_NUM_39, 0);
}
