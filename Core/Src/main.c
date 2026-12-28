/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdlib.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

CRC_HandleTypeDef hcrc;

DMA2D_HandleTypeDef hdma2d;

I2C_HandleTypeDef hi2c3;

LTDC_HandleTypeDef hltdc;

SPI_HandleTypeDef hspi5;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart1;

SDRAM_HandleTypeDef hsdram1;

/* USER CODE BEGIN PV */
/* Thông số màn hình 240x320 tại SDRAM Bank 2 */
#define LCD_WIDTH   240
#define LCD_HEIGHT  320
uint16_t lcd_fb[LCD_WIDTH * LCD_HEIGHT];
#define LCD_FB lcd_fb

/* Bảng màu RGB565 */
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_GRAY    0x2104
#define COLOR_DARK    0x1082
#define COLOR_CYAN    0x07FF // Khối I
#define COLOR_YELLOW  0xFFE0 // Khối O
#define COLOR_PURPLE  0x8010 // Khối T
#define COLOR_GREEN   0x07E0 // Khối S
#define COLOR_RED     0xF800 // Khối Z
#define COLOR_BLUE    0x001F // Khối J
#define COLOR_ORANGE  0xFD20 // Khối L

/* Giá trị ADC từ Joystick qua DMA: [0]=VRx (PA5), [1]=VRy (PC3) */
volatile uint16_t joy_val[2] = {2048, 2048};

/* Bàn cờ Tetris: 10x20 ô, mỗi ô 15x15 px */
#define COLS      10
#define ROWS      20
#define CELL_SIZE 15
#define BOARD_X   8
#define BOARD_Y   10

uint16_t board[ROWS][COLS] = {0};

const uint16_t PIECE_COLORS[7] = {
    COLOR_CYAN, COLOR_YELLOW, COLOR_PURPLE,
    COLOR_GREEN, COLOR_RED, COLOR_BLUE, COLOR_ORANGE
};

/* 7 khối Tetromino chuẩn (4x4) */
const uint8_t SHAPES[7][4][4] = {
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}}, // I
    {{0,0,0,0},{0,1,1,0},{0,1,1,0},{0,0,0,0}}, // O
    {{0,0,0,0},{0,1,0,0},{1,1,1,0},{0,0,0,0}}, // T
    {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}}, // S
    {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}}, // Z
    {{0,0,0,0},{1,0,0,0},{1,1,1,0},{0,0,0,0}}, // J
    {{0,0,0,0},{0,0,1,0},{1,1,1,0},{0,0,0,0}}  // L
};

uint8_t cur_shape[4][4];
uint16_t cur_color = COLOR_CYAN;
int cur_x = 3, cur_y = 0;
int next_id = 0;
uint32_t score = 0;
uint32_t lines_cleared = 0;
uint8_t game_over = 0;

/* Biến điều khiển còi chủ động PE5 (không dùng HAL_Delay) */
uint8_t  buzz_pulses = 0;
uint8_t  buzz_state  = 0;
uint16_t buzz_on_ms  = 0;
uint16_t buzz_off_ms = 0;
uint32_t buzz_timer  = 0;

