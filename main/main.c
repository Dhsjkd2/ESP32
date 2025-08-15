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
#include "statedefs.h"
#include "PID.h"
// defines
#ifndef CAMMS_DEBUG
    #define CAMMS_DEBUG
#endif
#define MOTORS_OFF gpio_set_level(GPIO_NUM_39, 0);
#define MOTORS_ON  gpio_set_level(GPIO_NUM_39, 1);

#define FAST_MODE // for the BNO fast mode (400khz)

// static + const variables


// function declarations
inline void enable_motors(void);
inline void disable_motors(void);

static void main_task(void* pParameters){
    const char* TAG = "Main Task";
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
    ESP_LOGI(TAG, "Yaw offset: %f", yaw_offset);

    motors_init();
    MOTORS_OFF
    // create camera task
    camera_comms_init();
    // create main I2C bus task
    I2C_comms_init();
    // init dribbler
    dribbler_init();
    // timer
    int64_t begin = 0;
    int64_t end = 0;
    // watchdog
    esp_task_wdt_add(NULL);
    MOTORS_OFF

    #ifdef SAFE_MODE
    // add a timer for a camera cmd timeout
    robot_master_timer_init();
    #endif

    for(;;){
        // reset wdt
        esp_task_wdt_reset();
        // update yaw + with offset
        bno055_convert_float_euler_h_deg(&yaw_raw);
        true_yaw = fmodf(yaw_raw - yaw_offset + 360, 360.0f); // prevent negative yaw
        MOTORS_ON
        RD_LOCK
        MOTORS_BRAKE
        RD_UNLOCK
        /*
        if(xSemaphoreTake(xCameraTaskMain, portMAX_DELAY)){
            // wait for valid camera data
            if(xSemaphoreTake(xUartMutex, pdMS_TO_TICKS(500)) && xSemaphoreTake(robot_data_semaphore, pdMS_TO_TICKS(MAX_ROBOT_SEM_TIMEOUT_MS))){
                // populate camera data struct
                uint8_t camera_data_buf[CAMERA_BUFFER_SIZE_TX] = {0};
                current_robot.yaw = true_yaw;
                Camera_data_packet.button_states = current_robot.buttons_mask;
                Camera_data_packet.line_dir = current_robot.line_dir;
                Camera_data_packet.line_dist = current_robot.line_dist;
                Camera_data_packet.yaw = current_robot.yaw;
                pb_ostream_t camera_data_stream = pb_ostream_from_buffer(camera_data_buf, CAMERA_BUFFER_SIZE_TX);
                if(!pb_encode(&camera_data_stream, UndercarriageInfo_fields, &Camera_data_packet)){
                    ESP_LOGE("Main", "Cannot encode data...");
                }
                camera_write(&camera_data_buf[0], camera_data_stream.bytes_written);
                // now read the data from the camera
                current_robot.desired_colour = Camera_CMD.desired_colour;
                current_robot.robot_move_dir = Camera_CMD.move_dir;
                current_robot.robot_move_pwr = Camera_CMD.move_pwr;
                current_robot.x_comp = Camera_CMD.x_comp;
                current_robot.y_comp = Camera_CMD.y_comp;
                current_robot.control = Camera_CMD.control;
                current_robot.running = Camera_CMD.running;
                current_robot.desired_threshold = Camera_CMD.desired_threshold;
                //ESP_LOGI("Main", "CMD move direction: %f", current_robot.robot_move_dir);
                // determine which method to use
                MOTORS_ON
                if(!current_robot.running){
                    // stop motors
                    MOTORS_OFF
                }else if(current_robot.robot_move_dir == MOTOR_BRAKE_DIR){
                    MOTORS_BRAKE
                }else if(current_robot.line_dir == LINE_NOT_FOUND){
                    move_polar(current_robot.robot_move_dir, current_robot.robot_move_pwr, current_robot.yaw);
                }else{
                    move_vector(current_robot.x_comp, current_robot.y_comp, current_robot.yaw, current_robot.control);
                }
                xSemaphoreGive(robot_data_semaphore);
                xSemaphoreGive(xUartMutex);
            } 
            motors_move(); 
        }
        */
    }
}

void app_main(void)
{
    puts("Starting main task...\n");
    xTaskCreatePinnedToCore(main_task, "Main Task", 16000, NULL, configMAX_PRIORITIES - 1, NULL, 0);
}

