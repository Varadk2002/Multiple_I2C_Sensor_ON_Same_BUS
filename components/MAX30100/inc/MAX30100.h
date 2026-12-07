#ifndef _MAX30100_H_
#define _MAX30100_H_

#include "driver/i2c_master.h"
#include "esp_err.h"


#define I2C_MASTER_SCL_IO           CONFIG_I2C_MASTER_SCL       /*!< GPIO number used for I2C master clock */
#define I2C_MASTER_SDA_IO           CONFIG_I2C_MASTER_SDA       /*!< GPIO number used for I2C master data  */
#define I2C_MASTER_NUM              I2C_NUM_0                   /*!< I2C port number for master dev */
#define I2C_MASTER_FREQ_HZ          CONFIG_I2C_MASTER_FREQUENCY /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE   0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE   0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_TIMEOUT_MS       1000

#define MAX30100_SENSOR_ADDR    0x57
#define MAX30100_PART_ID        0xFF
#define MAX30100_MODE_CONFIG    0x06
#define MAX30100_SPO2_CONFIG    0x07
#define MAX30100_LED_CONFIG     0x09
#define MAX30100_FIFO           0x05

#define SAMPLES                 16
#define NO_FINGER_THRESHOLD     300

esp_err_t max30100_init();
float max30100_read_and_calculate_spo2(void);

#endif // _MAX30100_H_