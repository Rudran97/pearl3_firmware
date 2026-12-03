#include "prv_interrupt.h"
#include "hw.h"
#include "ST7735_TFT.h"
#include "image.h"

SPI_CONFIG_t tft_spi_config = {
    .mode = SPI_MODE0,
    .baud_rate = SPI_FREQ(5000000),
    .sclkPin = PIN_SPI_SCLK,
    .sdoPin = PIN_SPI_SDO,
    .sdiPin = PIN_SPI_SDI,
    .ssPin = PIN_TFT_CS
};

static void init(void)
{
    DDRB &= ~ ((1 << PIN_TFT_RST) | (1 << PIN_TFT_DC));

    SysTick_Init(TIMERms_const);
    ENABLE_GLOBAL_INTERRUPT();

    SPI_Initialize(&tft_spi_config);
    TFT_BlackTab_Initialize();
}

int main()
{
    init();
    setTextWrap(true);
    fillScreen(ST7735_BLACK);

    uint8_t h = sizeof(gray) / sizeof(gray[0]);
    uint8_t w = sizeof(gray[0]);

    for (uint8_t y = 0 ; y < h; y++)
    {
        for (uint8_t x = 0 ; x < w; x++)
        {
            drawPixel((tft_width - w) / 2 + x, (tft_height - h) / 2 + y, colorRGBto16bit(gray[y][x], gray[y][x], gray[y][x]));
        }
    }

    while(1);

}
