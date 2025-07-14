#ifndef KICKER_H
#define KICKER_H
// just a very simple library for handling the timing of the kicker discharge
    #include <stdio.h>
    #include "string.h"
    #include "freertos/FreeRTOS.h"
    #include "freertos/timers.h"
    #include "freertos/task.h"
    #include "driver/gpio.h"
    #include "esp_log.h"
    #include "inttypes.h"
    // Constants
    #define TCHARGEDMSEC 4400  // 5RC constants
    #define TDISCHARGEMSEC TCHARGEDMSEC
    #define KICKERF 45
    #define KICKERB 41

    // Quick macros
    #define KICKF do{gpio_set_level(KICKERF, 1);} while(0);
    #define KICKB do{gpio_set_level(KICKERB, 1);} while(0);

    void init_kicker(void);
    // mutators
    bool can_be_kicked(void);
    void kicker_status_updated(bool status);

#endif