/* Font 5x7 cho chữ số 0-9 */
const uint8_t FONT_DIGITS[10][7] = {
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 0
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 1
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, // 2
    {0x0E,0x11,0x01,0x06,0x01,0x11,0x0E}, // 3
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 4
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 5
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 6
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 7
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 8
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}  // 9
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_CRC_Init(void);
static void MX_DMA2D_Init(void);
static void MX_FMC_Init(void);
static void MX_I2C3_Init(void);
static void MX_LTDC_Init(void);
static void MX_SPI5_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* --- 1. KHỞI TẠO SDRAM BANK 2 CHO HCLK = 72 MHz (SDCLK = 36 MHz) --- */
void My_SDRAM_Init(void) {
    FMC_SDRAM_CommandTypeDef cmd = {0};

    cmd.CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;
    cmd.CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    cmd.AutoRefreshNumber = 1;
    HAL_SDRAM_SendCommand(&hsdram1, &cmd, 0xFFFF);
    HAL_Delay(2);

    cmd.CommandMode = FMC_SDRAM_CMD_PALL;
    HAL_SDRAM_SendCommand(&hsdram1, &cmd, 0xFFFF);

    cmd.CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
    cmd.AutoRefreshNumber = 4;
    HAL_SDRAM_SendCommand(&hsdram1, &cmd, 0xFFFF);

    /* Tự khớp CAS Latency với cấu hình trong MX_FMC_Init() */
    uint32_t cas_bits = (hsdram1.Init.CASLatency == FMC_SDRAM_CAS_LATENCY_2) ? 0x0020 : 0x0030;
    cmd.CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
    cmd.AutoRefreshNumber = 1;
    cmd.ModeRegisterDefinition = 0x0200 | cas_bits;
    HAL_SDRAM_SendCommand(&hsdram1, &cmd, 0xFFFF);

    /* Tắt bảo vệ ghi và đặt chu kỳ làm tươi cho SDCLK = 36 MHz */
    HAL_SDRAM_WriteProtection_Disable(&hsdram1);
    HAL_SDRAM_ProgramRefreshRate(&hsdram1, 542);
}

/* --- 2. KHỞI TẠO CHIP MÀN HÌNH ILI9341 QUA SPI5 --- */
static void LCD_WriteReg(uint8_t reg) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET); // WRX = 0
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);  // CSX = 0
    HAL_SPI_Transmit(&hspi5, &reg, 1, 100);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);    // CSX = 1
}

static void LCD_WriteData(uint8_t data) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);   // WRX = 1
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi5, &data, 1, 100);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
}

void My_ILI9341_Init(void) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_Delay(50);

    LCD_WriteReg(0xCA); LCD_WriteData(0xC3); LCD_WriteData(0x08); LCD_WriteData(0x50);
    LCD_WriteReg(0xCF); LCD_WriteData(0x00); LCD_WriteData(0xC1); LCD_WriteData(0x30);
    LCD_WriteReg(0xED); LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0x12); LCD_WriteData(0x81);
    LCD_WriteReg(0xE8); LCD_WriteData(0x85); LCD_WriteData(0x00); LCD_WriteData(0x78);
    LCD_WriteReg(0xCB); LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00); LCD_WriteData(0x34); LCD_WriteData(0x02);
    LCD_WriteReg(0xF7); LCD_WriteData(0x20);
    LCD_WriteReg(0xEA); LCD_WriteData(0x00); LCD_WriteData(0x00);
    LCD_WriteReg(0xB1); LCD_WriteData(0x00); LCD_WriteData(0x1B);
    LCD_WriteReg(0xB6); LCD_WriteData(0x0A); LCD_WriteData(0xA2);
    LCD_WriteReg(0xC0); LCD_WriteData(0x10);
    LCD_WriteReg(0xC1); LCD_WriteData(0x10);
    LCD_WriteReg(0xC5); LCD_WriteData(0x45); LCD_WriteData(0x15);
    LCD_WriteReg(0xC7); LCD_WriteData(0x90);
    LCD_WriteReg(0x36); LCD_WriteData(0xC8);
    LCD_WriteReg(0xF2); LCD_WriteData(0x00);
    LCD_WriteReg(0xB0); LCD_WriteData(0xC2);
    LCD_WriteReg(0xB6); LCD_WriteData(0x0A); LCD_WriteData(0xA7); LCD_WriteData(0x27); LCD_WriteData(0x04);
    LCD_WriteReg(0x2A); LCD_WriteData(0x00); LCD_WriteData(0x00); LCD_WriteData(0x00); LCD_WriteData(0xEF);
    LCD_WriteReg(0x2B); LCD_WriteData(0x00); LCD_WriteData(0x00); LCD_WriteData(0x01); LCD_WriteData(0x3F);
    LCD_WriteReg(0xF6); LCD_WriteData(0x01); LCD_WriteData(0x00); LCD_WriteData(0x06);
    LCD_WriteReg(0x2C);
    HAL_Delay(120);
    LCD_WriteReg(0x26); LCD_WriteData(0x01);
    LCD_WriteReg(0x11); // Sleep Out
    HAL_Delay(120);
    LCD_WriteReg(0x29); // Display ON
    LCD_WriteReg(0x2C);
}

