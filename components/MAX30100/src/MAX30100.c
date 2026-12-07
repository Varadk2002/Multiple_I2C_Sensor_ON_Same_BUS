#include "MAX30100.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <inttypes.h>

static const char *TAG = "MAX30100";

static i2c_master_dev_handle_t dev_handle;

#define I2C_MASTER_FREQ_HZ      CONFIG_I2C_MASTER_FREQUENCY
#define I2C_MASTER_TIMEOUT_MS   1000

static i2c_master_dev_handle_t s_dev_handle = NULL;
static uint16_t ir_buffer[SAMPLES];
static uint16_t red_buffer[SAMPLES];

static esp_err_t max30100_register_read(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_transmit_receive(s_dev_handle, &reg_addr, 1, data, len, I2C_MASTER_TIMEOUT_MS);
}

static esp_err_t max30100_register_write_byte(uint8_t reg_addr, uint8_t data)
{
    uint8_t write_buf[2] = {reg_addr, data};
    return i2c_master_transmit(s_dev_handle, write_buf, sizeof(write_buf), I2C_MASTER_TIMEOUT_MS);
}

esp_err_t max30100_init()
{
    i2c_master_bus_handle_t bus_handle;

    // i2c_master_init(&bus_handle, &dev_handle);

    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_MASTER_NUM,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));
    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MAX30100_SENSOR_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_config, &s_dev_handle));

    uint8_t data = 0;
    esp_err_t err = max30100_register_read(MAX30100_PART_ID, &data, 1);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read PART ID! Check wiring and address.");
        return err;
    }
    ESP_LOGI(TAG, "PART ID = 0x%02X", data);

    /*-------------------------- MODE CONFIG -------------------------*/
    err = max30100_register_read(MAX30100_MODE_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_MODE_CONFIG = 0x%02X", data);

    ESP_ERROR_CHECK(max30100_register_write_byte(MAX30100_MODE_CONFIG, 0x03));

    err = max30100_register_read(MAX30100_MODE_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_MODE_CONFIG After write = 0x%02X", data);

    /*-------------------------- SPO2 CONFIG -------------------------*/
    err = max30100_register_read(MAX30100_SPO2_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_SPO2_CONFIG = 0x%02X", data);

    ESP_ERROR_CHECK(max30100_register_write_byte(MAX30100_SPO2_CONFIG, 0x5C));

    err = max30100_register_read(MAX30100_SPO2_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_SPO2_CONFIG After write = 0x%02X", data);

    /*-------------------------- LED CONFIG --------------------------*/
    err = max30100_register_read(MAX30100_LED_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_LED_CONFIG = 0x%02X", data);

    ESP_ERROR_CHECK(max30100_register_write_byte(MAX30100_LED_CONFIG, 0x59));

    err = max30100_register_read(MAX30100_LED_CONFIG, &data, 1);
    if (err != ESP_OK) return err;
    ESP_LOGI(TAG, "MAX30100_LED_CONFIG After write = 0x%02X", data);

    return ESP_OK;
}

static void max30100_read_fifo(void)
{
    for (int i = 0; i < SAMPLES; i++) {
        uint8_t fifo_data[4] = {0};
        max30100_register_read(MAX30100_FIFO, fifo_data, 4);

        ir_buffer[i]  = ((uint16_t)fifo_data[0] << 8) | fifo_data[1];
        red_buffer[i] = ((uint16_t)fifo_data[2] << 8) | fifo_data[3];
    }
}

static float calculate_spo2(void)
{
    uint32_t dc_ir = 0, dc_red = 0;
    uint16_t ir_min = 0xFFFF, ir_max = 0;
    uint16_t red_min = 0xFFFF, red_max = 0;

    for (int i = 0; i < SAMPLES; i++) {
        uint16_t ir = ir_buffer[i];
        uint16_t red = red_buffer[i];

        dc_ir += ir;
        dc_red += red;

        if (ir < ir_min) ir_min = ir;
        if (ir > ir_max) ir_max = ir;

        if (red < red_min) red_min = red;
        if (red > red_max) red_max = red;
    }

    if ((dc_ir / SAMPLES) < NO_FINGER_THRESHOLD || (dc_red / SAMPLES) < NO_FINGER_THRESHOLD) {
        ESP_LOGI(TAG, "No finger detected. Returning 0.");
        return 0.0f;
    }

    float avg_ir = dc_ir / (float)SAMPLES;
    float avg_red = dc_red / (float)SAMPLES;
    float ac_ir = ir_max - ir_min;
    float ac_red = red_max - red_min;

    if (ac_ir == 0.0f || avg_ir == 0.0f || avg_red == 0.0f) {
        return -1.0f;
    }

    float R = (ac_red / avg_red) / (ac_ir / avg_ir);
    float spo2 = 110.0f - 25.0f * R;

    if (spo2 > 100.0f) {
        spo2 = 100.0f;
    }
    if (spo2 < 85.0f) {
        ESP_LOGI(TAG, "Invalid SpO2 data (less than 85%%). Returning 0.");
        return 0.0f;
    }

    return spo2;
}

float max30100_read_and_calculate_spo2(void)
{
    max30100_read_fifo();
    float spo2 = calculate_spo2();

    if (spo2 > 0.0f) {
        ESP_LOGI(TAG, "SpO2 = %.2f%%", spo2);
    } else if (spo2 < 0.0f) {
        ESP_LOGW(TAG, "Invalid SpO2 Data");
    }
    return spo2;
}