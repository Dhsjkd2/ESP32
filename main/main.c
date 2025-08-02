#include <stdio.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_task_wdt.h"

// libraries
#include "comms_i2c.h"
#include "motor_math.h"
#include "comms_uart.h"
//#include "statemachine.h"
#include "kicker.h"
//#include "statedefs.h"
// defines
#ifndef CAMMS_DEBUG
    #define CAMMS_DEBUG
#endif
//#define FAST_MODE // for the BNO fast mode (400khz)

// static + const variables

// FreeRTOS
SemaphoreHandle_t robot_data_semaphore = NULL;

// function declarations
inline void enable_motors(void);
inline void disable_motors(void);

static void main_task(void* pParameters){
    // init bno055
    float yaw = 0.0f;
    bno_comms_init(BNO055_PORT);
    struct bno055_t config_settings = {0};
    init_bno055(&config_settings);

    motors_init();
    // create camera task
    camera_comms_init();
    // create main I2C bus task
    I2C_comms_init();
    // init dribbler
    dribbler_init();

    // create data semaphore
    robot_data_semaphore = xSemaphoreCreateBinary();
    xSemaphoreTake(robot_data_semaphore, portMAX_DELAY); // take the semaphore 

    esp_task_wdt_add(NULL);
    for(;;){
        // take camera command and find move dir
        
        // Calculate speeds
        move_polar(current_robot.robot_move_dir, current_robot.robot_move_pwr, current_robot.yaw);
        // Move motors
        motors_move(false);
        // send data to Pi?
    }
}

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
    uint8_t data[4] = {'A', 'B', 'C', 'D'};
    uint8_t recv_data[4] = {0, 0, 0, 0};
    uint8_t checksum;
    int increment = 1;
    enable_motors();

    // create tasks
    for(;;)
    {
        memset(&recv_data[0], 0, 4);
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
        pico_write(&data[0], sizeof(data)/sizeof(uint8_t));
        pico_read(&recv_data[0], &checksum, 4);
        if(checksum == crc8f(0x00, 4, &recv_data[0])){
            ESP_LOG_BUFFER_HEX_LEVEL("I2C PICO RX", recv_data, 4, ESP_LOG_INFO);
        }else{
            ESP_LOGE("Main", "Checksum did not match...");
        }
        
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    //xTaskCreate();
}

inline void enable_motors(void){
    gpio_set_level(GPIO_NUM_39, 1);
}

inline void disable_motors(void){
    gpio_set_level(GPIO_NUM_39, 0);
}
