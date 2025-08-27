#include "statedefs.h"
#include "statemachine.h"

current_data_robot_t current_robot = ROBOT_STRUCT_INIT_DEFAULT;
SemaphoreHandle_t robot_data_semaphore = NULL;
TimerHandle_t robot_timer = NULL;
static TimerHandle_t cmd_timeout_timer = NULL;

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


void robot_init(void){
    robot_data_semaphore = xSemaphoreCreateMutex();
    xSemaphoreTake(robot_data_semaphore, portMAX_DELAY);
    xSemaphoreGive(robot_data_semaphore);
}

static void timeout_callback_default(TimerHandle_t xTimer){
    // try acquire the data semaphore without blocking
    /*
    if(xSemaphoreTake(robot_data_sempahore, 0)){

    }
    */
}

void arm_timeout_cmd(uint32_t timeout){
    cmd_timeout_timer = xTimerCreate("CMD timeout", pdTICKS_TO_MS(timeout), pdFALSE, NULL, timeout_callback_default);
    xTimerStart(cmd_timeout_timer, 0);
}