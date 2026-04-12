#ifndef ADNS9800_H
#define ADNS9800_H

// Registers
#define REG_Product_ID                           0x00
#define REG_Revision_ID                          0x01
#define REG_Motion                               0x02
#define REG_Delta_X_L                            0x03
#define REG_Delta_X_H                            0x04
#define REG_Delta_Y_L                            0x05
#define REG_Delta_Y_H                            0x06
#define REG_SQUAL                                0x07
#define REG_Pixel_Sum                            0x08
#define REG_Maximum_Pixel                        0x09
#define REG_Minimum_Pixel                        0x0a
#define REG_Shutter_Lower                        0x0b
#define REG_Shutter_Upper                        0x0c
#define REG_Frame_Period_Lower                   0x0d
#define REG_Frame_Period_Upper                   0x0e
#define REG_Configuration_I                      0x0f
#define REG_Configuration_II                     0x10
#define REG_Frame_Capture                        0x12
#define REG_SROM_Enable                          0x13
#define REG_Run_Downshift                        0x14
#define REG_Rest1_Rate                           0x15
#define REG_Rest1_Downshift                      0x16
#define REG_Rest2_Rate                           0x17
#define REG_Rest2_Downshift                      0x18
#define REG_Rest3_Rate                           0x19
#define REG_Frame_Period_Max_Bound_Lower         0x1a
#define REG_Frame_Period_Max_Bound_Upper         0x1b
#define REG_Frame_Period_Min_Bound_Lower         0x1c
#define REG_Frame_Period_Min_Bound_Upper         0x1d
#define REG_Shutter_Max_Bound_Lower              0x1e
#define REG_Shutter_Max_Bound_Upper              0x1f
#define REG_LASER_CTRL0                          0x20
#define REG_Observation                          0x24
#define REG_Data_Out_Lower                       0x25
#define REG_Data_Out_Upper                       0x26
#define REG_SROM_ID                              0x2a
#define REG_Lift_Detection_Thr                   0x2e
#define REG_Configuration_V                      0x2f
#define REG_Configuration_IV                     0x39
#define REG_Power_Up_Reset                       0x3a
#define REG_Shutdown                             0x3b
#define REG_Inverse_Product_ID                   0x3f
#define REG_Snap_Angle                           0x42
#define REG_Motion_Burst                         0x50
#define REG_SROM_Load_Burst                      0x62
#define REG_Pixel_Burst                          0x64

// Device pins (placeholders for now)
#define ADNS9800_PIN_MISO     GPIO_NUM_10
#define ADNS9800_PIN_MOSI     GPIO_NUM_46
#define ADNS9800_PIN_SCK      GPIO_NUM_11
#define ADNS9800_PIN_CS       GPIO_NUM_9

// Device config settings
#define ADNS9800_SPI_CLOCK_HZ    2000000 // 2 MHz
#define ADNS9800_SPI_QUEUE_SIZE 7
#define ADNS9800_SPI_MAX_TRANSFER_SIZE   128
#define ADNS9800_CPI_MAX 8200

// Funky macros
#define ADNS_COMS_START gpio_set_level(ADNS9800_PIN_CS, 0);
#define ADNS_COMS_END gpio_set_level(ADNS9800_PIN_CS, 1);

// Typedef to store overview of mouse movement
typedef struct {
    int delta_x;
    int delta_y;
    int vel_x;
    int vel_y;
    int64_t t;
    int dist; // Euclidian distance moved from origin
} mouse_movement_t;

void adns9800_init(mouse_movement_t* pMouseData); // Initialise the sensor + spawns task to read data and process

void adns9800_reset(); // Resets the accumulated movement

#endif