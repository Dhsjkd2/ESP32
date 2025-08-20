#include "statedefs.h"
#include "statemachine.h"

current_data_robot_t current_robot = ROBOT_STRUCT_INIT_DEFAULT;
SemaphoreHandle_t robot_data_semaphore = NULL;
TimerHandle_t robot_timer = NULL;

void robot_data_clr(void){
    RD_LOCK
    // brake if not recv data for timeout
    current_robot.robot_move_dir = -1.0f;
    current_robot.robot_move_pwr = 0.0f;
    current_robot.x_comp = 0.0f;
    current_robot.y_comp = 0.0f;
    current_robot.running = false;
    RD_UNLOCK
}

static void xMainTimerCallback(TimerHandle_t xTimer){
    // This function is responsible for clearing the robot commands in the case of an unresponsive camera to prevent going out of bounds
    robot_data_clr();
}

void robot_init(void){
    robot_data_semaphore = xSemaphoreCreateMutex();
    xSemaphoreTake(robot_data_semaphore, portMAX_DELAY);
    xSemaphoreGive(robot_data_semaphore);
}

void robot_master_timer_init(void){
    robot_timer = xTimerCreate("Eye of Sauron", pdMS_TO_TICKS(MAX_CAMERA_CMD_TIMEOUT_MS), pdTRUE, NULL, xMainTimerCallback);
    if(robot_timer == NULL){
        ESP_LOGE("Robot", "Failed to create robot timer...");
    }
}

