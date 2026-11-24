/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  *
  * [版本紀錄]
  * v1.0 (基礎遊玩與修復版)
  * - 實作 7x5 網格系統、戰機控制 (SW2/SW3)、子彈定時生成與推進。
  * - 修復 1: 加入開始畫面指示，螢幕中央顯示 "PRESS SW1 TO START"。
  * - 修復 2: 遊戲進行中保留棋盤格背景（修改 LCD_Render_Grid 不清空為全黑）。
  * - 修復 3: Game Over 狀態加入畫面提示，顯示 "GAME OVER"。
  *
  * v2.0 (加入周邊硬體功能)
  * - 實作: 七段顯示器存活計分 (使用 TIM6 中斷掃描)。
  * - 實作: 蜂鳴器遊戲音效 (使用 TIM21_CH1 PWM)。
  *
  * v2.1 (操作手感優化)
  * - 修復: 按鍵防彈跳改為「非阻塞式邊緣觸發」，解決按住方向鍵時子彈會停止移動的 Bug。
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "st7735.h"
#include "fonts.h"
#include <stdlib.h>
#include <stdbool.h>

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
 SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim6;
TIM_HandleTypeDef htim21;

/* USER CODE BEGIN PV */

/* --- 遊戲狀態定義 --- */
typedef enum {
    STATE_READY,     // 開機待機（等待 SW1 開始）
    STATE_PLAYING,   // 遊戲進行中
    STATE_PAUSED,    // 遊戲暫停（按下 SW1 切換）
    STATE_GAMEOVER   // 被擊中結束
} GameState;

/* --- 全域變數 --- */
volatile GameState game_state = STATE_READY;

uint8_t bullet_grid[7][5] = {0}; // 7x5 網格：0=無子彈, 1=敵方子彈
uint8_t player_y = 2;            // 我方戰機初始在 (0, 2)

uint16_t survival_score = 0;     // 存活時間（秒）
bool seg_blink_on = true;        // Game Over 閃爍開關

/* Timer 中斷產生的時間旗標 */
volatile bool flag_500ms = false;
volatile uint8_t tick_500ms_count = 0; // 計算 1.0s (2次) 與 1.5s (3次)
volatile uint32_t ms_tick = 0; // 供遊戲計時用的 1ms 計數器

/* 定義棋盤格背景深色 */
#define COLOR_DARK_GRAY ST7735_COLOR565(64, 64, 64)

/* --- 七段顯示器相關變數 --- */
const uint8_t seg7_table[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x00 }; // 0~9, 全暗(10)
uint8_t seg7_data[4] = { 0 };       // 存放要顯示的四個數字
uint8_t dot_matrix_data[8] = { 0 }; // 點矩陣資料 (本次不用，填 0 關閉)

/* --- 音符頻率定義 (Hz) --- */
#define NOTE_REST 0
#define NOTE_E4   330
#define NOTE_F4   349
#define NOTE_G4   392
#define NOTE_GS4  415  // Ab4
#define NOTE_A4   440
#define NOTE_AS4  466  // Bb4
#define NOTE_B4   494
#define NOTE_C5   523
#define NOTE_E5   659
#define NOTE_G5   784
#define NOTE_C6   1047

/* --- 音效系統結構與編號 --- */
typedef struct {
    uint16_t freq;      // 頻率 (Hz)，0 代表休止符
    uint16_t duration;  // 持續時間 (ms)
} Note_t;

typedef enum {
    SFX_NONE = 0,
    SFX_BOOT,       // 開機音效
    SFX_GAMEOVER,   // Super Mario Game Over 音效
    SFX_MOVE_UP,    // 戰機上移音效
    SFX_MOVE_DOWN   // 戰機下移音效
} SoundID_t;

/* 1. 開機音效：8-bit 街機上行琶音 (總長約 450ms) */
const Note_t MELODY_BOOT[] = {
    {NOTE_C5, 80}, {NOTE_REST, 15},
    {NOTE_E5, 80}, {NOTE_REST, 15},
    {NOTE_G5, 80}, {NOTE_REST, 15},
    {NOTE_C6, 180}
};

