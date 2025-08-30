#include "statedefs.h"


current_data_robot_t current_robot = ROBOT_STRUCT_INIT_DEFAULT;
SemaphoreHandle_t robot_data_semaphore = NULL;
static TimerHandle_t robot_timer = NULL;
_Atomic bool reset_flag = false;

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

static void robot_data_timeout_callback(TimerHandle_t xTimer){
    if(xSemaphoreTake(robot_data_semaphore, 0)){
        robot_data_clr();
        MOTORS_OFF
        xSemaphoreGive(robot_data_semaphore);
    }else{
        atomic_store(&reset_flag, true);
    }
}

void start_robot_data_timer(void){
    // Setup the timer in one-shot mode
    robot_timer = xTimerCreate(
        "command_timeout",
        pdMS_TO_TICKS(MAX_CAMERA_CMD_TIMEOUT_MS),
        pdFALSE,
        robot_data_timeout_callback
    );
    if(robot_timer == NULL){
        ESP_LOGE("Robot timer", "Couldn't initialise camera command timeout timer...");
    }
    xTimerStart(robot_timer, 0);
}

void reset_timer(void){
    // Add a guard to see if the timer has been initialised
    if(robot_timer){
        xTimerReset(robot_timer, 0);
    }
}