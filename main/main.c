#include <stdio.h>
#include <stdint.h>
#include "esp_check.h"
#include "esp_task_wdt.h"
#include "esp_system.h"
#include "esp_heap_caps.h"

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


#define FAST_MODE // for the BNO fast mode (400khz)

// static + const variables
const char* reset_tag = "Reset Reason";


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
    // init dribbler + motors + kicker
    motors_init();
    dribbler_init();
    //init_kicker();
  
    // create camera task
    camera_comms_init();
    // init data struct
    robot_init();
    // init bno055
    volatile float yaw_raw = 0.0f;
    volatile float true_yaw = 0.0f;
    volatile float yaw_offset = 0.0f;
    bno_comms_init(BNO055_PORT);
    struct bno055_t config_settings = {0};
    init_bno055(&config_settings);
    // determine initial offset

    // start stop motors
    bool mtr_lock = false;
    
    bno055_convert_float_euler_h_deg(&yaw_offset);
    //ESP_LOGI(TAG, "Yaw offset: %f", yaw_offset);

    // create main I2C bus task
    QueueHandle_t btn_event_queue = I2C_comms_init();

    // watchdog
    esp_task_wdt_add(NULL);

    // Initialise robot timer
    robot_timer_t robot_timer = {0};
    init_robot_timer(&robot_timer);
    for(;;){
        esp_task_wdt_reset();
        // Just update yaw regardless
        bno055_convert_float_euler_h_deg(&yaw_raw);
        true_yaw = fmodf(yaw_raw - yaw_offset + 360.0f, 360.0f); // prevent negative yaw
        // Got a command, then start moving
        ESP_LOGI(TAG, "True yaw: %f", true_yaw);
        vTaskDelay(pdMS_TO_TICKS(100));
        /*
        if(xSemaphoreTake(xCameraTaskMain, portMAX_DELAY)){
            reset_timer(&robot_timer);
            //ESP_LOGI(TAG, "Got a valid command!");
            // wait for valid camera data
            if(xSemaphoreTake(robot_data_semaphore, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS)) && xSemaphoreTake(xUartMutex, UART_MAX_LOCK_TIME)){
                // populate camera data struct
                uint8_t camera_data_buf[CAMERA_BUFFER_SIZE_TX] = {0};
                if(current_robot.target_yellow){
                    Camera_data_packet.goal_yellow = true;
                    Camera_data_packet.goal_blue = false;
                }else{
                    Camera_data_packet.goal_yellow = false;
                    Camera_data_packet.goal_blue = true;
                }
                Camera_data_packet.line_dir = current_robot.line_dir;
                Camera_data_packet.line_dist = current_robot.line_dist;
                Camera_data_packet.yaw = current_robot.yaw;
                Camera_data_packet.ball_front = current_robot.ball_front;
                Camera_data_packet.ball_back = current_robot.ball_back;
                pb_ostream_t camera_data_stream = pb_ostream_from_buffer(camera_data_buf, CAMERA_BUFFER_SIZE_TX);
                if(!pb_encode(&camera_data_stream, UndercarriageInfo_fields, &Camera_data_packet)){
                    //ESP_LOGE("Main", "Cannot encode data...");
                }else{
                    camera_write(&camera_data_buf[0], camera_data_stream.bytes_written);
                }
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
                current_robot.dribbler_dc = Camera_CMD.dribbler_speed;
                // Check what PID the camera wants
                // TO-DO: allow camera to set the target yaw
                switch(Camera_CMD.PID_target){
                    case 0:
                        current_robot.orientation = imu_correction(PID_ENEMY, Camera_CMD.desired_yaw, current_robot.yaw);
                        break;
                    case 1:
                        current_robot.orientation = imu_correction(PID_DEFAULT, Camera_CMD.desired_yaw, current_robot.yaw);
                        break;
                    case 2:
                        current_robot.orientation = imu_correction(PID_BALL, Camera_CMD.desired_yaw, current_robot.yaw);
                        break;
                    default:
                        // If it doesn't exist or smth, just use default 
                        current_robot.orientation = imu_correction(PID_DEFAULT, Camera_CMD.desired_yaw, current_robot.yaw);
                        break;
                }   
                //ESP_LOGI("Main", "CMD move direction: %f", current_robot.robot_move_dir);
                // determine which method to use
                //ESP_LOGI(TAG, "Chosen direction: %f", current_robot.robot_move_dir);
                if(!current_robot.running){
                    // stop motors
                    MOTORS_OFF
                }else if(current_robot.running){
                    MOTORS_ON
                }
                if(current_robot.robot_move_dir == MOTOR_BRAKE_DIR){
                    MOTORS_BRAKE(current_robot.orientation) 
                }else if((current_robot.line_dir) == LINE_NOT_FOUND){
                    move_polar(current_robot.robot_move_dir, current_robot.robot_move_pwr, current_robot.orientation);
                }else{
                    move_polar(current_robot.robot_move_dir, current_robot.robot_move_pwr, current_robot.orientation);
                    //move_vector(current_robot.x_comp, current_robot.y_comp, current_robot.orientation, current_robot.line_dir + current_robot.yaw, true);
                }
                // After moving, process dribbler (and other less critical stuff)
                set_dribbler_speed(current_robot.dribbler_dc * 100.0f);
                xSemaphoreGive(robot_data_semaphore);
                xSemaphoreGive(xUartMutex);
                //heap_caps_check_integrity_all(true);
            }
            
        }
        */
        button_event_t current_event;
        if(xQueueReceive(btn_event_queue, &current_event, 0)){
            switch(current_event){
                case YAW_RST:
                    bno055_convert_float_euler_h_deg(&yaw_offset);
                    ESP_LOGI("YAW_RST", "Reset yaw offset to %f", yaw_offset);
                    break;
                case SWITCH_GOALS:
                    RD_LOCK
                    current_robot.target_yellow = !current_robot.target_yellow;
                    RD_UNLOCK
                    break;
                case START_STOP:
                    bool current = false;
                    RD_LOCK
                    current_robot.running = !current_robot.running;
                    current = current_robot.running;
                    RD_UNLOCK
                    if(!current) mtr_lock = true else if(current) mtr_lock = false;
                    break;
                case BUTTON_4:
                    break;
                case BUTTON_5:
                    break;
                case BUTTON_6:
                    break;
            }
        }
        if(mtr_lock) MOTORS_OFF
        move_motors();
        // reset wdt
        esp_task_wdt_reset();
        if(!robot_timer.running){
            // timeout was triggered, re-arm timer
            restart_timer(&robot_timer);
        }
    }
}

void app_main(void)
{
    /*
    puts("Starting main task...\n");
    xTaskCreatePinnedToCore(main_task, "Main Task", 16000, NULL, configMAX_PRIORITIES - 1, NULL, 0);
    */
    I2C_comms_init();
    
    for(;;){
        ESP_LOGI("App Main", "Main task running...");
        vTaskDelay(pdMS_TO_TICKS(500));
        readTCA();
    }
    
}