/* 2. Game Over 音效：還原 Super Mario 經典旋律 (總長約 2.1s) */
const Note_t MELODY_GAMEOVER[] = {
    {NOTE_C5,  150}, {NOTE_REST, 30},
    {NOTE_G4,  150}, {NOTE_REST, 30},
    {NOTE_E4,  200}, {NOTE_REST, 20},
    {NOTE_A4,  130}, {NOTE_B4,  130}, {NOTE_A4,  130},
    {NOTE_GS4, 140}, {NOTE_AS4, 140}, {NOTE_GS4, 140},
    {NOTE_G4,  120}, {NOTE_F4,  120}, {NOTE_G4,  450}
};

/* 3. 戰機上下移動短音效 (50ms) */
const Note_t MELODY_MOVE_UP[]   = { {1000, 50} };
const Note_t MELODY_MOVE_DOWN[] = { {800,  50} };

/* 音效播放器狀態變數 */
const Note_t *current_melody = NULL;
uint8_t  melody_len    = 0;
uint8_t  note_idx      = 0;
uint32_t note_end_time = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM21_Init(void);
/* USER CODE BEGIN PFP */
void Display_Output(void);
void Buzzer_Play(uint32_t freq);
void Sound_Play(SoundID_t sfx_id);
void Sound_Update(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* --- 螢幕與網格尺寸定義 --- */
#define LCD_W  160
#define LCD_H  128

/* 7x5 網格計算：每個格子寬 23 px、高 26 px */
#define CELL_W 23
#define CELL_H 26

/* 將網格座標 (gx, gy) 換算成該格左上角的螢幕像素 (px, py) */
#define GET_PX(gx) ((gx) * CELL_W)
#define GET_PY(gy) ((gy) * CELL_H)

/* --- 繪圖函式實作 --- */

/* 繪製我方戰機（機頭朝右） */
void LCD_Draw_Player(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (CELL_H / 2);

    // 1. 上下機翼（白色，靠近左側）
    ST7735_FillRectangleFast(px + 2, py + 3, 6, CELL_H - 6, ST7735_WHITE);
    // 2. 主機身（青藍色，橫向）
    ST7735_FillRectangleFast(px + 4, mid_y - 3, CELL_W - 8, 6, ST7735_CYAN);
    // 3. 機頭尖端（白色）
    ST7735_FillRectangleFast(px + CELL_W - 5, mid_y - 1, 4, 3, ST7735_WHITE);
}

/* 繪製敵方戰機（固定在 6, 2，機頭朝左） */
void LCD_Draw_Enemy(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (CELL_H / 2);

    // 1. 敵機厚重機翼（紅色）
    ST7735_FillRectangleFast(px + 8, py + 2, 10, CELL_H - 4, ST7735_RED);
    // 2. 朝左雙炮管（紅色）
    ST7735_FillRectangleFast(px + 2, py + 5, 8, 3, ST7735_RED);
    ST7735_FillRectangleFast(px + 2, py + CELL_H - 8, 8, 3, ST7735_RED);
    // 3. 中央能量核心（亮黃色）
    ST7735_FillRectangleFast(px + 10, mid_y - 3, 6, 6, ST7735_YELLOW);
}

/* 繪製敵方子彈 */
void LCD_Draw_Bullet(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t cx = px + (CELL_W / 2);
    uint16_t cy = py + (CELL_H / 2);

    // 內外圈兩色相疊，紅外框 + 黃內核
    ST7735_FillRectangleFast(cx - 4, cy - 4, 8, 8, ST7735_RED);
    ST7735_FillRectangleFast(cx - 2, cy - 2, 4, 4, ST7735_YELLOW);
}

/* 繪製單一棋盤格背景底色 */
void LCD_Draw_Cell_Background(uint8_t x, uint8_t y) {
    uint16_t px = GET_PX(x);
    uint16_t py = GET_PY(y);
    if ((x + y) % 2 == 0) {
        ST7735_FillRectangleFast(px, py, CELL_W, CELL_H, COLOR_DARK_GRAY);
    } else {
        ST7735_FillRectangleFast(px, py, CELL_W, CELL_H, ST7735_BLACK);
    }
}

/* 繪製完整測試用棋盤格背景 */
void LCD_Draw_Checkerboard(void) {
    for (uint8_t x = 0; x < 7; x++) {
        for (uint8_t y = 0; y < 5; y++) {
            LCD_Draw_Cell_Background(x, y);
        }
    }
}

/* --- 遊戲畫面狀態提示 --- */
void Draw_Ready_Screen(void) {
    LCD_Draw_Checkerboard();
    LCD_Draw_Player(0, 2);
    LCD_Draw_Enemy(6, 2);
    // 在畫面中央顯示開始提示 (使用背景色蓋住字體背後)
    ST7735_WriteString(20, 55, "PRESS SW1 TO START", Font_7x10, ST7735_WHITE, ST7735_BLACK);
}

void Draw_GameOver_Screen(void) {
    ST7735_WriteString(40, 55, "GAME OVER", Font_11x18, ST7735_RED, ST7735_BLACK);
}

/* --- 遊戲邏輯與初始化 --- */

void Game_Reset(void) {
    for (int x = 0; x < 7; x++) {
        for (int y = 0; y < 5; y++) {
            bullet_grid[x][y] = 0;
        }
    }
    player_y = 2;
    survival_score = 0;
    tick_500ms_count = 0;
    seg_blink_on = true;

    // 清空並重繪遊戲初始狀態
    ST7735_FillScreenFast(ST7735_BLACK);
    LCD_Draw_Checkerboard();
    LCD_Draw_Player(0, player_y);
    LCD_Draw_Enemy(6, 2);
}

/* 生成一波新子彈 */
void Spawn_Bullet_Wave(void) {
    uint8_t count = (rand() % 3) + 2; // 產生 2~4 顆
    uint8_t spawned = 0;

    while (spawned < count) {
        uint8_t rand_y = rand() % 5;
        // 為了不蓋掉敵機本體，從 x=5 出現
        if (bullet_grid[5][rand_y] == 0) {
            bullet_grid[5][rand_y] = 1;
            spawned++;
        }
    }
}

/* 子彈向左推進一格 */
void Update_Bullets(void) {
    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 5; y++) {
            bullet_grid[x][y] = bullet_grid[x + 1][y];
        }
    }
    for (int y = 0; y < 5; y++) {
        bullet_grid[5][y] = 0;
    }
}

