#ifndef COMMS_I2C_H
#define COMMS_I2C_H

//includes
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "driver/i2c_master.h"
#include "driver/i2c_types.h"
#include "bno055.h"
#include "stusb4710.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
// protobuf stuff
#include "pb_encode.h"
#include "pb_decode.h"
#include "line_sensor.pb.h"
#include "comms_uart.h" // use the CRC function implemented here

// global vars
extern struct line_sensor_data_raw;
extern SemaphoreHandle_t xLineMutex;

//defines
// choose Fast mode / normal mode
// default normal mode
#if defined(FAST_MODE)
    #warning Using fast mode for the bno
    #define CLKFREQ 400000
#else
    #define CLKFREQ 100000
#endif
// comm pins
#define BNO055_SDA GPIO_NUM_1
#define BNO055_SCL GPIO_NUM_2
#define MASTER_SDA GPIO_NUM_12
#define MASTER_SCL GPIO_NUM_13
#define BNO055_PORT I2C_NUM_0
#define MASTER_PORT I2C_NUM_1
#define EMPTY_BYTE 0xFF //Note this is not entirely true, as when the flash is wiped, the value signifying an empty byte is 0xFF, but I should zero the memory when using it
#define WRITE 0
#define READ 1
#define PICO_ADDR 0x2D // placeholder
#define PICO_PACKET_SIZE_MAX 30
// handle


// FUNCTIONS
void bno_comms_init(i2c_port_t port);
void I2C_comms_init();
void init_bno055(struct bno055_t* bno055);
s8 bno055_read(u8 addr, u8 reg_addr, u8* reg_data, u8 cnt);
s8 bno055_write(u8 dev_addr, u8 reg_addr, u8 *reg_data, u8 cnt);
s8 master_write(i2c_master_dev_handle_t* dev_handle, u8 dev_addr, u8 reg_addr, u8* reg_data, size_t size);
s8 master_read(i2c_master_dev_handle_t* dev_handle, u8 dev_addr, u8 reg_addr, u8* reg_data, size_t size);
void bno055_delay_ms(u32 tmsec);
uint8_t* pico_read(i2c_master_dev_handle_t* dev_handle, u8 dev_addr, u8* reg_data, u8* checksum);
s8 pico_write(i2c_master_dev_handle_t* dev_handle, u8 pico_addr, u8* reg_data, size_t size);


#endif