#include <stdio.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_task_wdt.h"
#include "esp_system.h"

// libraries
#include "comms_i2c.h"
#include "motor_math.h"
#include "comms_uart.h"
//#include "statemachine.h"
#include "kicker.h"
#include "statedefs.h"
#include "PID.h"
#include "utils.h"
// defines
#ifndef CAMMS_DEBUG
    #define CAMMS_DEBUG
#endif
#define MOTORS_OFF gpio_set_level(GPIO_NUM_39, 0);
#define MOTORS_ON  gpio_set_level(GPIO_NUM_39, 1);

#define FAST_MODE // for the BNO fast mode (400khz)

// static + const variables
const char* reset_tag = "Reset Reason";

// function declarations
inline void enable_motors(void);
inline void disable_motors(void);

static void print_reset_reason(){
    esp_reset_reason_t system_reset_cause = esp_reset_reason();
    switch(system_reset_cause){
        case ESP_RST_TASK_WDT:
            ESP_LOGI(reset_tag, "Reset due to task watchdog");
            break;
        case ESP_RST_INT_WDT:
            ESP_LOGI(reset_tag, "Reset due to interrupt watchdog");
            break;
        case ESP_RST_WDT:
            ESP_LOGI(reset_tag, "Reset due to other watchdog");
            break;
        default:
            break;
    }
}


static void main_task(void* pParameters){
    const char* TAG = "Main Task";
    // print reset reason
    print_reset_reason();
    // init data struct
    robot_init();
    // init bno055
    float yaw_offset = 0.0f;
    float yaw_raw = 0.0f;
    float true_yaw = 0.0f;
    bno_comms_init(BNO055_PORT);
    struct bno055_t config_settings = {0};
    init_bno055(&config_settings);
    // determine initial offset
    bno055_convert_float_euler_h_deg(&yaw_offset);
    //ESP_LOGI(TAG, "Yaw offset: %f", yaw_offset);

    motors_init();
    dribbler_init();
    // create camera task
    camera_comms_init();
    // create main I2C bus task
    I2C_comms_init();
    // init dribbler
    
    // init the PID
    
    // watchdog
    esp_task_wdt_add(NULL);


    #ifdef SAFE_MODE
    // add a timer for a camera cmd timeout
    robot_master_timer_init();
    #endif
    for(;;){
        // update yaw + with offset
        bno055_convert_float_euler_h_deg(&yaw_raw);
        true_yaw = fmodf(yaw_raw - yaw_offset + 360.0f, 360.0f); // prevent negative yaw
        /*
        if(xSemaphoreTake(xCameraTaskMain, portMAX_DELAY)){
            ESP_LOGI(TAG, "Got a valid command!");
            // wait for valid camera data
            if(xSemaphoreTake(xUartMutex, pdMS_TO_TICKS(500)) && xSemaphoreTake(robot_data_semaphore, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS))){
                // populate camera data struct
                uint8_t camera_data_buf[CAMERA_BUFFER_SIZE_TX] = {0};
                Camera_data_packet.button_states = current_robot.buttons_mask;
                Camera_data_packet.line_dir = current_robot.line_dir;
                Camera_data_packet.line_dist = current_robot.line_dist;
                Camera_data_packet.yaw = true_yaw;
                pb_ostream_t camera_data_stream = pb_ostream_from_buffer(camera_data_buf, CAMERA_BUFFER_SIZE_TX);
                if(!pb_encode(&camera_data_stream, UndercarriageInfo_fields, &Camera_data_packet)){
                    //ESP_LOGE("Main", "Cannot encode data...");
                }
                camera_write(&camera_data_buf[0], camera_data_stream.bytes_written);
                // now read the data from the camera
                current_robot.yaw = true_yaw;
                current_robot.desired_colour = Camera_CMD.desired_colour;
                current_robot.robot_move_dir = Camera_CMD.move_dir;
                current_robot.robot_move_pwr = Camera_CMD.move_pwr;
                current_robot.x_comp = Camera_CMD.x_comp;
                current_robot.y_comp = Camera_CMD.y_comp;
                current_robot.control = Camera_CMD.control;
                current_robot.running = Camera_CMD.running;
                current_robot.desired_threshold = Camera_CMD.desired_threshold;
                current_robot.orientation = imu_correction(PID_DEFAULT, 0.0f, current_robot.yaw);
                //ESP_LOGI("Main", "CMD move direction: %f", current_robot.robot_move_dir);
                // determine which method to use  
                MOTORS_ON
                ESP_LOGI(TAG, "Chosen direction: %f", current_robot.robot_move_dir);
                if(!current_robot.running){
                    // stop motors
                    MOTORS_OFF
                }else if(current_robot.robot_move_dir == MOTOR_BRAKE_DIR){
                    MOTORS_BRAKE(current_robot.orientation) 
                }else if((current_robot.line_dir + current_robot.yaw) == LINE_NOT_FOUND){
                    move_polar(current_robot.robot_move_dir, current_robot.robot_move_pwr, current_robot.orientation);
                }else{
                    move_vector(current_robot.x_comp, current_robot.y_comp, current_robot.orientation, current_robot.line_dir + current_robot.yaw, true);
                }
                xSemaphoreGive(robot_data_semaphore);
                xSemaphoreGive(xUartMutex);
            }
        move_motors();
        }
        */
        // reset wdt
        esp_task_wdt_reset();
    }
}

void app_main(void)
{

    //puts("Starting main task...\n");
    //xTaskCreatePinnedToCore(main_task, "Main Task", 16000, NULL, configMAX_PRIORITIES - 1, NULL, 0);
    motors_init();
    volatile float yaw_offset = 0.0f;
    volatile float yaw_raw = 0.0f;
    volatile float true_yaw = 0.0f;
    bno_comms_init(BNO055_PORT);
    vTaskDelay(pdMS_TO_TICKS(650));
    struct bno055_t config_settings = {0};
    init_bno055(&config_settings);
    // determine initial offset
    bno055_convert_float_euler_h_deg(&yaw_offset);
    MOTORS_ON
    float true_correction = 0.0f;
    //float test_yaw = -20.0f;
    int64_t time;
    for(;;){
        bno055_convert_float_euler_h_deg(&yaw_raw);
        true_yaw = fmodf(yaw_raw - yaw_offset + 360.0f, 360.0f);
        //true_correction = imu_correction(PID_DEFAULT, 0.0, true_yaw);
        //time = esp_timer_get_time();
        //true_correction = sinf((float) time);
        //ESP_LOGI("Main", "Correction amt: %f", true_correction);
        MOTORS_BRAKE(imu_correction(PID_DEFAULT, 0.0f, true_yaw));
        //MOTORS_BRAKE(true_yaw);
        //ESP_LOGI("MAIN", "True yaw: %f", true_yaw);
        //move_polar(0.0f, 1.0f, imu_correction(PID_DEFAULT, 0.0f, true_yaw));
        move_motors();

        //test_yaw *= -1.0f;
    }

}