/* --- 3. ĐIỀU KHIỂN CÒI CHỦ ĐỘNG TRÊN PE5 (NON-BLOCKING) --- */
void Buzzer_Trigger(uint8_t pulses, uint16_t on_ms, uint16_t off_ms) {
    buzz_pulses = pulses;
    buzz_on_ms  = on_ms;
    buzz_off_ms = off_ms;
    buzz_state  = 1;
    buzz_timer  = HAL_GetTick();
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_SET);
}

void Buzzer_Update(uint32_t now) {
    if (buzz_state == 1) {
        if (now - buzz_timer >= buzz_on_ms) {
            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_RESET);
            buzz_pulses--;
            if (buzz_pulses > 0) {
                buzz_state = 2;
                buzz_timer = now;
            } else {
                buzz_state = 0;
            }
        }
    } else if (buzz_state == 2) {
        if (now - buzz_timer >= buzz_off_ms) {
            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_SET);
            buzz_state = 1;
            buzz_timer = now;
        }
    }
}

/* --- 4. HÀM VẼ ĐỒ HỌA VÀ CHỮ MINI --- */
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    for (uint16_t j = y; j < y + h && j < LCD_HEIGHT; j++) {
        for (uint16_t i = x; i < x + w && i < LCD_WIDTH; i++) {
            LCD_FB[j * LCD_WIDTH + i] = color;
        }
    }
}

