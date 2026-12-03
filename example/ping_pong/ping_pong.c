// This game is a rework of https://github.com/tsoding/ping-pong-love-remastered/blob/main/main.tl#L168
// Note: This game is a proof of concept and the current implementation is incomplete. Only the bottom
// paddle works for now.

#include <stdlib.h>
#include "prv_gpio.h"
#include "prv_interrupt.h"
#include "prv_timer0.h"
#include "hw.h"
#include "ST7735_TFT.h"
#include "FreeMonoBold9pt7b.h"
#include "printf.h"
#include "prv_serial.h"
#include "prv_dct.h"
#include "prv_pin.h"

// #define TWO_PLAYERS

#define BTN_LEFT                  PORTA_PIN_A2
#define BTN_RIGHT                 PORTA_PIN_A3

#define BG_COLOR                  colorRGBto16bit(0x20, 0x1e, 0x18) // 201e18
#define BALL_X_START              (tft_width / 3.0)
#define BALL_Y_START              (tft_height / 3.9)
#define BALL_SPEED                3
#define BALL_SIZE                 6

#define PADDLE_THICKNESS          BALL_SIZE
#define PADDLE_LENGTH             5*BALL_SIZE
#define PADDLE_PADDING            BALL_SIZE
#define PADDLE_SPEED              2*BALL_SPEED

#ifdef TWO_PLAYERS
#define TOP_PADDLE_THICKNESS      PADDLE_THICKNESS
#define TOP_PADDLE_LENGTH         PADDLE_LENGTH
#else
#define TOP_PADDLE_THICKNESS      PADDLE_THICKNESS
#define TOP_PADDLE_LENGTH         tft_width
#endif /* TWO_PLAYERS */

#define BOTTOM_PADDLE_THICKNESS   PADDLE_THICKNESS
#define BOTTOM_PADDLE_LENGTH      PADDLE_LENGTH

#define SCORE_TOP_X               tft_width - 5*BALL_SIZE
#define SCORE_TOP_Y               tft_height / 2 - 2*BALL_SIZE
#define SCORE_BOTTOM_X            tft_width - 5*BALL_SIZE
#define SCORE_BOTTOM_Y            tft_height / 2 + 5*BALL_SIZE

float ball_speed_x = BALL_SPEED;
float ball_speed_y = BALL_SPEED;
float ball_x, ball_dx;
float ball_y, ball_dy;

float paddle_top_x;
float paddle_top_y;
float old_paddle_top_x;

float paddle_bottom_x;
float paddle_bottom_y;
float old_paddle_bottom_x;

size_t score_top;
size_t score_bottom;
size_t old_score_top;
size_t old_score_bottom;

SPI_CONFIG_t tft_spi_config = {
    .mode = SPI_MODE0,
    .baud_rate = SPI_FREQ(10000000),
    .sclkPin = PIN_SPI_SCLK,
    .sdoPin = PIN_SPI_SDO,
    .sdiPin = PIN_SPI_SDI,
    .ssPin = PIN_TFT_CS
};

static void initHW(void);
static void initGame(void);
static inline void updateGame();
inline bool isLeftPressed();
inline bool isRightPressed();
bool isCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2);


int main()
{
    initHW();
    initGame();

    while(true)
    {
        updateGame();
        delay(24);
    }
}

static void initHW(void)
{
    DDRB &= ~ ((1 << PIN_TFT_RST) | (1 << PIN_TFT_DC));

    GPIO_CONFIG_t btn_left_config = {
        .gpio_mode = GPIO_MODE_INPUT_TRISTATE,
        .init_output_level = GPIO_OUTPUT_LEVEL_HIGH
    };

    GPIO_Init(GPIO_PORTA, BTN_LEFT, &btn_left_config);

    GPIO_CONFIG_t btn_right_config = {
        .gpio_mode = GPIO_MODE_INPUT_TRISTATE,
        .init_output_level = GPIO_OUTPUT_LEVEL_HIGH
    };

    GPIO_Init(GPIO_PORTA, BTN_RIGHT, &btn_right_config);

    Serial_Initialize(115200);
    SysTick_Init(TIMERms_const);
    ENABLE_GLOBAL_INTERRUPT();

    SPI_Initialize(&tft_spi_config);
    TFT_BlackTab_Initialize();

    srand(DCT_TIMER0B_READ_BUFFER_VALUE());
}

