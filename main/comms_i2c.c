#include "comms_i2c.h"

static i2c_master_dev_handle_t BNO055_handle;
static i2c_master_dev_handle_t RP2040_handle;
static i2c_master_dev_handle_t STUSB_handle;
i2c_master_bus_handle_t master_bus_handle;
LineData line_sensor_data_raw;
SemaphoreHandle_t xLineMutex = NULL;

static void stusb_init(uint8_t pdo_reg_addr, uint8_t* pdo_data){
    uint8_t stusb_addr_w = STUSB_ADDR_1 << 1 | WRITE;
    i2c_operation_job_t stusb_config_pdos[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &stusb_addr_w, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &pdo_reg_addr, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = pdo_data, .total_bytes = 3}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = (pdo_data + 3), .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };
    esp_err_t pdo_problem = i2c_master_execute_defined_operations(STUSB_handle, stusb_config_pdos, sizeof(stusb_config_pdos)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(250));
    if (pdo_problem != ESP_OK){
        ESP_LOGE("PDO INIT", "Error: %s", esp_err_to_name(pdo_problem));
    }
}

void bno_comms_init(i2c_port_t port){
    // specialised driver + device settings
    esp_err_t ret = 0;
    i2c_master_bus_handle_t bno_bus_handle;
    
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = port,
        .sda_io_num = BNO055_SDA,
        .scl_io_num = BNO055_SCL,
        .glitch_ignore_cnt = 7,
        .intr_priority = 0,
        .flags.enable_internal_pullup = true,
    };
    ret += i2c_new_master_bus(&i2c_mst_config, &bno_bus_handle);

    // since only BNO, add it to the bus
    i2c_device_config_t bno_config = {
        .device_address = I2C_DEVICE_ADDRESS_NOT_USED,
        .scl_speed_hz = CLKFREQ,
        // this is excessively large, but ensures that the esp32 won't tweak
        .scl_wait_us = 30000, // <- Ty Matt for this hack
    };
    ret += i2c_master_bus_add_device(bno_bus_handle, &bno_config, &BNO055_handle);   
    if(ret != ESP_OK){
        ESP_LOGE("BNO_COMMS", "BNO COMMS INIT FAILED");
        return;
    }
    ESP_LOGI("BNO_COMMS", "BNO COMMS INIT SUCCESS");
}

// a bit more finicky, because you need to return many handles depending on the devices...
// 2 ways to add devices: 
// 1) add them from parameters
// 2) use the get handle() method and add them when we initialise the actual
void I2C_comms_init(){
    esp_err_t ret = 0;
    
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = MASTER_PORT,
        .sda_io_num = MASTER_SDA,
        .scl_io_num = MASTER_SCL,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ret += i2c_new_master_bus(&i2c_mst_config, &master_bus_handle);
    
    i2c_device_config_t stusb_config = {
        .device_address = I2C_DEVICE_ADDRESS_NOT_USED,
        .scl_speed_hz = 400 * 1000,
        .scl_wait_us = 750
    };
    esp_err_t stusb_state = i2c_master_bus_add_device(master_bus_handle, &stusb_config, &STUSB_handle);
    // write to the STUSB and configure it
    vTaskDelay(pdMS_TO_TICKS(10));
    if(stusb_state == ESP_OK){
        stusb_init(STUSB_DPM_SRC_PDO1_0, &PDO_15W[0]); // set first to 15W (5V/3A)
        stusb_init(STUSB_DPM_SRC_PDO2_0, &PDO_15W[0]);
        stusb_init(STUSB_DPM_SRC_PDO3_0, &PDO_15W[0]);
        stusb_init(STUSB_DPM_SRC_PDO4_0, &PDO_15W[0]);
        stusb_init(STUSB_DPM_SRC_PDO5_0, &PDO_15W[0]);
    }
    
    // create mutex
    if(xLineMutex == NULL){
        xLineMutex = xSemaphoreCreateMutex();
        xSemaphoreGive(xLineMutex);
    }

    i2c_device_config_t devices_config_handle = {
        .device_address = I2C_DEVICE_ADDRESS_NOT_USED,
        .scl_speed_hz = 400 * 1000,
        .scl_wait_us = 750
    };
    ret += i2c_master_bus_add_device(master_bus_handle, &devices_config_handle, &RP2040_handle);
    vTaskDelay(pdMS_TO_TICKS(150));
    // create the FreeRTOS task
    const char * lineboard_task_name = "LINEBOARD";
    //xTaskCreate(xLineboardTask, lineboard_task_name, 1024, NULL configMAX_PRIORITIES - 2, NULL);
    if(ret != ESP_OK){
        ESP_LOGE("I2C Master", "Comms init failed");
    }else{
        ESP_LOGI("I2C Master", "Comms init success!");
    }
}

