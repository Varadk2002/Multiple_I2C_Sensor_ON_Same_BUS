#include <stdio.h>
#include "BMP280.h"
#include "MAX30100.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    // ESP_LOGI(TAG, "BMP280 init from main");
    if(bmp280_init() != ESP_OK)
    {
       ESP_LOGI(TAG, "BMP280 init failed");     
    }
    // if(max30100_init() != ESP_OK)
    // {
    //    ESP_LOGI(TAG, "BMP280 init failed");     
    // }


    // ESP_LOGI(TAG, "MAX30100 init from main");
    // if(max30100_init() != ESP_OK)
    // {
    //    ESP_LOGI(TAG, "BMP280 init failed");     
    // }
    // if(max30100_init() != ESP_OK)
    // {
    //    ESP_LOGI(TAG, "BMP280 init failed");     
    // }

    while(1)
    {
        BMP280_read_temparature();
        // max30100_read_and_calculate_spo2();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    


    ;
    // bmp280_init(&dev_handle);
}