static void initGame(void)
{
    ball_x  = ( float ) BALL_X_START;
    ball_dx = 1;
    ball_y  = ( float ) BALL_Y_START;
    ball_dy = -1;

    paddle_top_x     = tft_width / 2.0 - TOP_PADDLE_LENGTH / 2.0;
    paddle_top_y     = PADDLE_PADDING;
    old_paddle_top_x = paddle_top_x;

    paddle_bottom_x     = tft_width / 2.0 - BOTTOM_PADDLE_LENGTH / 2.0;
    paddle_bottom_y     = tft_height - BOTTOM_PADDLE_THICKNESS - PADDLE_PADDING;
    old_paddle_bottom_x = paddle_bottom_x;

    score_top    = 0;
    score_bottom = 0;

    old_score_top    = score_top;
    old_score_bottom = score_bottom;

    fillScreen(BG_COLOR); 

    // Draw net
    drawLine(0, tft_height / 2, tft_width, tft_height / 2, ST7735_WHITE);

    // Draw ball
    fillRect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);

    // Draw paddles
    fillRect(paddle_top_x, paddle_top_y, TOP_PADDLE_LENGTH, TOP_PADDLE_THICKNESS, ST7735_WHITE);
    fillRect(paddle_bottom_x, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS, ST7735_WHITE);

    setFont(&FreeMonoBold9pt7b);
    drawChar(SCORE_TOP_X, SCORE_TOP_Y, 0x30 + score_top, ST7735_WHITE, BG_COLOR, 2);
    drawChar(SCORE_BOTTOM_X, SCORE_BOTTOM_Y, 0x30 + score_bottom, ST7735_WHITE, BG_COLOR, 2);
}

