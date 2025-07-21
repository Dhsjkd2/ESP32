#include "comms_uart.h"

SemaphoreHandle_t xUartMutex = NULL;
SemaphoreHandle_t xCameraTaskMain = NULL;
CameraData Camera_Data = CameraData_init_zero;

static const uint8_t CRC_Table[] = {
    0x00,0x97,0xB9,0x2E,0xE5,0x72,0x5C,0xCB,
    0x5D,0xCA,0xE4,0x73,0xB8,0x2F,0x01,0x96,
    0xBA,0x2D,0x03,0x94,0x5F,0xC8,0xE6,0x71,
    0xE7,0x70,0x5E,0xC9,0x02,0x95,0xBB,0x2C,
    0xE3,0x74,0x5A,0xCD,0x06,0x91,0xBF,0x28,
    0xBE,0x29,0x07,0x90,0x5B,0xCC,0xE2,0x75,
    0x59,0xCE,0xE0,0x77,0xBC,0x2B,0x05,0x92,
    0x04,0x93,0xBD,0x2A,0xE1,0x76,0x58,0xCF,
    0x51,0xC6,0xE8,0x7F,0xB4,0x23,0x0D,0x9A,
    0x0C,0x9B,0xB5,0x22,0xE9,0x7E,0x50,0xC7,
    0xEB,0x7C,0x52,0xC5,0x0E,0x99,0xB7,0x20,
    0xB6,0x21,0x0F,0x98,0x53,0xC4,0xEA,0x7D,
    0xB2,0x25,0x0B,0x9C,0x57,0xC0,0xEE,0x79,
    0xEF,0x78,0x56,0xC1,0x0A,0x9D,0xB3,0x24,
    0x08,0x9F,0xB1,0x26,0xED,0x7A,0x54,0xC3,
    0x55,0xC2,0xEC,0x7B,0xB0,0x27,0x09,0x9E,
    0xA2,0x35,0x1B,0x8C,0x47,0xD0,0xFE,0x69,
    0xFF,0x68,0x46,0xD1,0x1A,0x8D,0xA3,0x34,
    0x18,0x8F,0xA1,0x36,0xFD,0x6A,0x44,0xD3,
    0x45,0xD2,0xFC,0x6B,0xA0,0x37,0x19,0x8E,
    0x41,0xD6,0xF8,0x6F,0xA4,0x33,0x1D,0x8A,
    0x1C,0x8B,0xA5,0x32,0xF9,0x6E,0x40,0xD7,
    0xFB,0x6C,0x42,0xD5,0x1E,0x89,0xA7,0x30,
    0xA6,0x31,0x1F,0x88,0x43,0xD4,0xFA,0x6D,
    0xF3,0x64,0x4A,0xDD,0x16,0x81,0xAF,0x38,
    0xAE,0x39,0x17,0x80,0x4B,0xDC,0xF2,0x65,
    0x49,0xDE,0xF0,0x67,0xAC,0x3B,0x15,0x82,
    0x14,0x83,0xAD,0x3A,0xF1,0x66,0x48,0xDF,
    0x10,0x87,0xA9,0x3E,0xF5,0x62,0x4C,0xDB,
    0x4D,0xDA,0xF4,0x63,0xA8,0x3F,0x11,0x86,
    0xAA,0x3D,0x13,0x84,0x4F,0xD8,0xF6,0x61,
    0xF7,0x60,0x4E,0xD9,0x12,0x85,0xAB,0x3C
};

