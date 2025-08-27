#ifndef EEPROM_H
#define EEPROM_H
    #include "driver/gpio.h"
    // 1K and 2K have the same addresses, but still have this version check
    #ifdef EEPROM_1K
        #define ADDR_A 
        #define ADDR_B
        #define ADDR_C
    #endif
    #ifdef EEPROM_2K
        #define ADDR_A 
        #define ADDR_B 
        #define ADDR_C 
    #endif

    // pin definitions
    #define WP GPIO_NUM_14
    

#endif