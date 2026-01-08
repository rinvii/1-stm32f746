// clang-format off
#include "stm32f7xx_hal.h"
#include "stm32746g_discovery.h"
#include "stm32746g_discovery_lcd.h"
#include "stm32746g_discovery_ts.h"
#include <math.h>
// clang-format on

// Interrupts
extern "C" void SysTick_Handler(void) { HAL_IncTick(); }

// Handles
extern LTDC_HandleTypeDef hLtdcHandler;

// Constants
#define SCREEN_W 480
#define SCREEN_H 272

// SDRAM Framebuffers
#define FRAMEBUFFER_1_ADDR ((volatile uint32_t *)0xC0000000)
#define FRAMEBUFFER_2_ADDR ((volatile uint32_t *)0xC0080000)

// Minimap
#define MINIMAP_SCALE 4
#define MINIMAP_OFF_X 370
#define MINIMAP_OFF_Y 10

// Settings
#define MAP_WIDTH 24
#define MAP_HEIGHT 24
#define MOVE_SPEED 0.15f
#define ROT_SPEED 0.10f
#define FOG_DISTANCE 20.0f

// Colors (ARGB8888)
#define COL_CEILING 0xFF505050
#define COL_FLOOR 0xFF2D2D2D
#define COL_WALL 0xFF00FF00
#define COL_PLAYER 0xFFFF0000

// State
float posX = 22.0f, posY = 12.0f;
float dirX = -1.0f, dirY = 0.0f;
float planeX = 0.0f, planeY = 0.66f;

// Trig constants
float rot_cos;
float rot_sin;

int active_buffer_index = 0;