/* 蜂鳴器控制函式 */
// freq: 頻率(Hz), 傳入 0 代表關閉聲音
void Buzzer_Play(uint32_t freq) {
    if (freq == 0) {
        __HAL_TIM_SET_COMPARE(&htim21, TIM_CHANNEL_1, 0); // 關閉 PWM
    } else {
        // 時脈為 32MHz，PSC 為 31，計數頻率為 1MHz (1000000)
        uint32_t arr_val = (1000000 / freq) - 1;
        __HAL_TIM_SET_AUTORELOAD(&htim21, arr_val);       // 設定音調
        __HAL_TIM_SET_COMPARE(&htim21, TIM_CHANNEL_1, (arr_val + 1) / 2); // 50% 音量
    }
}

/* --- 新增：啟動指定音效副程式 --- */
void Sound_Play(SoundID_t sfx_id) {
    switch (sfx_id) {
        case SFX_BOOT:
            current_melody = MELODY_BOOT;
            melody_len = sizeof(MELODY_BOOT) / sizeof(Note_t);
            break;
        case SFX_GAMEOVER:
            current_melody = MELODY_GAMEOVER;
            melody_len = sizeof(MELODY_GAMEOVER) / sizeof(Note_t);
            break;
        case SFX_MOVE_UP:
            current_melody = MELODY_MOVE_UP;
            melody_len = sizeof(MELODY_MOVE_UP) / sizeof(Note_t);
            break;
        case SFX_MOVE_DOWN:
            current_melody = MELODY_MOVE_DOWN;
            melody_len = sizeof(MELODY_MOVE_DOWN) / sizeof(Note_t);
            break;
        case SFX_NONE:
        default:
            current_melody = NULL;
            melody_len = 0;
            Buzzer_Play(0);
            return;
    }

    // 立即播放第 1 個音符並設定結束時間點
    note_idx = 0;
    Buzzer_Play(current_melody[0].freq);
    note_end_time = ms_tick + current_melody[0].duration;
}

/* --- 新增：非阻塞式音效推進副程式 (放於主迴圈) --- */
void Sound_Update(void) {
    if (current_melody == NULL) return;

    if (ms_tick >= note_end_time) {
        note_idx++;
        if (note_idx < melody_len) {
            // 切換至下一個音符
            Buzzer_Play(current_melody[note_idx].freq);
            note_end_time = ms_tick + current_melody[note_idx].duration;
        } else {
            // 整首旋律播放完畢，自動靜音
            current_melody = NULL;
            Buzzer_Play(0);
        }
    }
}