void init_bno055(struct bno055_t *bno055){
    u16 swRevId = 0;
    u8 chipId = 0;

    bno055->bus_read = &bno055_read;
    bno055->bus_write = &bno055_write;
    bno055->delay_msec = &bno055_delay_ms;
    bno055->dev_addr = BNO055_I2C_ADDR1;
    
    ESP_LOGI("BNO_HAL", "ATTEMPTING INIT...");
    
    s8 result = bno055_init(bno055);

    result += bno055_set_power_mode(BNO055_POWER_MODE_NORMAL);
    // see page 22 of the datasheet, Section 3.3.1
    // we don't use NDOF or NDOF_FMC_OFF because it has a habit of snapping to magnetic north which is undesierable
    // instead we use IMUPLUS (acc + gyro fusion) if there is magnetic interference, otherwise M4G (basically relative mag)
    result += bno055_set_operation_mode(BNO055_OPERATION_MODE_IMUPLUS);
    result += bno055_read_sw_rev_id(&swRevId);
    result += bno055_read_chip_id(&chipId);

    if (result == 0){
        ESP_LOGI("BNO055_HAL", "BNO055 init OK! SW Rev ID: 0x%X, Chip ID: 0x%X", swRevId, chipId);
    } else {
        ESP_LOGE("BNO055_HAL", "BNO055 init error, current status: %d", result);
    }
}

s8 bno055_read(u8 addr, u8 reg_addr, u8* reg_data, u8 cnt){
    
    // need to get bus handle + device handle
    i2c_master_bus_handle_t bno055_bus_handle;
    ESP_ERROR_CHECK(i2c_master_get_bus_handle(BNO055_PORT, &bno055_bus_handle));

    u8 addr_w = addr << 1 | WRITE;
    u8 addr_r = addr << 1 | READ;
    // basic commands
    //ESP_LOGI("BNO055_HAL", "BNO055 READ ATTEMPTING... ADDR: 0x%X, REG_ADDR: 0x%x", addr, reg_addr);
    i2c_operation_job_t bno055_read_instr[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &reg_addr, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_r, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_ACK_VAL, .data = reg_data, .total_bytes = cnt - 1}},
        // need to end with a NACK, so split read into two "transactions" / commands
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_NACK_VAL, .data = (reg_data + cnt - 1), .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };
    
    esp_err_t ret = i2c_master_execute_defined_operations(BNO055_handle, bno055_read_instr, sizeof(bno055_read_instr) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(1000));
    if(ret != ESP_OK){
        //ESP_LOGE("BNO055_HAL", "READ UNSUCCESSFUL. BUS RESETING...");
        ESP_ERROR_CHECK(i2c_master_bus_reset(bno055_bus_handle));
        return ret; // anything but 0x00 indicates an error
    }
    //ESP_LOGI("BNO055_HAL", "READ SUCCESS");
    return 0; // if no issues, return 0
}

s8 bno055_write(u8 dev_addr, u8 reg_addr, u8 *reg_data, u8 cnt){
    // need to get bus handle + device handle
    //ESP_LOGI("BNO055_HAL", "BNO055 WRITE ATTEMPTING... ADDR: 0x%x, REG_ADDR: 0x%x, REG_DATA: 0x%x", dev_addr, reg_addr, *reg_data);
    i2c_master_bus_handle_t bno055_bus_handle;
    ESP_ERROR_CHECK(i2c_master_get_bus_handle(BNO055_PORT, &bno055_bus_handle));
    
    u8 dev_addr_w = dev_addr << 1 | WRITE;
    i2c_operation_job_t bno055_write_instr[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &dev_addr_w, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &reg_addr, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = reg_data, .total_bytes = cnt}},
        {.command = I2C_MASTER_CMD_STOP},
    };

    esp_err_t ret = i2c_master_execute_defined_operations(BNO055_handle, bno055_write_instr, sizeof(bno055_write_instr) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(1000));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(bno055_bus_handle));
        //ESP_LOGE("BNO055_HAL", "WRITE UNSUCCESSFUL");
        return ret;
    }
    //ESP_LOGI("BNO055_HAL", "WRITE SUCCESS");
    return 0;
}