static inline void updateGame()
{
    // Erase ball
    fillRect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, BG_COLOR);

    // Collision in y-axis
    float ball_ny = ball_y + ball_dy*ball_speed_y;
    if (isCollision(ball_x, ball_ny, BALL_SIZE, BALL_SIZE, paddle_top_x, paddle_top_y, TOP_PADDLE_LENGTH, TOP_PADDLE_THICKNESS) ||
        isCollision(ball_x, ball_ny, BALL_SIZE, BALL_SIZE, paddle_bottom_x, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS))
    {
        ball_dy = -ball_dy;
    }
    else if (ball_ny < 0) // Collision with top border: Player bottom scored
    {
        score_bottom = (score_bottom + 1) % 10;
        ball_x       = (tft_width - rand() % (tft_width / 2)) - BALL_SIZE;
        ball_y       = tft_height / 2.0 - BALL_SIZE / 2.0;
        ball_dx      = (rand() % 2 == 0) ? 1 : -1;
        ball_dy      = 1;
    }
    else if (ball_ny + BALL_SIZE >= tft_height) // Collision with bottom border: Player top scored
    {
        score_top = (score_top + 1) % 10;
        ball_x    = (tft_width - rand() % (tft_width / 2)) - BALL_SIZE;
        ball_y    = tft_height / 2.0 - BALL_SIZE / 2.0;
        ball_dx   = (rand() % 2 == 0) ? 1 : -1;
        ball_dy   = -1;
    }
    else
    {
        ball_y = ball_ny;
    }

    // Collision in x-axis
    float ball_nx = ball_x + ball_dx*ball_speed_x;
    if ((ball_nx < 0) ||
        (ball_nx + BALL_SIZE >= tft_width) ||
        isCollision(ball_nx, ball_y, BALL_SIZE, BALL_SIZE, paddle_top_x, paddle_top_y, TOP_PADDLE_LENGTH, TOP_PADDLE_THICKNESS) ||
        isCollision(ball_nx, ball_y, BALL_SIZE, BALL_SIZE, paddle_bottom_x, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS))
    {
        ball_dx = -ball_dx;
    }
    else
    {
        ball_x = ball_nx;
    }

    // Update bottom paddle position
    if (isLeftPressed())
    {
        float paddle_bottom_nx = paddle_bottom_x - PADDLE_SPEED;

        // Update paddle position only when no collision with border or ball
        if ((paddle_bottom_nx > 0) &&
            !isCollision(ball_x, ball_y, BALL_SIZE, BALL_SIZE, paddle_bottom_nx, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS))
        {
            paddle_bottom_x = paddle_bottom_nx;
        }
    }

    if (isRightPressed())
    {
        float paddle_bottom_nx = paddle_bottom_x + PADDLE_SPEED;

        // Update paddle position only when no collision with border or ball
        if ((paddle_bottom_nx + BOTTOM_PADDLE_LENGTH < tft_width) &&
            !isCollision(ball_x, ball_y, BALL_SIZE, BALL_SIZE, paddle_bottom_nx, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS))
        {
            paddle_bottom_x = paddle_bottom_nx;
        }
    }

    // Erase score
    if (old_score_top != score_top)
    {
        drawChar(SCORE_TOP_X, SCORE_TOP_Y, 0x30 + old_score_top, BG_COLOR, BG_COLOR, 2);
        old_score_top    = score_top;
    }
    if (old_score_bottom != score_bottom)
    {
        drawChar(SCORE_BOTTOM_X, SCORE_BOTTOM_Y, 0x30 + old_score_bottom, BG_COLOR, BG_COLOR, 2);
        old_score_bottom = score_bottom;
    }

    // Re-draw net
    drawLine(0, tft_height / 2, tft_width, tft_height / 2, ST7735_WHITE);

    // Re-draw paddles
    if (old_paddle_top_x != paddle_top_x)
    {
        // Erase previous position
        fillRect(old_paddle_top_x, paddle_top_y, TOP_PADDLE_LENGTH, TOP_PADDLE_THICKNESS, BG_COLOR);
        // Update new position
        fillRect(paddle_top_x, paddle_top_y, TOP_PADDLE_LENGTH, TOP_PADDLE_THICKNESS, ST7735_WHITE);
        old_paddle_top_x = paddle_top_x;
    }

    if (old_paddle_bottom_x != paddle_bottom_x)
    {
        // Erase previous position
        fillRect(old_paddle_bottom_x, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS, BG_COLOR);
        // Update new position
        fillRect(paddle_bottom_x, paddle_bottom_y, BOTTOM_PADDLE_LENGTH, BOTTOM_PADDLE_THICKNESS, ST7735_WHITE);
        old_paddle_bottom_x = paddle_bottom_x;
    }

    // Update score
    drawChar(SCORE_TOP_X, SCORE_TOP_Y, 0x30 + score_top, ST7735_WHITE, BG_COLOR, 2);
    drawChar(SCORE_BOTTOM_X, SCORE_BOTTOM_Y, 0x30 + score_bottom, ST7735_WHITE, BG_COLOR, 2);

    // Re-draw new ball
    fillRect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
}

inline bool isLeftPressed()
{
    return (GPIO_GetInput(GPIO_PORTA, BTN_LEFT) == GPIO_INPUT_STATE_LOW);
}

inline bool isRightPressed()
{
    return (GPIO_GetInput(GPIO_PORTA, BTN_RIGHT) == GPIO_INPUT_STATE_LOW);
}

bool isCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)
{
    float l1 = x1;
    float r1 = x1 + w1;
    float t1 = y1;
    float b1 = y1 + h1;

    float l2 = x2;
    float r2 = x2 + w2;
    float t2 = y2;
    float b2 = y2 + h2;

    //     t1        t2
    //  l1    r1  l2    r2
    //     b1        b2
    //
    //     t2        t1
    //  l2    r2  l1    r1
    //     b2        b1

    return !((r1 < l2) || (r2 < l1) || (b1 < t2) || (b2 < t1));
}