/* 碰撞檢查 */
void Check_Collision(void) {
    if (bullet_grid[0][player_y] == 1) {
        game_state = STATE_GAMEOVER;
        Draw_GameOver_Screen(); // 顯示遊戲結束文字

        Sound_Play(SFX_GAMEOVER); // 播放新 Game Over 旋律
    }
}

/* 網格畫面更新 (結合底層驅動) */
void LCD_Render_Grid(void) {
    for (uint8_t x = 0; x < 6; x++) { // 不重畫敵機所在的 x=6
        for (uint8_t y = 0; y < 5; y++) {

            // 修復2: 清空該格時，畫回原本的棋盤格底色，而非全黑
            LCD_Draw_Cell_Background(x, y);

            // 畫子彈
            if (bullet_grid[x][y] == 1) {
                LCD_Draw_Bullet(x, y);
            }

            // 畫玩家 (若在此格)
            if (x == 0 && y == player_y) {
                LCD_Draw_Player(0, player_y);
            }
        }
    }
}

/* 按鍵處理函式 (v2.1 非阻塞式防彈跳) */
void Handle_Buttons(void) {
    static uint32_t last_btn_time = 0;

    // 定義按鍵的上一狀態，用來偵測「邊緣觸發 (Edge Trigger)」
    static GPIO_PinState last_sw1_state = GPIO_PIN_SET;
    static GPIO_PinState last_sw2_state = GPIO_PIN_SET;
    static GPIO_PinState last_sw3_state = GPIO_PIN_SET;

    // 讀取當前按鍵狀態
    GPIO_PinState curr_sw1_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3);
    GPIO_PinState curr_sw2_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_4);
    GPIO_PinState curr_sw3_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_6);

    // 每 50ms 檢查一次按鍵狀態 (非阻塞式防彈跳)
    if (ms_tick - last_btn_time > 50) {

        /* === 處理 SW1 (開始/暫停/重置) === */
        if (last_sw1_state == GPIO_PIN_SET && curr_sw1_state == GPIO_PIN_RESET) {
            if (game_state == STATE_READY || game_state == STATE_GAMEOVER) {
                srand(ms_tick);
                Game_Reset();
                Sound_Play(SFX_NONE);
                game_state = STATE_PLAYING;
            } else if (game_state == STATE_PLAYING) {
                game_state = STATE_PAUSED;
            } else if (game_state == STATE_PAUSED) {
                game_state = STATE_PLAYING;
            }
        }
        last_sw1_state = curr_sw1_state;

        /* === 處理 SW2 (向上移動 y-1) === */
        if (game_state == STATE_PLAYING) {
            if (last_sw2_state == GPIO_PIN_SET && curr_sw2_state == GPIO_PIN_RESET) {
                if (player_y > 0) {
                    LCD_Draw_Cell_Background(0, player_y);
                    player_y--;
                    LCD_Draw_Player(0, player_y);
                    Check_Collision();

                    Sound_Play(SFX_MOVE_UP);
                }
            }
        }
        last_sw2_state = curr_sw2_state;

        /* === 處理 SW3 (向下移動 y+1) === */
        if (game_state == STATE_PLAYING) {
            if (last_sw3_state == GPIO_PIN_SET && curr_sw3_state == GPIO_PIN_RESET) {
                if (player_y < 4) {
                    LCD_Draw_Cell_Background(0, player_y);
                    player_y++;
                    LCD_Draw_Player(0, player_y);
                    Check_Collision();

                    Sound_Play(SFX_MOVE_DOWN);
                }
            }
        }
        last_sw3_state = curr_sw3_state;

        // 更新檢查時間
        last_btn_time = ms_tick;
    }
}

/* 七段顯示器更新數值函式 (支援前綴 0 遮沒) */
void Update_Score_Display(uint16_t score) {
    if (game_state == STATE_GAMEOVER && !seg_blink_on) {
        // 遊戲結束閃爍時，關閉所有數字
        seg7_data[0] = 10; seg7_data[1] = 10; seg7_data[2] = 10; seg7_data[3] = 10;
        return;
    }

    uint8_t thousands = score / 1000;
    uint8_t hundreds = (score / 100) % 10;
    uint8_t tens = (score / 10) % 10;
    uint8_t units = score % 10;

    // 前綴 0 遮沒 (不顯示前面的 0)
    seg7_data[0] = (score >= 1000) ? thousands : 10;
    seg7_data[1] = (score >= 100)  ? hundreds  : 10;
    seg7_data[2] = (score >= 10)   ? tens      : 10;
    seg7_data[3] = units; // 個位數永遠顯示
}

