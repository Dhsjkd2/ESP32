#include "kicker.h"

static TimerHandle_t kicker_timer = NULL;
static bool can_kick = false;

static void vUpdateKickerStatus(TimerHandle_t xTimer){
    can_kick = true;
    ESP_LOGI("Kicker", "Cap charged and ready to go!");
}


void init_kicker(void){
    kicker_timer = xTimerCreate("Kicker Timer", pdMS_TO_TICKS(4400), pdTRUE, NULL, vUpdateKickerStatus);
    if(kicker_timer == NULL){
        ESP_LOGE("Kicker", "Failed to create timer, aborting...");
        return;
    }
    // init GPIO pins too
    gpio_set_direction(KICKERF, GPIO_MODE_OUTPUT);
    gpio_set_direction(KICKERB, GPIO_MODE_OUTPUT);

    // now can use a macro to kick
    can_kick = false;
}


bool can_be_kicked(void){
    return can_kick;
}

void kicker_status_updated(bool status){
    can_kick = status;
}

void start_kicker_timer(void){
    xTimerStart(kicker_timer, 0);
}