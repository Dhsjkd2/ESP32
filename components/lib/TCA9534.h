#ifndef TCA9534_H
#define TCA9534_H

    #define TCA9534_ADDR 0x20

    #define TCA9534_REGISTER_INPUT_PORT 0x00
    #define TCA9534_REGISTER_OUTPUT_PORT 0x01
    #define TCA9534_REGISTER_POLARITY_INVERT 0x02
    #define TCA9534_REGISTER_CONFIGURATION 0x03

    #define MASK_LAST_BITS 0xF0
    
    // switch masks
    #define SW1_MASK 1u << 1
    #define SW2_MASK 1u << 3
    #define SW3_MASK 1u << 0
    #define SW4_MASK 1u << 1



#endif