void LCD_FillScreen(uint16_t color) {
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

static const uint8_t* GetCharBitmap(char ch) {
    static const uint8_t L_A[7]={0x0E,0x11,0x11,0x1F,0x11,0x11,0x11};
    static const uint8_t L_C[7]={0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    static const uint8_t L_E[7]={0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F};
    static const uint8_t L_G[7]={0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    static const uint8_t L_I[7]={0x0E,0x04,0x04,0x04,0x04,0x04,0x0E};
    static const uint8_t L_L[7]={0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    static const uint8_t L_M[7]={0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    static const uint8_t L_N[7]={0x11,0x19,0x15,0x13,0x11,0x11,0x11};
    static const uint8_t L_O[7]={0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const uint8_t L_R[7]={0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    static const uint8_t L_S[7]={0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    static const uint8_t L_T[7]={0x1F,0x04,0x04,0x04,0x04,0x04,0x04};
    static const uint8_t L_V[7]={0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    static const uint8_t L_X[7]={0x11,0x11,0x0A,0x04,0x0A,0x11,0x11};

    if (ch >= '0' && ch <= '9') return FONT_DIGITS[ch - '0'];
    switch (ch) {
        case 'A': return L_A; case 'C': return L_C; case 'E': return L_E;
        case 'G': return L_G; case 'I': return L_I; case 'L': return L_L;
        case 'M': return L_M; case 'N': return L_N; case 'O': return L_O;
        case 'R': return L_R; case 'S': return L_S; case 'T': return L_T;
        case 'V': return L_V; case 'X': return L_X; default:  return NULL;
    }
}

void LCD_DrawText(uint16_t x, uint16_t y, const char *str, uint16_t color, uint8_t scale) {
    while (*str) {
        const uint8_t *bmp = GetCharBitmap(*str);
        if (bmp) {
            for (int r = 0; r < 7; r++) {
                for (int c = 0; c < 5; c++) {
                    if (bmp[r] & (0x10 >> c)) {
                        LCD_FillRect(x + c * scale, y + r * scale, scale, scale, color);
                    }
                }
            }
        }
        x += 6 * scale;
        str++;
    }
}

void LCD_DrawNumber(uint16_t x, uint16_t y, uint32_t num, uint16_t color, uint8_t scale) {
    char buf[8];
    int idx = 0;
    if (num == 0) {
        buf[idx++] = '0';
    } else {
        char tmp[8];
        int t = 0;
        while (num > 0 && t < 7) { tmp[t++] = '0' + (num % 10); num /= 10; }
        while (t > 0) { buf[idx++] = tmp[--t]; }
    }
    buf[idx] = '\0';
    LCD_FillRect(x, y, 70, 7 * scale + 2, COLOR_BLACK);
    LCD_DrawText(x, y, buf, color, scale);
}

/* --- 5. LOGIC GAME TETRIS --- */
void DrawSidebarInfo(void) {
    /* Vẽ khối NEXT */
    LCD_FillRect(170, 42, 56, 56, COLOR_DARK);
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (SHAPES[next_id][r][c]) {
                LCD_FillRect(174 + c * 12, 46 + r * 12, 10, 10, PIECE_COLORS[next_id]);
            }
        }
    }
    LCD_DrawNumber(168, 138, score, COLOR_YELLOW, 2);
    LCD_DrawNumber(168, 204, lines_cleared, COLOR_CYAN, 2);
}

int CheckCollision(int nx, int ny, uint8_t shape[4][4]) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (shape[r][c]) {
                int bx = nx + c;
                int by = ny + r;
                if (bx < 0 || bx >= COLS || by >= ROWS) return 1;
                if (by >= 0 && board[by][bx] != 0) return 1;
            }
        }
    }
    return 0;
}

void SpawnPiece(void) {
    int id = next_id;
    next_id = rand() % 7;
    memcpy(cur_shape, SHAPES[id], 16);
    cur_color = PIECE_COLORS[id];
    cur_x = 3;
    cur_y = 0;
    DrawSidebarInfo();

    if (CheckCollision(cur_x, cur_y, cur_shape)) {
        game_over = 1;
        Buzzer_Trigger(1, 450, 0); // Bíp dài báo Game Over
        LCD_FillRect(BOARD_X + 12, BOARD_Y + 115, 126, 62, COLOR_RED);
        LCD_DrawText(BOARD_X + 51, BOARD_Y + 125, "GAME", COLOR_WHITE, 2);
        LCD_DrawText(BOARD_X + 51, BOARD_Y + 149, "OVER", COLOR_WHITE, 2);
    }
}

void LockAndClearLines(void) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (cur_shape[r][c] && (cur_y + r) >= 0) {
                board[cur_y + r][cur_x + c] = cur_color;
            }
        }
    }

    uint8_t cleared = 0;
    for (int r = ROWS - 1; r >= 0; r--) {
        int full = 1;
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == 0) { full = 0; break; }
        }
        if (full) {
            cleared++;
            for (int row = r; row > 0; row--) {
                memcpy(board[row], board[row - 1], sizeof(board[0]));
            }
            memset(board[0], 0, sizeof(board[0]));
            r++;
        }
    }

    if (cleared > 0) {
        const uint16_t pts[5] = {0, 100, 300, 500, 800};
        score += pts[cleared];
        lines_cleared += cleared;
        Buzzer_Trigger(cleared + 1, 55, 45); // Bíp nhiều nhịp khi ăn hàng
    } else {
        Buzzer_Trigger(1, 18, 0); // Bíp rất ngắn khi gạch chạm đáy
    }

    SpawnPiece();
}

void RotatePiece(void) {
    uint8_t tmp[4][4];
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            tmp[c][3 - r] = cur_shape[r][c];
        }
    }
    if (!CheckCollision(cur_x, cur_y, tmp)) {
        memcpy(cur_shape, tmp, 16);
        Buzzer_Trigger(1, 25, 0);
    } else if (!CheckCollision(cur_x - 1, cur_y, tmp)) {
        cur_x--; memcpy(cur_shape, tmp, 16);
        Buzzer_Trigger(1, 25, 0);
    } else if (!CheckCollision(cur_x + 1, cur_y, tmp)) {
        cur_x++; memcpy(cur_shape, tmp, 16);
        Buzzer_Trigger(1, 25, 0);
    }
}

