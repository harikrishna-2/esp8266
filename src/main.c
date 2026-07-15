#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include "esp_common.h"
#include "uart.h"
#include "gpio.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "i2c_master.h"
#include "ssd1306.h"

/******************************************************************************
 * FunctionName : user_rf_cal_sector_set
 * Description  : SDK just reversed 4 sectors, used for rf init data and paramters.
 *                We add this function to force users to set rf cal sector, since
 *                we don't know which sector is free in user's application.
 *                sector map for last several sectors : ABCCC
 *                A : rf cal
 *                B : rf init data
 *                C : sdk parameters
 * Parameters   : none
 * Returns      : rf cal sector
 *******************************************************************************/
uint32 user_rf_cal_sector_set(void)
{
    flash_size_map size_map = system_get_flash_size_map();
    uint32 rf_cal_sec = 0;

    switch (size_map) {
        case FLASH_SIZE_4M_MAP_256_256:
            rf_cal_sec = 128 - 5;
            break;

        case FLASH_SIZE_8M_MAP_512_512:
            rf_cal_sec = 256 - 5;
            break;

        case FLASH_SIZE_16M_MAP_512_512:
        case FLASH_SIZE_16M_MAP_1024_1024:
            rf_cal_sec = 512 - 5;
            break;

        case FLASH_SIZE_32M_MAP_512_512:
        case FLASH_SIZE_32M_MAP_1024_1024:
            rf_cal_sec = 1024 - 5;
            break;
        case FLASH_SIZE_64M_MAP_1024_1024:
            rf_cal_sec = 2048 - 5;
            break;
        case FLASH_SIZE_128M_MAP_1024_1024:
            rf_cal_sec = 4096 - 5;
            break;
        default:
            rf_cal_sec = 0;
            break;
    }

    return rf_cal_sec;
}

static void i2c_diag_task(void *pvParameters)
{
    (void)pvParameters;
    for (;;) {
        uint32 gpio_in = gpio_input_get();
        int sda = (gpio_in >> I2C_MASTER_SDA_GPIO) & 1;
        int scl = (gpio_in >> I2C_MASTER_SCL_GPIO) & 1;
        printf("I2C lines: SDA=%d SCL=%d\n", sda, scl);
        vTaskDelay(1000 / portTICK_RATE_MS);
    }
}

static void i2c_scan_task(void *pvParameters)
{
    (void)pvParameters;
    printf("I2C scan task started\n");
    printf("Scanning I2C bus...\n");
        for (uint8_t addr = 1; addr < 0x7f; addr++) {
            i2c_master_start();
            i2c_master_writeByte((addr << 1) | 0);
            bool ack = i2c_master_checkAck();
            i2c_master_stop();

            if (ack) {
                printf("Found device at 0x%02X\n", addr);
            }

            vTaskDelay(10/portTICK_RATE_MS);
        }

        ssd1306_init();
        printf("SSD1306 initialized\n");
        const char *msg[] = {"Hello, World!", "I2C Scan Complete"};
    for (int i=0;i<2;i++) 
    {        
        ssd1306_clear();
        ssd1306_draw_text_xy(10, 5, msg[i]);
        vTaskDelay(5000/portTICK_RATE_MS);
    }
}

void user_init(void)
{
    UART_SetBaudrate(UART0, BIT_RATE_115200);
    UART_SetPrintPort(UART0);

    i2c_master_gpio_init();
    i2c_master_init();

    xTaskCreate(i2c_scan_task, "i2c_scan", 1024, NULL, 2, NULL);
    xTaskCreate(i2c_diag_task, "i2c_diag", 256, NULL, 1, NULL);
}