const int worldMap[MAP_WIDTH][MAP_HEIGHT] = {
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,2,2,2,2,0,0,0,0,3,0,3,0,3,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,3,0,0,0,3,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,2,0,2,2,0,0,0,0,3,0,3,0,3,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,5,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Prototypes
void SystemClock_Config(void);
void Error_Handler(void);
void Raycast_Render(volatile uint32_t *targetBuffer);
void Swap_Buffers(volatile uint32_t *nextBuffer);
void Draw_Minimap(volatile uint32_t *buf);
void Handle_MultiTouch(void);
uint32_t Darken_Color(uint32_t color, float distance);

int main(void) {
  HAL_Init();
  SystemClock_Config();
  BSP_LED_Init(LED1);

  rot_cos = cos(ROT_SPEED);
  rot_sin = sin(ROT_SPEED);

  if (BSP_LCD_Init() != LCD_OK)
    Error_Handler();
  BSP_LCD_LayerDefaultInit(0, (uint32_t)FRAMEBUFFER_1_ADDR);
  BSP_LCD_SelectLayer(0);
  BSP_LCD_DisplayOn();

  if (BSP_TS_Init(SCREEN_W, SCREEN_H) != TS_OK)
    Error_Handler();

  while (1) {
    Handle_MultiTouch();

    volatile uint32_t *backBuffer =
        (active_buffer_index == 0) ? FRAMEBUFFER_2_ADDR : FRAMEBUFFER_1_ADDR;

    Raycast_Render(backBuffer);
    Draw_Minimap(backBuffer);
    Swap_Buffers(backBuffer);

    BSP_LED_Toggle(LED1);
  }
}

// Rendering
void Swap_Buffers(volatile uint32_t *nextBuffer) {
  LTDC_LAYER(&hLtdcHandler, 0)->CFBAR = (uint32_t)nextBuffer;

  // Vertical Blanking Reload
  hLtdcHandler.Instance->SRCR = LTDC_SRCR_VBR;

  active_buffer_index = !active_buffer_index;
}

void Draw_Minimap(volatile uint32_t *buf) {
  for (int my = 0; my < MAP_HEIGHT; my++) {
    for (int mx = 0; mx < MAP_WIDTH; mx++) {
      uint32_t color = (worldMap[mx][my] > 0) ? 0xFFFFFFFF : 0xFF000000;
      for (int py = 0; py < MINIMAP_SCALE; py++) {
        for (int px = 0; px < MINIMAP_SCALE; px++) {
          int screenX = MINIMAP_OFF_X + (mx * MINIMAP_SCALE) + px;
          int screenY = MINIMAP_OFF_Y + (my * MINIMAP_SCALE) + py;
          buf[screenY * SCREEN_W + screenX] = color;
        }
      }
    }
  }
  int pX = MINIMAP_OFF_X + (int)(posX * MINIMAP_SCALE);
  int pY = MINIMAP_OFF_Y + (int)(posY * MINIMAP_SCALE);
  buf[pY * SCREEN_W + pX] = COL_PLAYER;
}

void Handle_MultiTouch(void) {
  TS_StateTypeDef TS_State;
  BSP_TS_GetState(&TS_State);

  if (TS_State.touchDetected > 0) {
    int fingers = (TS_State.touchDetected > 2) ? 2 : TS_State.touchDetected;

    for (int i = 0; i < fingers; i++) {
      int tx = TS_State.touchX[i];
      int ty = TS_State.touchY[i];

      if (tx < 100) {
        float oldX = dirX;
        dirX = dirX * rot_cos - dirY * rot_sin;
        dirY = oldX * rot_sin + dirY * rot_cos;
        float oldPX = planeX;
        planeX = planeX * rot_cos - planeY * rot_sin;
        planeY = oldPX * rot_sin + planeY * rot_cos;
      } else if (tx > 380) {
        float oldX = dirX;
        dirX = dirX * rot_cos - dirY * (-rot_sin);
        dirY = oldX * (-rot_sin) + dirY * rot_cos;
        float oldPX = planeX;
        planeX = planeX * rot_cos - planeY * (-rot_sin);
        planeY = oldPX * (-rot_sin) + planeY * rot_cos;
      } else {
        if (ty < SCREEN_H / 2) {
          if (worldMap[(int)(posX + dirX * MOVE_SPEED)][(int)posY] == 0)
            posX += dirX * MOVE_SPEED;
          if (worldMap[(int)posX][(int)(posY + dirY * MOVE_SPEED)] == 0)
            posY += dirY * MOVE_SPEED;
        } else {
          if (worldMap[(int)(posX - dirX * MOVE_SPEED)][(int)posY] == 0)
            posX -= dirX * MOVE_SPEED;
          if (worldMap[(int)posX][(int)(posY - dirY * MOVE_SPEED)] == 0)
            posY -= dirY * MOVE_SPEED;
        }
      }
    }
  }
}

inline void Fast_Draw_VLine(volatile uint32_t *buffer, int x, int y1, int y2,
                            uint32_t color) {
  if (y1 < 0)
    y1 = 0;
  if (y2 >= SCREEN_H)
    y2 = SCREEN_H - 1;
  if (y1 > y2)
    return;
  for (int y = y1; y <= y2; y++) {
    buffer[y * SCREEN_W + x] = color;
  }
}

void Raycast_Render(volatile uint32_t *targetBuffer) {
  for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
    if (i < (SCREEN_W * SCREEN_H) / 2)
      targetBuffer[i] = COL_CEILING;
    else
      targetBuffer[i] = COL_FLOOR;
  }

  for (int x = 0; x < SCREEN_W; x++) {
    float cameraX = 2 * x / (float)SCREEN_W - 1;
    float rayDirX = dirX + planeX * cameraX;
    float rayDirY = dirY + planeY * cameraX;

    int mapX = (int)posX;
    int mapY = (int)posY;

    float sideDistX, sideDistY;
    float deltaDistX = (rayDirX == 0) ? 1e30 : fabs(1 / rayDirX);
    float deltaDistY = (rayDirY == 0) ? 1e30 : fabs(1 / rayDirY);
    float perpWallDist;

    int stepX, stepY;
    int hit = 0;
    int side;

    if (rayDirX < 0) {
      stepX = -1;
      sideDistX = (posX - mapX) * deltaDistX;
    } else {
      stepX = 1;
      sideDistX = (mapX + 1.0f - posX) * deltaDistX;
    }
    if (rayDirY < 0) {
      stepY = -1;
      sideDistY = (posY - mapY) * deltaDistY;
    } else {
      stepY = 1;
      sideDistY = (mapY + 1.0f - posY) * deltaDistY;
    }

    while (hit == 0) {
      if (sideDistX < sideDistY) {
        sideDistX += deltaDistX;
        mapX += stepX;
        side = 0;
      } else {
        sideDistY += deltaDistY;
        mapY += stepY;
        side = 1;
      }
      if (worldMap[mapX][mapY] > 0)
        hit = 1;
    }

    if (side == 0)
      perpWallDist = (sideDistX - deltaDistX);
    else
      perpWallDist = (sideDistY - deltaDistY);

    int lineHeight = (int)(SCREEN_H / perpWallDist);
    int drawStart = -lineHeight / 2 + SCREEN_H / 2;
    int drawEnd = lineHeight / 2 + SCREEN_H / 2;

    uint32_t color = COL_WALL;
    switch (worldMap[mapX][mapY]) {
    case 2:
      color = 0xFF00FFFF;
      break;
    case 3:
      color = 0xFFFF00FF;
      break;
    case 4:
      color = 0xFFFF0000;
      break;
    }

    if (side == 1)
      color = (color & 0xFEFEFEFE) >> 1;

    color = Darken_Color(color, perpWallDist);
    Fast_Draw_VLine(targetBuffer, x, drawStart, drawEnd, color);
  }
}

uint32_t Darken_Color(uint32_t color, float distance) {
  float intensity = 1.0f - (distance / FOG_DISTANCE);
  if (intensity < 0)
    intensity = 0;

  uint8_t a = (color >> 24) & 0xFF;
  uint8_t r = (color >> 16) & 0xFF;
  uint8_t g = (color >> 8) & 0xFF;
  uint8_t b = (color) & 0xFF;

  r = (uint8_t)(r * intensity);
  g = (uint8_t)(g * intensity);
  b = (uint8_t)(b * intensity);

  return (a << 24) | (r << 16) | (g << 8) | b;
}

void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 432;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    Error_Handler();
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
    Error_Handler();
  RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                 RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_7) != HAL_OK)
    Error_Handler();
}

void Error_Handler(void) {
  while (1) {
    BSP_LED_Toggle(LED1);
    HAL_Delay(100);
  }
}