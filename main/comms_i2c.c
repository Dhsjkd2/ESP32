#include "comms_i2c.h"

static i2c_master_dev_handle_t BNO055_handle;
static i2c_master_dev_handle_t RP2040_handle;
static i2c_master_dev_handle_t STUSB_handle;
static i2c_master_dev_handle_t TCA_handle;
i2c_master_bus_handle_t master_bus_handle;
LineData line_sensor_data_raw;
SemaphoreHandle_t xLineMutex = NULL;

static void decode_switch_matrix(uint8_t buttons_mask){
    // To-do: code functionality
    // Realistically, this should be done by the pi, as the pi will then send brake / stop commands if necessary
    switch(buttons_mask){
        case SWITCH_1:
            ESP_LOGI("Switch decoding", "Switch 1 pressed!");
            break;
        case SWITCH_2:
            ESP_LOGI("Switch decoding", "Switch 2 pressed!");
            break;
        case SWITCH_3:
            ESP_LOGI("Switch decoding", "Switch 3 pressed!");
            break;
        case SWITCH_4:
            ESP_LOGI("Switch decoding", "Switch 4 pressed!");
            break;
        default:
            ESP_LOGI("Switch decoding", "No switch pressed!");
            break;
    }
}

static void drive_outputs(uint8_t pin){
    uint8_t addr_w = TCA9534_ADDR << 1 | WRITE;
    uint8_t output_reg_port = TCA9534_REGISTER_OUTPUT_PORT;
    uint8_t P0_mask = 0xFE;
    uint8_t P1_mask = 0xFD;
    uint8_t CLR_mask = 0xFF;
    switch (pin){
        case 0x00:
            // set P0 to low
            i2c_operation_job_t set_output_1[5] = {
                {.command = I2C_MASTER_CMD_START},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &output_reg_port, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = &P0_mask, . total_bytes = 1}},
                {.command = I2C_MASTER_CMD_STOP}
            };
            i2c_master_execute_defined_operations(TCA_handle, set_output_1, sizeof(set_output_1) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(350));
            break;
        case 0x01:
            // set P1 to low
            i2c_operation_job_t set_output_2[5] = {
                {.command = I2C_MASTER_CMD_START},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &output_reg_port, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = &P1_mask, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_STOP}
            };
            i2c_master_execute_defined_operations(TCA_handle, set_output_2, sizeof(set_output_2) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(350));
            break;
        case 0x02:
            // set both outputs high (reset)
            i2c_operation_job_t set_output_clr[5] = {
                {.command = I2C_MASTER_CMD_START},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &addr_w, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &output_reg_port, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = &CLR_mask, .total_bytes = 1}},
                {.command = I2C_MASTER_CMD_STOP}
            };
            i2c_master_execute_defined_operations(TCA_handle, set_output_clr, sizeof(set_output_clr) / sizeof(i2c_operation_job_t), pdMS_TO_TICKS(350));
            break;
        default:
            // We only have two rows :/
            ESP_LOGE("TCA", "Can't set pin %u", pin);
            break;
    }
}

static void get_button_states(uint8_t* button_mask) {
    uint8_t TCA_addr_r = TCA9534_ADDR << 1 | READ;
    uint8_t TCA_addr_w = TCA9534_ADDR << 1 | WRITE;
    uint8_t reg_read = TCA9534_REGISTER_INPUT_PORT;
    uint8_t dummy = 0;
    i2c_operation_job_t get_buttons[] = {
        {.command = I2C_MASTER_CMD_START}, 
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &TCA_addr_w, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &reg_read, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &TCA_addr_r, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_ACK_VAL, .data = &dummy, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_READ, .read = {.ack_value = I2C_NACK_VAL, .data = button_mask, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP}
    };
    esp_err_t ret = i2c_master_execute_defined_operations(TCA_handle, get_buttons, sizeof(get_buttons)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(150));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("TCA", "Cannot read buttons states. E: %s", esp_err_to_name(ret));
    }
}

