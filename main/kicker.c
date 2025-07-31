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
    gpio_config_t kicker_pin_config = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << KICKERF,
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    // can re-use the struct after configuring the first one to save memory
    ESP_ERROR_CHECK(gpio_config(&kicker_pin_config));
    kicker_pin_config.pin_bit_mask = 1ULL << KICKERB;
    ESP_ERROR_CHECK(gpio_config(&kicker_pin_config));
    // configured the GPIOs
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