void DrawBoard(void) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            uint16_t color = board[r][c] ? board[r][c] : COLOR_GRAY;
            LCD_FillRect(BOARD_X + c * CELL_SIZE + 1,
                         BOARD_Y + r * CELL_SIZE + 1,
                         CELL_SIZE - 2, CELL_SIZE - 2, color);
        }
    }
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (cur_shape[r][c] && (cur_y + r) >= 0) {
                LCD_FillRect(BOARD_X + (cur_x + c) * CELL_SIZE + 1,
                             BOARD_Y + (cur_y + r) * CELL_SIZE + 1,
                             CELL_SIZE - 2, CELL_SIZE - 2, cur_color);
            }
        }
    }
}

void ResetGame(void) {
    memset(board, 0, sizeof(board));
    score = 0;
    lines_cleared = 0;
    game_over = 0;
    next_id = rand() % 7;

    LCD_FillScreen(COLOR_BLACK);
    /* Khung trắng bàn cờ */
    LCD_FillRect(BOARD_X - 2, BOARD_Y - 2, COLS * CELL_SIZE + 4, ROWS * CELL_SIZE + 4, COLOR_WHITE);
    LCD_FillRect(BOARD_X, BOARD_Y, COLS * CELL_SIZE, ROWS * CELL_SIZE, COLOR_BLACK);

    /* Nhãn cột thông tin bên phải */
    LCD_DrawText(172, 18,  "NEXT",  COLOR_WHITE, 2);
    LCD_DrawText(168, 114, "SCORE", COLOR_WHITE, 2);
    LCD_DrawText(168, 180, "LINE",  COLOR_WHITE, 2);

    SpawnPiece();
    DrawBoard();
    Buzzer_Trigger(2, 40, 40); // Báo hiệu bắt đầu ván mới
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_CRC_Init();
  MX_DMA2D_Init();
  MX_FMC_Init();
  MX_I2C3_Init();
  MX_LTDC_Init();
  MX_SPI5_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  /* Tắt tạm LTDC, bỏ qua SDRAM và khởi tạo chip màn hình ILI9341 */
    __HAL_LTDC_DISABLE(&hltdc);
    HAL_Delay(10);

    My_ILI9341_Init();

    /* Tắt Layer 1 và ép Layer 0 đọc đúng RAM nội RGB565 */
    __HAL_LTDC_LAYER_DISABLE(&hltdc, 1);
    __HAL_LTDC_LAYER_ENABLE(&hltdc, 0);
    HAL_LTDC_SetPixelFormat(&hltdc, LTDC_PIXEL_FORMAT_RGB565, 0);
    HAL_LTDC_SetWindowPosition(&hltdc, 0, 0, 0);
    HAL_LTDC_SetWindowSize(&hltdc, LCD_WIDTH, LCD_HEIGHT, 0);
    HAL_LTDC_SetAlpha(&hltdc, 255, 0);
    HAL_LTDC_SetAddress(&hltdc, (uint32_t)lcd_fb, 0);
    __HAL_LTDC_ENABLE(&hltdc);

    /* Tắt ngắt DMA để tránh nghẽn CPU (DMA vẫn tự cập nhật joy_val ngầm) */
    HAL_NVIC_DisableIRQ(DMA2_Stream0_IRQn);
    HAL_NVIC_DisableIRQ(DMA2_Stream4_IRQn);
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)joy_val, 2);

    HAL_Delay(20);
    srand(joy_val[0] + joy_val[1] + HAL_GetTick());

    /* Bật LED xanh PG13 trên mạch (nếu tạo từ Board Selector) để báo đã tới ResetGame */
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_13, GPIO_PIN_SET);
    ResetGame();

    uint32_t last_fall = HAL_GetTick();
    uint32_t last_move = HAL_GetTick();
    uint8_t prev_btn = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	uint32_t now = HAL_GetTick();
	Buzzer_Update(now);

	/* Nút xoay / chơi lại: nhấn SW trên Joystick (PE2=0) hoặc nút xanh USER (PA0=1) */
	uint8_t btn_pressed = (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == GPIO_PIN_RESET) ||
	                      (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);

	if (game_over) {
	    if (btn_pressed && !prev_btn) {
	        ResetGame();
	        last_fall = now;
	    }
	    prev_btn = btn_pressed;
	    continue;
	}

	uint8_t need_redraw = 0;

	/* 1. Xoay khối khi nhấn nút */
	if (btn_pressed && !prev_btn) {
	    RotatePiece();
	    need_redraw = 1;
	}
	prev_btn = btn_pressed;

	/* 2. Di chuyển Trái / Phải (trục X - PA5) */
	if (now - last_move > 130) {
	    if (joy_val[0] < 1000 && !CheckCollision(cur_x - 1, cur_y, cur_shape)) {
	        cur_x--; need_redraw = 1; last_move = now;
	    } else if (joy_val[0] > 3000 && !CheckCollision(cur_x + 1, cur_y, cur_shape)) {
	        cur_x++; need_redraw = 1; last_move = now;
	    }
	}

	/* 3. Tốc độ rơi tăng dần theo số hàng, kéo cần xuống (trục Y - PC3) để rơi nhanh */
	uint32_t base_speed = (lines_cleared / 5) * 35;
	uint32_t normal_interval = (base_speed < 430) ? (550 - base_speed) : 120;
	uint32_t fall_interval = (joy_val[1] > 3000) ? 65 : normal_interval;

	if (now - last_fall > fall_interval) {
	    if (!CheckCollision(cur_x, cur_y + 1, cur_shape)) {
	        cur_y++;
	    } else {
	        LockAndClearLines();
	    }
	    if (!game_over) need_redraw = 1;
	    last_fall = now;
	}

	if (need_redraw) {
	    DrawBoard();
	}
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 3;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_13;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief CRC Initialization Function
  * @param None
  * @retval None
  */
