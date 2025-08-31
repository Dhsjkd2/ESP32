#include "statedefs.h"


current_data_robot_t current_robot = ROBOT_STRUCT_INIT_DEFAULT;
SemaphoreHandle_t robot_data_semaphore = NULL;
static TimerHandle_t robot_timer = NULL;
_Atomic bool reset_flag = false;

static void dump_struct_to_console(void){
    const char* TAG = "Robot data dump";
    ESP_LOGI(TAG, "======== Robot State Dump ========");
    // Line sensor
    ESP_LOGI(TAG, "Line: on_line=%d, out=%d, dir=%.2f, dist=%.2f, control=%d",
             current_robot.is_on_line,
             current_robot.is_out,
             current_robot.line_dir,
             current_robot.line_dist,
             current_robot.control);

    // Localisation
    ESP_LOGI(TAG, "Self pos: x=%" PRId32 ", y=%" PRId32,
             current_robot.self_pos[0], current_robot.self_pos[1]);

    // Motors
    ESP_LOGI(TAG, "Move: dir=%.2f, pwr=%.2f, x_comp=%.2f, y_comp=%.2f, running=%d",
             current_robot.robot_move_dir,
             current_robot.robot_move_pwr,
             current_robot.x_comp,
             current_robot.y_comp,
             current_robot.running);

    // Kicker
    ESP_LOGI(TAG, "Kicker: can_kick_f=%d, can_kick_b=%d",
             current_robot.can_kick_f,
             current_robot.can_kick_b);

    // Gyro
    ESP_LOGI(TAG, "Gyro: yaw_offset=%.2f, yaw=%.2f, orientation=%.2f",
             current_robot.yaw_offset,
             current_robot.yaw,
             current_robot.orientation);

    // Buttons
    ESP_LOGI(TAG, "Buttons mask=0x%02X", current_robot.buttons_mask);

    // LEDs
    ESP_LOGI(TAG, "LEDs: desired_colour=0x%08" PRIX32 ", threshold=%.2f",
             current_robot.desired_colour,
             current_robot.desired_threshold);

    ESP_LOGI(TAG, "==================================");
}

void robot_data_clr(void){
    RD_LOCK
    // brake if not recv data for timeout
    current_robot.robot_move_dir = -1.0f;
    current_robot.robot_move_pwr = 0.0f;
    current_robot.x_comp = 0.0f;
    current_robot.y_comp = 0.0f;
    current_robot.running = false;
    //dump_struct_to_console(); // can be commented out. Just for debugging temporarily
    RD_UNLOCK
}


void robot_init(void){
    robot_data_semaphore = xSemaphoreCreateMutex();
    xSemaphoreTake(robot_data_semaphore, portMAX_DELAY);
    xSemaphoreGive(robot_data_semaphore);
}

static void robot_data_timeout_callback(TimerHandle_t xTimer){
    //ESP_LOGI("Command Timeout", "Timeout triggered!");
    atomic_store(&reset_flag, true);
}

void start_robot_data_timer(void){
    // Setup the timer in one-shot mode
    robot_timer = xTimerCreate(
        "command_timeout",
        pdMS_TO_TICKS(MAX_CAMERA_CMD_TIMEOUT_MS),
        pdFALSE,
        NULL,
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