/* 七段與點矩陣硬體掃描函式 (來自 Lab02) */
void Display_Output(void) {
    static uint8_t scan_cnt = 0;

    // Turn Off All Display Output
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7|
                             GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

    // Change 74HC138 Decoder Output Scan Line
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, (scan_cnt & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, (scan_cnt & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, (scan_cnt & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, (scan_cnt & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // Turn on Display Output
    if(scan_cnt < 8) { // 點矩陣 (關閉)
        // 保持全暗
    } else {           // 七段顯示器
        uint8_t current_seg = seg7_table[seg7_data[scan_cnt - 8]];
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, current_seg & 0x01 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_5, current_seg & 0x02 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, current_seg & 0x04 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, current_seg & 0x08 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, current_seg & 0x10 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, current_seg & 0x20 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, current_seg & 0x40 ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, current_seg & 0x80 ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

    scan_cnt ++;
    if(scan_cnt >= 12) scan_cnt = 0;
}

/* TIM6 中斷回呼函式 (每 1ms 觸發) */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM6) {
        Display_Output(); // 負責刷新七段顯示器
        ms_tick++;        // 遊戲計時器遞增
    }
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
  MX_SPI1_Init();
  MX_TIM6_Init();
  MX_TIM21_Init();
  /* USER CODE BEGIN 2 */

    /* 初始化螢幕 */
    ST7735_Init();
    ST7735_FillScreenFast(ST7735_BLACK);

    /* 修復1: 開機時繪製包含提示文字的 READY 畫面 */
    Draw_Ready_Screen();
    game_state = STATE_READY;

    // 啟動蜂鳴器 PWM 與 TIM6 中斷
    HAL_TIM_PWM_Start(&htim21, TIM_CHANNEL_1);
    HAL_TIM_Base_Start_IT(&htim6);

    // 播放開機音效 (非阻塞，不影響畫面與七段顯示器)
    Sound_Play(SFX_BOOT);

    uint32_t tick_last_500ms = ms_tick;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
    {
    	/* --- 非阻塞式音效推進 --- */
    	        Sound_Update();

    	        /* --- 遊戲主邏輯 --- */
    	        if (ms_tick - tick_last_500ms >= 500) {
    	            tick_last_500ms = ms_tick;

    	            if (game_state == STATE_PLAYING) {
    	                tick_500ms_count++;

    	                Update_Bullets();

    	                // 計分
    	                if (tick_500ms_count % 2 == 0) {
    	                    if (survival_score < 9999) survival_score++;
    	                }

    	                if (tick_500ms_count % 3 == 0) {
    	                    Spawn_Bullet_Wave();
    	                }

    	                if (tick_500ms_count >= 6) {
    	                    tick_500ms_count = 0;
    	                }

    	                LCD_Render_Grid();
    	                Check_Collision();

    	            } else if (game_state == STATE_GAMEOVER) {
    	                seg_blink_on = !seg_blink_on; // 切換閃爍狀態
    	            }
    	        }

    	        // 即時更新七段顯示器數值
    	        Update_Score_Display(survival_score);

    	        /* --- 按鍵控制 --- */
    	        Handle_Buttons();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLLMUL_4;
  RCC_OscInitStruct.PLL.PLLDIV = RCC_PLLDIV_2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 32-1;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 1000-1;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief TIM21 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM21_Init(void)
{

  /* USER CODE BEGIN TIM21_Init 0 */

  /* USER CODE END TIM21_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM21_Init 1 */

  /* USER CODE END TIM21_Init 1 */
  htim21.Instance = TIM21;
  htim21.Init.Prescaler = 32-1;
  htim21.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim21.Init.Period = 65535;
  htim21.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim21.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim21) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim21, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim21, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM21_Init 2 */

  /* USER CODE END TIM21_Init 2 */
  HAL_TIM_MspPostInit(&htim21);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, TFT_RST_Pin|TFT_CS_Pin|TFT_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : PC0 PC1 PC2 PC3
                           PC4 PC5 PC6 PC7
                           PC8 PC9 PC10 PC11 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : TFT_RST_Pin TFT_CS_Pin TFT_DC_Pin */
  GPIO_InitStruct.Pin = TFT_RST_Pin|TFT_CS_Pin|TFT_DC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PB3 PB4 PB6 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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

#ifdef  USE_FULL_ASSERT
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