void bno055_delay_ms(u32 tmsec){
    vTaskDelay(pdMS_TO_TICKS(tmsec));
}
// The following read/write functions are pretty generic, used for the master I2C bus as there *shouldn* be anything specific
// NOTE: if there are no registers, pass NULL for the reg_addr parameters
// NOT TO BE USED FOR PICO
s8 master_write(i2c_master_dev_handle_t* dev_handle, u8 dev_addr, u8 reg_addr, u8* reg_data, size_t size){
    // write addr | w, register addr, data
    // add a check if reg_addr is null, and if so, reduce the transaction by one write
    // assume a 7 bit address without carrying the r/w bit
    uint8_t dev_addr_w = dev_addr << 1 | WRITE;
    i2c_operation_job_t write_instr[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &dev_addr_w, .total_bytes = 1}}, 
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &reg_addr, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = reg_data, .total_bytes = size}},
        {.command = I2C_MASTER_CMD_STOP},
    };

    esp_err_t ret = i2c_master_execute_defined_operations(*dev_handle, write_instr, sizeof(write_instr) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(640));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("MASTER I2C", "MASTER WRITE FAILED");
    }
    return ret;
}

// this is NOT to be used for the RP2040
s8 master_read(i2c_master_dev_handle_t* dev_handle, u8 dev_addr, u8 reg_addr, u8* reg_data, size_t size){
    // write addr | w, register addr, data, start, addr | r, read
    // add a check if reg_addr is null, and if so, reduce the transaction by two writes (during the read and write sections)
    uint8_t dev_addr_w = dev_addr << 1 | WRITE;
    uint8_t dev_addr_r = dev_addr << 1 | READ;
    i2c_operation_job_t read_instr[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &dev_addr_w, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &reg_addr, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &dev_addr_r, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_ACK_VAL, .data = reg_data, .total_bytes = size - 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_NACK_VAL, .data = (reg_data + size - 1), .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };

    esp_err_t ret = i2c_master_execute_defined_operations(*dev_handle, read_instr, sizeof(read_instr)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(640));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("MASTER I2C", "MASTER READ FAILED");
    }
    return ret;
}

s8 pico_read(u8* reg_data, u8* checksum, size_t size){
    uint8_t addr_r = PICO_ADDR << 1 | READ;
    uint8_t addr_w = PICO_ADDR << 1 | WRITE;
    uint8_t start_addr = 0;
    i2c_operation_job_t pico_read[] = {
        {.command = I2C_MASTER_CMD_START},
        //{.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}},
        //{.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &start_addr, .total_bytes = 1}},
        //{.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_r, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_ACK_VAL, .data = reg_data, .total_bytes = size}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_NACK_VAL, .data = checksum, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };
    esp_err_t ret = i2c_master_execute_defined_operations(RP2040_handle, pico_read, sizeof(pico_read)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(250));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("Pico Read", "Read failed... Reseting bus");
    }
    return ret;
}

s8 pico_write(u8* reg_data, size_t size){
    uint8_t checksum = crc8f(0x00, size, reg_data);
    uint8_t addr_w = PICO_ADDR << 1 | WRITE;
    i2c_operation_job_t pico_write[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}}, 
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = reg_data, .total_bytes = size}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = &checksum, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };
    esp_err_t ret = i2c_master_execute_defined_operations(RP2040_handle, pico_write, sizeof(pico_write)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(250));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("Pico Write", "Write failed... Reseting bus");
    }
    return ret;
}

static void xLineboardTask(void* pParameters){
    /*
    const char* TAG = "Lineboard";
    esp_task_wdt_add(NULL);
    LineConfig line_sensor_configuration = {
        .brightness = 0,
        .colour = 0,
        .threshold = 0,
    };
    uint8_t config_buf[PICO_PACKET_SIZE_MAX];
    pb_ostream_t output_stream = pb_ostream_from_buffer(config_buf, sizeof(config_buf));
    const pb_msgdesc_t* fields = LineConfig_fields;
    if(!pb_encode(&output_stream, fields, &line_sensor_configuration)){
        ESP_LOGE(TAG, "PB encode failed: %s\n", PB_GET_ERROR(&output_stream));
    }
    uint8_t data_buf[PICO_PACKET_SIZE_MAX];
    pico_write(&RP2040_handle, PICO_ADDR, &config_buf[0], sizeof(config_buf));
    uint8_t checksum;
    for(;;){
        esp_task_wdt_reset();
        checksum = 0;
        // packet: [PB len][PB][CRC]
        pb_data = pico_read(&RP2040_handle, PICO_ADDR, pb_data, &checksum);
        pb_istream_t input_data_stream = pb_istream_from_buffer(pb_data, PICO_PACKET_SIZE_MAX);
        const pb_msgdesc_t *data_fields;
        if(xSemaphoreTake(xLineMutex, pdMS_TO_TICKS(250))){
            if(!pb_decode(&input_data_stream, data_fields, &line_sensor_data_raw)){
                ESP_LOGE("I2C task", "Failed to decode data");
                continue;
            }
            xSemaphoreGive(xLineMutex);
            // Check crc
            //if(checksum != crc8f(0x00, )){}
        }else{
            ESP_LOGE("I2C task", "Failed to acquire semaphore, cannot decode data");
        }
        
    }
    free(pb_data);
    */
}