static void basic_tx_test(void *arg)
{
    static const char *TX_TASK_TAG = "TX_TASK";
    esp_log_level_set(TX_TASK_TAG, ESP_LOG_INFO);
    uint8_t data[] = {'A', 'B', 'C'};
    while (1) {
        camera_write(&data[0], 3);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

static void basic_rx_test(void* pParameters){
    static const char *RX_TASK_TAG = "RX_TASK";
    uint8_t* data = (uint8_t*) malloc(CAMERA_BUFFER_SIZE_RX + 1);
    while (1) {
        const int rxBytes = uart_read_bytes(CAMERA_UART_CHANNEL, data, CAMERA_BUFFER_SIZE_RX, 1000 / portTICK_PERIOD_MS);
        if (rxBytes > 0) {
            data[rxBytes] = 0;
            ESP_LOGI(RX_TASK_TAG, "Read %d bytes: '%s'", rxBytes, data);
            ESP_LOG_BUFFER_HEXDUMP(RX_TASK_TAG, data, rxBytes, ESP_LOG_INFO);
        }
    }
    free(data);
}

void camera_read(uint8_t* data_buff, size_t size){
    // size is optional... Preferably use it tho.
    // before we read, need to check the size of the RX buffer
    if(!uart_is_driver_installed(CAMERA_UART_CHANNEL)){
        ESP_LOGE("CAMERA COMMS", "Warning: UART driver for uart number %d is not installed", CAMERA_UART_CHANNEL);
        return;
    }
    ESP_LOGI("CAMERA COMMS", "Initiating a read...");
    size_t rx_len = 0;
    /*
    ESP_ERROR_CHECK(uart_get_buffered_data_len(CAMERA_UART_CHANNEL, (size_t*)&rx_len));
    // add check to see if the available buffer is equal to the size of the read
    if(rx_len != size){
        ESP_LOGI("CAMERA_COMMS", "Not enough space in RX buffer. ");
    }
    */
    // actual read
    int ret = uart_read_bytes(CAMERA_UART_CHANNEL, (uint8_t*) data_buff, size, portMAX_DELAY);
    if(ret != size){
        //ESP_ERROR_CHECK(uart_flush_input(CAMERA_UART_CHANNEL));
        ESP_LOGE("CAMERA COMMS", "Read failed: got %d of %d", ret, size);
    }   
}

static void xCameraTask(void* pParameters){
    static const char *TAG = "CameraRXTask"; // task name
    esp_task_wdt_add(NULL); // add the current task to the twdt
    ESP_LOGI(TAG, "Starting camera recieve routine");
    uint8_t start_byte;
    uint8_t end_byte;
    int rx_read_bytes;
    
    for(;;){
        // packet [start][len][PB][crc][end]
        esp_task_wdt_reset();
        start_byte = 0;
        end_byte = 0;
        rx_read_bytes = 0;
        rx_read_bytes = uart_read_bytes(CAMERA_UART_CHANNEL, &start_byte, 1, pdMS_TO_TICKS(500));
        //ESP_LOGI(TAG, "Uart read size: %d. Data: 0x%02x", rx_read_bytes, start_byte);
        
        if(start_byte != 0xAA){ // keep waiting for the start byte
            //ESP_LOGI(TAG, "Start Byte not detected. Got: 0x%02x", start_byte);
            continue;
        }
        
        // read the size of the packet
        uint8_t pb_len_buff;
        
        uart_read_bytes(CAMERA_UART_CHANNEL, &pb_len_buff, 1, pdMS_TO_TICKS(150));
        //ESP_LOGI(TAG, "PB size: %d", pb_len_buff);
        /*
        According to the python test script, the PB test data has a length of 23, and across 2 bytes results in \x17\x00. 0x17 is 23 in binary, hence the 2nd byte of data should be shifted by 8 forward and ored with the first byte
        */
        // read the PB data into an array
        uint8_t data[pb_len_buff];
        uart_read_bytes(CAMERA_UART_CHANNEL, &data[0], pb_len_buff, pdMS_TO_TICKS(50));
        //ESP_LOG_BUFFER_HEX_LEVEL(TAG, data, pb_len_buff, ESP_LOG_INFO);
        // read checksum
        uint8_t checksum = 0;
        uart_read_bytes(CAMERA_UART_CHANNEL, &checksum, 1, pdMS_TO_TICKS(250));
        //ESP_LOGI(TAG, "Read checksum: 0x%02x", checksum);
        uint8_t calculated_checksum = crc8f(0x00, pb_len_buff, &data[0]);
        // if checksum test passes, then keep data, else disregard 
        if(checksum != calculated_checksum){
            ESP_LOGE(TAG, "Checksum test failed. Recieved checksum: 0x%02x. Calculated checksum: 0x%02x", checksum, calculated_checksum);
            uart_flush_input(CAMERA_UART_CHANNEL);
            continue;
        }
        // (ONLY IF PASS ABOVE) pb decode
        pb_istream_t data_stream = pb_istream_from_buffer(data, pb_len_buff);
        const pb_msgdesc_t *fields = CameraData_fields;
        void* dest = &Camera_Data;
        // move the decoded data where it supposed to go
        if(xSemaphoreTake(xUartMutex, pdMS_TO_TICKS(500))){ // take the UART data sem for the camera
            if(!pb_decode(&data_stream, fields, dest)){
                ESP_LOGE(TAG, "PB decode failed! Error: %s", PB_GET_ERROR(&data_stream));
                vTaskDelay(pdMS_TO_TICKS(20));
                continue;
            }
            #if defined(CAMMS_DEBUG)
                ESP_LOGE(TAG, "Decoded data: PB len: %d, Ball found: %s", Pb_len, Camera_Data.found == true ? "True" : "False");
                ESP_LOG_BUFFER_HEXDUMP(TAG, dest, pb_len_buff, ESP_LOG_INFO);
                
            #endif
            xSemaphoreGive(xUartMutex); // return the mutex
        }
        // need to "feed" the watchdog to not trigger a reset
        uart_read_bytes(CAMERA_UART_CHANNEL, &end_byte, 1, pdMS_TO_TICKS(50)); // read the end byte
    }
}

esp_err_t camera_comms_init(void){
    esp_err_t ret = 0;
    // config the port
    // suppposed ESP-IDF v5.4.2 hack
    // need this because CP2012N internall pull up is too weak
    gpio_config_t uart_hack = {
        .pin_bit_mask = 1ULL << CAMERA_RX,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    uart_config_t camera_comms_config = {
        .baud_rate = BAUD_RATE_CAM,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    // hack - configure RX pin with pull up as input first
    ret += gpio_config(&uart_hack);
    // install the drivers
    ret += uart_driver_install(CAMERA_UART_CHANNEL, CAMERA_BUFFER_SIZE_RX, 0, 10, NULL, 0); 
    // config the driver
    ret += uart_param_config(CAMERA_UART_CHANNEL, &camera_comms_config);
    // set the pins
    ret += uart_set_pin(CAMERA_UART_CHANNEL, CAMERA_TX, CAMERA_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    // set to standard UART mode
    ret += uart_set_mode(CAMERA_UART_CHANNEL, UART_MODE_UART);

    if(ret != ESP_OK){
        ESP_LOGE("CAMERA COMMS", "Init failed...");
    }
    // create mutex
    if(xUartMutex == NULL){
        xUartMutex = xSemaphoreCreateMutex();
        xCameraTaskMain = xSemaphoreCreateBinary();

        // release the mutex until the task takes
        xSemaphoreGive(xCameraTaskMain);
        xSemaphoreTake(xCameraTaskMain, portMAX_DELAY);
        xSemaphoreGive(xUartMutex);
    }
    const char * camera_routine_name = "CAMERA_RX";
    const char * camera_tx = "CAMERA_TX";
    xTaskCreate(xCameraTask, camera_routine_name, 4096, NULL, configMAX_PRIORITIES - 1, NULL);
    //xTaskCreate(basic_rx_test, camera_routine_name, 4096, NULL, configMAX_PRIORITIES - 1, NULL);
    //xTaskCreate(basic_tx_test, camera_tx, 4096, NULL, configMAX_PRIORITIES - 2, NULL);
    return ret;
}
// 
void camera_write(uint8_t* data, int cnt){
    /*Okay so there are actually three ways to write from the TX:
    1. uart_write_bytes() -> This one blocks until the data is all transfered which isn't too good
    2. uart_tx_chars() -> This one will write the data to the tx buffer, but it will cause an overflow (which is handled), meaning it may not broadcast the full packet
     */
    // can assume that the data already consists of the checksum and stuff all packaged nicely :3
    // need to type cast pointer type of data as the function expects a void pointer
    if(!uart_is_driver_installed(CAMERA_UART_CHANNEL)){
        ESP_LOGE("CAMERA COMMS", "Warning: UART driver for uart number %d is not installed", CAMERA_UART_CHANNEL);
        return;
    }
    //ESP_LOGI("CAMERA COMMS", "Initiating a write. Size: %d", cnt);
    int ret = 0;
    for(int i = 0; i < cnt; i++)
    {
        //ESP_LOGI("CAMERA COMMS", "Sending data. Byte: 0x%02x", *(data+i));
        ret += uart_write_bytes(CAMERA_UART_CHANNEL, (const uint8_t*) data+i, sizeof(data));
    }
    if(ret == -1){
        // need to figure out how to clear the TX buffer
        ESP_LOGE("CAMERA COMMS", "Write failed...");
    }
}

uint8_t crc8f(uint8_t crc, size_t size, uint8_t* pBuffer){
    // the 'f' on the end doesn't mean float, it means FAST
    // taken from https://community.st.com/t5/stm32-mcus-security/calculate-crc-8/td-p/317187
    while(size--){
        crc = crc ^ *pBuffer++;
        crc = CRC_Table[crc & 0xFF];
    }
    return crc;
}