static void xMainI2CTask(void* pParameters){
    // task tag
    const char* TAG = "Main I2C Task";
    esp_task_wdt_add(NULL);
    // counter
    uint8_t loop_counter = 0;
    // clear buttons
    drive_outputs(0x02);
    current_data_robot_t* pRobotData = (current_data_robot_t*) pParameters;
    uint8_t mask_0 = 0;
    uint8_t mask_1 = 0;
    uint8_t result = 0;
    uint8_t line_data_checksum = 0;
    uint8_t line_data[PICO_PACKET_SIZE_MAX];
    uint8_t calculated_checksum = 0;
    for(;;){        
        // clear stuff
        memset(&line_data[0], 0, PICO_PACKET_SIZE_MAX);
        calculated_checksum = 0;
        line_data_checksum = 0;

        //if(!(loop_counter)){
            //ESP_LOGI(TAG, "Here");
            // Unfortunately, must scan every iteration because there isn't actuall an internal fifo
            uint8_t in0 = 0xff, in1 = 0xff;
            drive_outputs(0x00);
            vTaskDelay(pdMS_TO_TICKS(1));
            get_button_states(&in0);
            drive_outputs(0x01);
            get_button_states(&in1);
            drive_outputs(0x02);
            // Need to actually invert the masks, as 0 means pressed and 1 means not pressed
            result = ((((~in1) >> 2) & 0x03) << 2) | (((~in0) >> 2) & 0x03);
            RD_LOCK
            #ifdef I2C_MASTER_DEBUG
            if(result != pRobotData->buttons_mask){
                //ESP_LOGI(TAG, "Buttons changed: 0x%02x -> 0x%02x", pRobotData->buttons_mask, result);
                decode_switch_matrix(result); 
            }
            #endif
            pRobotData->buttons_mask = result;
            RD_UNLOCK
        //}
        // check if the Pi wants to change the line sensor settings (colour, threshold, etc.)
        uint8_t data[PICO_PACKET_SIZE_MAX] = {0};
        memset(&data[4], 0xFF, PICO_PACKET_SIZE_MAX); // zero the full data buffer
        bool dts = false;
        RD_LOCK
        // To-do: implement ability to change line threshold too (gotta add to PBs though)
        if(current_robot.desired_colour != (uint32_t) LINE_NO_COLOUR){
            // If Pi commands the line sensor to be re-configured
            // Pre-defined tuned settings stored on the line sensor
            memcpy(&data[0], &current_robot.desired_colour, sizeof(uint32_t));
            dts = true; // data to send
        }
        if(current_robot.desired_threshold != LINE_NO_THRESHOLD){
            // If Pi commands the line sensor to be re-configured
            memcpy(&data[4], &current_robot.desired_threshold, sizeof(float));
            dts = true; // data to send
        }
        // clear the data
        RD_UNLOCK
        if(dts){
            #ifdef I2C_MASTER_DEBUG
            ESP_LOGI(TAG, "Sending data to sensor...");
            ESP_LOG_BUFFER_HEX_LEVEL(TAG, &data[0], PICO_PACKET_SIZE_MAX, ESP_LOG_INFO);
            #endif
            pico_write(&data[0], PICO_PACKET_SIZE_MAX);
        }
        
        /* -- Main logic -- */
        
        // read line sensor
        pico_read(&line_data[0], &line_data_checksum, PICO_PACKET_SIZE_MAX); // max size doesn't include checksum
        calculated_checksum = crc8f(0x00, PICO_PACKET_SIZE_MAX, &line_data[0]);
        if(calculated_checksum != line_data_checksum){
            memset(&line_data, 0, PICO_PACKET_SIZE_MAX);
            //ESP_LOGE(TAG, "Checksums don't match... Calculated: 0x%02x. Got: 0x%02x", calculated_checksum, line_data_checksum);
            continue; // keep reading if it fails as this is arguably more important
        }else{
            // if checksum test passes, send data
            RD_LOCK
            memcpy(&(pRobotData->line_dir), &line_data[0], sizeof(float));
            memcpy(&(pRobotData->line_dist), &line_data[PICO_PACKET_SIZE_MAX / 2], sizeof(float));
            #ifdef I2C_MASTER_DEBUG
            if(!(pRobotData->line_dir == LINE_NOT_FOUND || pRobotData->line_dist == LINE_NOT_FOUND)){
                // only log if the line is actually found
                //ESP_LOGI(TAG, "Line sensor data: dir: %f, dist: %f", pRobotData->line_dir, pRobotData->line_dist);
            }
            #endif
            RD_UNLOCK
        }
        /* -- End main logic -- */
        loop_counter = (loop_counter + 1) % BUTTONS_SAMPLE_CNT;
        // reset wdt
        esp_task_wdt_reset();
    }
}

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
        .scl_speed_hz = 400000,
        // this is excessively large, but ensures that the esp32 won't tweak
        .scl_wait_us = 0xffffffff, // <- Ty Matt for this hack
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
    vTaskDelay(pdMS_TO_TICKS(1));
    if(stusb_state == ESP_OK){
        stusb_init(STUSB_DPM_SRC_PDO1_0, &PDO_25W[0]); // set first to 15W (5V/3A)
        stusb_init(STUSB_DPM_SRC_PDO2_0, &PDO_25W[0]);
        stusb_init(STUSB_DPM_SRC_PDO3_0, &PDO_25W[0]);
        stusb_init(STUSB_DPM_SRC_PDO4_0, &PDO_25W[0]);
        stusb_init(STUSB_DPM_SRC_PDO5_0, &PDO_25W[0]);
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    i2c_master_bus_rm_device(STUSB_handle); // Delete STUSB4710 handle when we finish setting it up
    i2c_device_config_t TCA_config = {
        .device_address = I2C_DEVICE_ADDRESS_NOT_USED,
        .scl_speed_hz = 400 * 1000,
        .scl_wait_us = 750,
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(master_bus_handle, &TCA_config, &TCA_handle));
    uint8_t TCA_ADDR_W = TCA9534_ADDR << 1 | WRITE;
    uint8_t config_reg_port = TCA9534_REGISTER_CONFIGURATION;
    uint8_t config_all_inputs = 0xFC;
    // Configure everything as input except the rows
    i2c_operation_job_t TCA_init[] = {
        {.command = I2C_MASTER_CMD_START},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &TCA_ADDR_W, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = true, .data = &config_reg_port, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_WRITE, .write = {.ack_check = false, .data = &config_all_inputs, .total_bytes = 1}},
        {.command = I2C_MASTER_CMD_STOP},
    };
    ret += i2c_master_execute_defined_operations(TCA_handle, TCA_init, sizeof(TCA_init)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(150));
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
    // create the FreeRTOS task
    const char * NameTask = "I2C Main";
    xTaskCreate(xMainI2CTask, NameTask, 4100, (void*) &current_robot, configMAX_PRIORITIES - 3, NULL);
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
    esp_err_t ret = i2c_master_execute_defined_operations(RP2040_handle, pico_read, sizeof(pico_read)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(350));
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
    esp_err_t ret = i2c_master_execute_defined_operations(RP2040_handle, pico_write, sizeof(pico_write)/sizeof(i2c_operation_job_t), pdMS_TO_TICKS(350));
    if(ret != ESP_OK){
        ESP_ERROR_CHECK(i2c_master_bus_reset(master_bus_handle));
        ESP_LOGE("Pico Write", "Write failed... Reseting bus");
    }
    return ret;
}