static void MX_CRC_Init(void)
{

  /* USER CODE BEGIN CRC_Init 0 */

  /* USER CODE END CRC_Init 0 */

  /* USER CODE BEGIN CRC_Init 1 */

  /* USER CODE END CRC_Init 1 */
  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CRC_Init 2 */

  /* USER CODE END CRC_Init 2 */

}

/**
  * @brief DMA2D Initialization Function
  * @param None
  * @retval None
  */
static void MX_DMA2D_Init(void)
{

  /* USER CODE BEGIN DMA2D_Init 0 */

  /* USER CODE END DMA2D_Init 0 */

  /* USER CODE BEGIN DMA2D_Init 1 */

  /* USER CODE END DMA2D_Init 1 */
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_ARGB8888;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_ARGB8888;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  if (HAL_DMA2D_Init(&hdma2d) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DMA2D_Init 2 */

  /* USER CODE END DMA2D_Init 2 */

}

/**
  * @brief I2C3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C3_Init(void)
{

  /* USER CODE BEGIN I2C3_Init 0 */

  /* USER CODE END I2C3_Init 0 */

  /* USER CODE BEGIN I2C3_Init 1 */

  /* USER CODE END I2C3_Init 1 */
  hi2c3.Instance = I2C3;
  hi2c3.Init.ClockSpeed = 100000;
  hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c3.Init.OwnAddress1 = 0;
  hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c3.Init.OwnAddress2 = 0;
  hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c3, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c3, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C3_Init 2 */

  /* USER CODE END I2C3_Init 2 */

}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */

  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 9;
  hltdc.Init.VerticalSync = 1;
  hltdc.Init.AccumulatedHBP = 29;
  hltdc.Init.AccumulatedVBP = 3;
  hltdc.Init.AccumulatedActiveW = 269;
  hltdc.Init.AccumulatedActiveH = 323;
  hltdc.Init.TotalWidth = 279;
  hltdc.Init.TotalHeigh = 327;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 240;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 320;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_PAxCA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_PAxCA;
  pLayerCfg.FBStartAdress = 0xD0000000;
  pLayerCfg.ImageWidth = 240;
  pLayerCfg.ImageHeight = 320;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */

  /* USER CODE END LTDC_Init 2 */

}

