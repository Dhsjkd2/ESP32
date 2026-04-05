#ifndef COMMS_UART_H
#define COMMS_UART_H
#undef CAMMS_DEBUG

// includes
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "esp_log.h"
#include "esp_check.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "pb.h"
#include "pb_common.h"
#include "pb_decode.h"
#include "pb_encode.h"
#include "camera_data.pb.h"

#define CAMERA_UART_CHANNEL UART_NUM_2
#define CAMERA_RX GPIO_NUM_21
#define CAMERA_TX GPIO_NUM_47
#define CAMERA_BUFFER_SIZE_RX 256 // placeholder
#define CAMERA_BUFFER_SIZE_TX CAMERA_BUFFER_SIZE_RX
#define QUEUE_SIZE 5
#define CAMMS_DEBUG

// cool macros
#define COPY_IF_FOUND(field) \
    if(Camera_CMD.has_##field){ \
        current_robot.field = Camera_CMD.field; \
    }

#if defined(FASTMODE)
    #warning Using 460800 baud rate for the camera, glitches more prone
    #define BAUD_RATE_CAM 460800
#else
    #define BAUD_RATE_CAM 115200
#endif

#define UART_MAX_LOCK_TIME pdMS_TO_TICKS(250)
#define UART_LOCK   if(xSemaphoreTake(xUartMutex, UART_MAX_LOCK_TIME)){
#define UART_UNLOCK xSemaphoreGive(xUartMutex);}else{ESP_LOGE("UART", "Cannot acquire camera data sem...");}

// message type
typedef enum {
    MSG_DATA = 0x1C,
    MSG_BTNS = 0x1D,
}message_type_t;

//NEED THE PBs!
extern SemaphoreHandle_t xUartMutex;
extern SemaphoreHandle_t xCameraTaskMain;
extern UndercarriageCMD Camera_CMD;
extern UndercarriageInfo Camera_data_packet;


esp_err_t camera_comms_init(void); // set the comm pins + config the driver
void camera_write(uint8_t* data, int cnt, message_type_t type); // write data to the camera, with a header and crc
void camera_read(uint8_t* data_buff, size_t size);
// wrapper camera functions


// CRC function
uint8_t crc8f(uint8_t crc, size_t size, uint8_t* pBuffer);


#endif