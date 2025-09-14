#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_types.h"

#define SDA_GPIO        26
#define SCL_GPIO        25
#define LM75A_ADDRESS   0x48   // 7-bit I2C address (A2/A1/A0 = 0)

void app_main(void)
{
    // --- Configure I2C master ---
    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = SDA_GPIO,
        .scl_io_num = SCL_GPIO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000, // 100kHz standard mode
    };

    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &i2c_config));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0));

    while (1) {
        uint8_t raw[2] = {0};

        // --- Create a new I2C command link ---
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();

        // Step 1: Write register pointer = 0x00 (temperature register)
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (LM75A_ADDRESS << 1) | I2C_MASTER_WRITE, true);
        i2c_master_write_byte(cmd, 0x00, true);

        // Step 2: Repeated START, read 2 bytes from sensor
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (LM75A_ADDRESS << 1) | I2C_MASTER_READ, true);
        i2c_master_read(cmd, raw, 2, I2C_MASTER_LAST_NACK);
        i2c_master_stop(cmd);

        // --- Send command to I2C bus ---
        esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
        i2c_cmd_link_delete(cmd);

        if (ret == ESP_OK) {
            // --- Convert raw data to signed 11-bit temperature ---
            int16_t t = (int16_t)((raw[0] << 8) | raw[1]);
            t >>= 5;  // arithmetic shift preserves sign
            float temperature = t * 0.125f; // each LSB = 0.125 °C

            printf("Temperature: %.1f °C\n", temperature);
        } else {
            printf("I2C error: %s\n", esp_err_to_name(ret));
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS); // wait 1 second
    }
}