/**
  * @brief SPI5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI5_Init(void)
{

  /* USER CODE BEGIN SPI5_Init 0 */

  /* USER CODE END SPI5_Init 0 */

  /* USER CODE BEGIN SPI5_Init 1 */

  /* USER CODE END SPI5_Init 1 */
  /* SPI5 parameter configuration*/
  hspi5.Instance = SPI5;
  hspi5.Init.Mode = SPI_MODE_MASTER;
  hspi5.Init.Direction = SPI_DIRECTION_2LINES;
  hspi5.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi5.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi5.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi5.Init.NSS = SPI_NSS_SOFT;
  hspi5.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi5.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi5.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi5.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi5.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI5_Init 2 */

  /* USER CODE END SPI5_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

}

/* FMC initialization function */
static void MX_FMC_Init(void)
{

  /* USER CODE BEGIN FMC_Init 0 */

  /* USER CODE END FMC_Init 0 */

  FMC_SDRAM_TimingTypeDef SdramTiming = {0};

  /* USER CODE BEGIN FMC_Init 1 */

  /* USER CODE END FMC_Init 1 */

  /** Perform the SDRAM1 memory initialization sequence
  */
  hsdram1.Instance = FMC_SDRAM_DEVICE;
  /* hsdram1.Init */
  hsdram1.Init.SDBank = FMC_SDRAM_BANK2;
  hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
  hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
  hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
  hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
  hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
  hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
  hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
  hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_DISABLE;
  hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;
  /* SdramTiming */
  SdramTiming.LoadToActiveDelay = 2;
  SdramTiming.ExitSelfRefreshDelay = 7;
  SdramTiming.SelfRefreshTime = 4;
  SdramTiming.RowCycleDelay = 7;
  SdramTiming.WriteRecoveryTime = 3;
  SdramTiming.RPDelay = 2;
  SdramTiming.RCDDelay = 2;

  if (HAL_SDRAM_Init(&hsdram1, &SdramTiming) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FMC_Init 2 */

  /* USER CODE END FMC_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, NCS_MEMS_SPI_Pin|CSX_Pin|OTG_FS_PSO_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(ACP_RST_GPIO_Port, ACP_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, RDX_Pin|WRX_DCX_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, LD3_Pin|LD4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : JOY_SW_Pin */
  GPIO_InitStruct.Pin = JOY_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(JOY_SW_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BUZZER_Pin */
  GPIO_InitStruct.Pin = BUZZER_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : NCS_MEMS_SPI_Pin CSX_Pin OTG_FS_PSO_Pin */
  GPIO_InitStruct.Pin = NCS_MEMS_SPI_Pin|CSX_Pin|OTG_FS_PSO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : B1_Pin MEMS_INT1_Pin MEMS_INT2_Pin TP_INT1_Pin */
  GPIO_InitStruct.Pin = B1_Pin|MEMS_INT1_Pin|MEMS_INT2_Pin|TP_INT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : ACP_RST_Pin */
  GPIO_InitStruct.Pin = ACP_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(ACP_RST_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_OC_Pin */
  GPIO_InitStruct.Pin = OTG_FS_OC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(OTG_FS_OC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BOOT1_Pin */
  GPIO_InitStruct.Pin = BOOT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BOOT1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : OTG_HS_ID_Pin OTG_HS_DM_Pin OTG_HS_DP_Pin */
  GPIO_InitStruct.Pin = OTG_HS_ID_Pin|OTG_HS_DM_Pin|OTG_HS_DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF12_OTG_HS_FS;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : VBUS_HS_Pin */
  GPIO_InitStruct.Pin = VBUS_HS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(VBUS_HS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : TE_Pin */
  GPIO_InitStruct.Pin = TE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(TE_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : RDX_Pin WRX_DCX_Pin */
  GPIO_InitStruct.Pin = RDX_Pin|WRX_DCX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : LD3_Pin LD4_Pin */
  GPIO_InitStruct.Pin = LD3_Pin|LD4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
