#include "statedefs.h"
#include "motor_math.h"


current_data_robot_t current_robot = ROBOT_STRUCT_INIT_DEFAULT;
SemaphoreHandle_t robot_data_semaphore = NULL;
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
    robot_timer_t* pTimer = (robot_timer_t*) pvTimerGetTimerID(xTimer);
    if(pTimer){
        // if the timer pointer isn't null
        pTimer->running = false;
    }
    atomic_store(&reset_flag, true);
    RD_LOCK
    current_robot.robot_move_dir = -1.0f;
    current_robot.robot_move_pwr = 0.0f;
    current_robot.x_comp = 0.0f;
    current_robot.y_comp = 0.0f;
    current_robot.dribbler_dc = 0.0f;
    RD_UNLOCK
    MOTORS_OFF
    set_dribbler_speed(0.0f);
}

void init_robot_timer(robot_timer_t* pTimer){
    // Setup the timer in one-shot mode
    pTimer->timer = xTimerCreate(
        "command_timeout",
        pdMS_TO_TICKS(MAX_CAMERA_CMD_TIMEOUT_MS),
        pdFALSE,
        pTimer,
        robot_data_timeout_callback
    );
    if(pTimer->timer == NULL){
        ESP_LOGE("Robot timer", "Couldn't initialise camera command timeout timer...");
        return;
    }
    pTimer->running = true;
    xTimerStart(pTimer->timer, 0);
}
void restart_timer(robot_timer_t* pTimer){
    // can only restart if it isn't running anymore
    if(pTimer->timer){
        if(!pTimer->running){
            xTimerStart(pTimer->timer, 0);
        }
    }
}
void reset_timer(robot_timer_t* pTimer){
    // can only reset if it is actually running
    if(pTimer->timer){
        if(pTimer->running){
            xTimerReset(pTimer->timer, 0);
        }
    }
}
