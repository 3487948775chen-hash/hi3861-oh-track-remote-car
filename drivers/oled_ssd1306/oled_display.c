#include "hi_io.h"
#include "iot_gpio.h"
#include "iot_i2c.h"
#include "ssd1306.h"
#include <stdio.h>

void OLED_Init(void)
{
    IoTGpioInit(HI_IO_NAME_GPIO_13);
    IoTGpioInit(HI_IO_NAME_GPIO_14);
    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    IoTI2cInit(0, 400000);
    ssd1306_Init();
}

void OLED_ShowStatus(const char *status, int speed)
{
    char line[19];
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    snprintf(line, sizeof(line), "%.18s", status);
    ssd1306_DrawString(line, Font_7x10, White);
    ssd1306_SetCursor(0, 16);
    snprintf(line, sizeof(line), "Speed %d%%", speed);
    ssd1306_DrawString(line, Font_7x10, White);
    ssd1306_UpdateScreen();
}
