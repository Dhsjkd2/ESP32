#include "statedefs.h"
#include "statemachine.h"

current_data_robot_t current_robot = {0};
SemaphoreHandle_t robot_data_sem = NULL;

void robot_data_clr(void){
    RD_LOCK
    memset(&current_robot, 0, sizeof(current_data_robot_t));
    RD_UNLOCK
}