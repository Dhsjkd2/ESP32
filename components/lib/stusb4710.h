#ifndef STUSB4710_H
#define STUSB4710_H
    #include <inttypes.h>
    
    // device addr
    #define STUSB_ADDR_1 0x28
    #define STUSB_ADDR_2 0x29
    // define registers
    #define STUSB_BASE_ADDR 0x00
    // note these are only the offset
    #define STUSB_PDO_NUMB 0x70
    #define STUSB_DPM_SRC_PDO1_0 0x71
    #define STUSB_DPM_SRC_PDO1_1 0x72
    #define STUSB_DPM_SRC_PDO1_2 0x73
    #define STUSB_DPM_SRC_PDO1_3 0x74
    #define STUSB_DPM_SRC_PDO2_0 0x75
    #define STUSB_DPM_SRC_PDO2_1 0x76
    #define STUSB_DPM_SRC_PDO2_2 0x77
    #define STUSB_DPM_SRC_PDO2_3 0x78
    #define STUSB_DPM_SRC_PDO3_0 0x79
    #define STUSB_DPM_SRC_PDO3_1 0x7A
    #define STUSB_DPM_SRC_PDO3_2 0x7B
    #define STUSB_DPM_SRC_PDO3_3 0x7C
    #define STUSB_DPM_SRC_PDO4_0 0x7D
    #define STUSB_DPM_SRC_PDO4_1 0x7E
    #define STUSB_DPM_SRC_PDO4_2 0x7F
    #define STUSB_DPM_SRC_PDO4_3 0x80
    #define STUSB_DPM_SRC_PDO5_0 0x81
    #define STUSB_DPM_SRC_PDO5_1 0x82
    #define STUSB_DPM_SRC_PDO5_2 0x83
    #define STUSB_DPM_SRC_PDO5_3 0x84
    
    // USB PD stuff
    extern const uint8_t PDO_25W[4];
    extern const uint8_t PDO_15W[4];

    





#endif