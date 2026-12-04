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
  *
  * v2.2 (非阻塞式旋律音效系統升級)
  * - 實作: 封裝 Sound_Play() 與 Sound_Update() 音效副程式，統一管理全遊戲旋律。
  * - 新增: 開機上行琶音音效 (SFX_BOOT)，於進入 READY 狀態時自動播放。
  * - 優化: 替換 Game Over 音效為 Super Mario 經典旋律 (SFX_GAMEOVER)，並支援 SW1 重置即時靜音。
  *
  * v2.3 (暫停介面、音效修復、渲染優化與戰機重繪)
  * - 更新: 我方戰機外型精緻化，敵方戰機升級為佔據 3 格的大型 Boss 外觀。
  * - 新增: 遊戲暫停畫面提示 (Draw_Pause_Screen)，按下 SW1 暫停時顯示 "PAUSED"。
  * - 優化: 移除戰機上下移動短音效，避免干擾旋律與碰撞音效判定。
  * - 修復: 確保玩家主動按鍵移動撞上子彈時完整觸發 Game Over 畫面與死亡旋律。
  * - 優化: 移除 Game_Reset() 多餘全黑清除以消除重置閃爍、修復解除暫停瞬間跳格，並減少七段顯示器重複除法運算。
  *
  * v3.0 (攻防系統與點矩陣彈夾實作)
  * - 新增: 8x8 點矩陣彈夾系統，每存活 7 秒累積 1 顆子彈（由下至上點亮中間四排，上限 8 顆）。
  * - 新增: 旋轉編碼器按鍵 (SW5 / PB7) 發射我方能量彈（生成於 x=1，每 0.5 秒向右推進 x+1）並播放射擊音效。
  * - 新增: 雙向子彈防穿模抵消機制（相鄰與相向子彈皆可精準互相抵消，並正確清除越出 x=0 邊界之舊子彈）。
  * - 新增: 30 秒後難度升級（存活 > 30 秒時，敵方每波固定生成 2~5 顆子彈，需善用庫存子彈抵消全滿彈幕）。
  *
  * v4.0 (大招衝擊波、旋轉編碼器正交解碼與 Boss 擊破勝利系統)
  * - 新增: PB14 / PB15 旋轉編碼器 A/B 相輸入與 TIM6 1ms 中斷正交解碼（轉動左或右達 3 格以上防誤觸發動）。
  * - 新增: 大招充能提示，子彈累積至 4 顆以上時點矩陣最外層左右兩排 (col 0、col 7) 自動閃爍。
  * - 新增: 消耗 4 顆子彈釋放橫跨 y=0~4 的藍色能量衝擊波（由 x=1 每 0.2 秒推一格至 x=6）並播放高頻能量音效。
  * - 新增: 衝擊波擊中敵機後清除全屏子彈並分三階段破壞敵機外觀，累積擊中 3 次後敵機完全消失並進入勝利狀態。
  * - 新增: 勝利結算畫面（中央顯示 "YOU WIN!!!"）、Super Mario 通關旋律 (SFX_VICTORY) 與七段顯示器分數閃爍。
  *
  * v4.1 (大招節奏平衡、全滿彈幕上限與失敗音效升級)
  * - 調整: 旋轉編碼器發動大招門檻由 3 格下調為 2 格 (ULT_TRIGGER_DETENTS = 2)，提升觸發靈敏度。
  * - 調整: 大招充能門檻與消耗子彈由 4 顆下調為 3 顆 (ULT_AMMO_COST = 3)，並將點矩陣閃爍週期微調為 500ms。
  * - 新增: 全滿彈幕防鎖死機制，存活超過 30 秒後敵方 5 顆全滿子彈最多連續出現 2 排，不會連續出現第 3 排。
  * - 優化: 將 Game Over 音效替換為經典 Super Mario Bros.「馬力歐死掉 (Player Down)」旋律並調高八度以適配無源蜂鳴器。
  *
  * v4.2 (指撥開關金手指連發大招系統)
  * - 新增: PB12 / PB11 / PB10 三位指撥開關輸入與非阻塞式去彈跳狀態機。
  * - 新增: 遊戲進行中依指定順序 (1 → 2 → 3) 依序上撥指撥開關後，立即自動連續發射 3 發大招衝擊波（免消耗子彈）。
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
    STATE_GAMEOVER,  // 被擊中結束
    STATE_VICTORY    // 擊毀敵機勝利
} GameState;

/* --- 大招與旋轉編碼器參數定義 --- */
#define ENC_STEPS_PER_DETENT  4    // 正交編碼器每轉一格的狀態變化數（標準 EC11 為 4）
#define ULT_TRIGGER_DETENTS   2    // 需同方向轉動 2 格以上才發動大招（防止誤觸）
#define ULT_AMMO_COST         3    // 發動大招固定消耗 3 顆子彈
#define ULT_STEP_MS           200  // 衝擊波每 0.2 秒向右推進一格
#define ULT_LED_BLINK_MS      500  // 點矩陣左右兩排大招就緒閃爍週期
#define ULT_ENC_TIMEOUT_MS    1000 // 超過 1 秒未繼續轉動則重置累計格數
#define ENEMY_MAX_HITS        3    // 敵機承受 3 次大招後完全擊毀

/* --- 金手指指撥開關 (SW4: 1=PB12, 2=PB11, 3=PB10，上撥為 HIGH) --- */
#define DIP_SW_PORT           GPIOB
#define DIP_SW1_PIN           GPIO_PIN_12 // 指撥開關 1 -> PB12
#define DIP_SW2_PIN           GPIO_PIN_11 // 指撥開關 2 -> PB11
#define DIP_SW3_PIN           GPIO_PIN_10 // 指撥開關 3 -> PB10
#define DIP_SAMPLE_MS         10          // 每 10ms 取樣一次指撥開關電位
#define DIP_DEBOUNCE_SAMPLES  3           // 連續 3 次相同 (30ms) 視為穩定狀態
#define CHEAT_ULT_BURST_COUNT 3           // 金手指觸發自動連發 3 發大招
#define CHEAT_ULT_INTERVAL_MS 200         // 連發大招之間的短暫間隔 (ms)

typedef enum {
    CHEAT_WAIT_ALL_OFF = 0, // 等待 1~3 全部下撥歸零（初始非全關、順序錯誤或已觸發後鎖定）
    CHEAT_ARMED,            // 全部下撥 (000)，等待上撥 1
    CHEAT_STEP1,            // 已上撥 1 (001)，等待上撥 2
    CHEAT_STEP2             // 已上撥 1 → 2 (011)，等待上撥 3
} CheatDipState;

/* --- 全域變數 --- */
volatile GameState game_state = STATE_READY;

uint8_t bullet_grid[7][5] = {0}; // 7x5 網格：0=無子彈, 1=敵方子彈, 2=我方子彈
uint8_t player_y = 2;            // 我方戰機初始在 (0, 2)

uint16_t survival_score = 0;     // 存活時間（秒）
uint8_t ammo_count = 0;          // 彈夾子彈數量 (0 ~ 8 顆)
uint8_t ammo_charge_sec = 0;     // 彈藥充能計秒器 (滿 7 秒 +1 顆)
uint8_t consecutive_full_waves = 0; // 連續生成 5 顆全滿敵方子彈的排數（上限 2 排）
bool seg_blink_on = true;        // Game Over / Victory 七段顯示器閃爍開關

/* 大招與敵機破損狀態變數 */
bool ult_active = false;          // 藍色衝擊波是否正在推進中
uint8_t ult_x = 1;                // 衝擊波當前 X 座標 (1 ~ 5)
uint32_t ult_last_step_ms = 0;    // 衝擊波上次移動的時間基準
uint8_t enemy_damage = 0;         // 敵機受損次數 (0=完好, 1=輕損, 2=重損, 3=擊毀)
bool ult_led_blink_on = false;    // 點矩陣最外層左右兩排閃爍狀態
uint32_t ult_led_last_blink_ms = 0;

/* 金手指指撥開關與連發大招狀態變數 */
CheatDipState cheat_dip_state = CHEAT_WAIT_ALL_OFF;
uint8_t  dip_sample_prev = 0;
uint8_t  dip_stable_mask = 0;
uint8_t  dip_stable_cnt = 0;
uint32_t dip_last_sample_ms = 0;
uint8_t  cheat_ult_remaining = 0; // 金手指尚未發射的連發大招剩餘發數
uint32_t cheat_ult_next_ms = 0;   // 下一發金手指大招發射基準時間

/* 旋轉編碼器正交解碼變數 (PB14 / PB15) */
static uint8_t enc_prev_state = 0x03;
static int8_t  enc_quad_accum = 0;
volatile int8_t enc_detent_delta = 0; // TIM6 ISR 寫入、主迴圈讀取並清零
int16_t  ult_enc_detents = 0;         // 主迴圈累計有效轉動格數（正負代表左右方向）
uint32_t ult_enc_last_move_ms = 0;    // 上次偵測到編碼器轉動的時間

/* Timer 中斷產生的時間旗標 */
volatile uint8_t tick_500ms_count = 0; // 計算 1.0s (2次) 與 1.5s (3次)
volatile uint32_t ms_tick = 0;         // 供遊戲計時用的 1ms 計數器
uint32_t tick_last_500ms = 0;          // 500ms 節拍基準時間

/* 定義顏色 */
#define COLOR_DARK_GRAY   ST7735_COLOR565(64, 64, 64)
#define COLOR_PLAYER_CYAN 0x057F
#define COLOR_DARK_RED    ST7735_COLOR565(135, 16, 16)
#define COLOR_ORANGE      ST7735_COLOR565(255, 128, 0)

/* --- 七段顯示器與點矩陣相關變數 --- */
const uint8_t seg7_table[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x00 }; // 0~9, 全暗(10)
uint8_t seg7_data[4] = { 10, 10, 10, 0 }; // 存放要顯示的四個數字 (預設顯示 0)
uint8_t dot_matrix_data[8] = { 0 };       // 8x8 點矩陣顯示緩衝區 (彈夾顯示)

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
#define NOTE_D5   587
#define NOTE_DS5  622  // Eb5
#define NOTE_E5   659
#define NOTE_F5   698
#define NOTE_G5   784
#define NOTE_GS5  831  // Ab5
#define NOTE_AS5  932  // Bb5
#define NOTE_B5   988
#define NOTE_C6   1047
#define NOTE_CS6  1109 // Db6
#define NOTE_D6   1175
#define NOTE_DS6  1245 // Eb6
#define NOTE_E6   1319
#define NOTE_F6   1397
#define NOTE_G6   1568
#define NOTE_GS6  1661 // Ab6
#define NOTE_AS6  1865 // Bb6
#define NOTE_C7   2093
#define NOTE_E7   2637
#define NOTE_G7   3136

/* --- 音效系統結構與編號 --- */
typedef struct {
    uint16_t freq;      // 頻率 (Hz)，0 代表休止符
    uint16_t duration;  // 持續時間 (ms)
} Note_t;

typedef enum {
    SFX_NONE = 0,
    SFX_BOOT,       // 開機音效
    SFX_SHOOT,      // 我方發射子彈音效
    SFX_ULTIMATE,   // 大招高頻衝擊波音效
    SFX_GAMEOVER,   // Super Mario Game Over 音效
    SFX_VICTORY     // Super Mario 通關勝利音效
} SoundID_t;

/* 1. 開機音效：8-bit 街機上行琶音 (總長約 450ms) */
static const Note_t MELODY_BOOT[] = {
    {NOTE_C5, 80}, {NOTE_REST, 15},
    {NOTE_E5, 80}, {NOTE_REST, 15},
    {NOTE_G5, 80}, {NOTE_REST, 15},
    {NOTE_C6, 180}
};

/* 2. 我方發射子彈音效：短促雷射雙音 (總長 70ms，不干擾其他操作) */
static const Note_t MELODY_SHOOT[] = {
    {NOTE_E6, 30},
    {NOTE_G5, 40}
};

/* 3. 大招衝擊波音效：高頻能量蓄力與釋放掃頻 (1568Hz ~ 3136Hz，總長約 580ms) */
static const Note_t MELODY_ULTIMATE[] = {
    {NOTE_G6,  35}, {NOTE_C7,  35}, {NOTE_E7,  40}, {NOTE_G7,  50},
    {NOTE_E7,  35}, {NOTE_G7,  50}, {NOTE_E7,  35}, {NOTE_G7,  60},
    {NOTE_C7,  40}, {NOTE_E7,  40}, {NOTE_G7, 160}
};

/* 4. Game Over 音效：還原 Super Mario Bros. 經典死亡/失敗旋律 (Player Down，總長約 2.5s) */
static const Note_t MELODY_GAMEOVER[] = {
    // 撞擊瞬間短促上滑音 + 戲劇性停頓
    {NOTE_C6,   40}, {NOTE_CS6,  40}, {NOTE_D6,   55}, {NOTE_REST, 280},
    // 開頭「登-登！（停）登-」(4 個八分音符 = 580ms)
    {NOTE_B5,  115}, {NOTE_REST, 30},
    {NOTE_F6,  115}, {NOTE_REST, 175},
    {NOTE_F6,  115}, {NOTE_REST, 30},
    // 經典三連音下行「登-登-登-」(3 連音 = 585ms)
    {NOTE_F6,  165}, {NOTE_REST, 30},
    {NOTE_E6,  165}, {NOTE_REST, 30},
    {NOTE_D6,  165}, {NOTE_REST, 30},
    // 結尾落底「登-登！（停）登-登！」
    {NOTE_C6,  115}, {NOTE_REST, 30},
    {NOTE_E5,  115}, {NOTE_REST, 175},
    {NOTE_E5,  115}, {NOTE_REST, 30},
    {NOTE_C5,  320}
};

/* 5. Victory 音效：還原 Super Mario Bros. Stage Clear 經典通關旋律 (總長約 4.3s) */
static const Note_t MELODY_VICTORY[] = {
    // 第一句 (C 大調上行琶音)
    {NOTE_G4,  100}, {NOTE_C5,  100}, {NOTE_E5,  100},
    {NOTE_G5,  100}, {NOTE_C6,  100}, {NOTE_E6,  100},
    {NOTE_G6,  300}, {NOTE_REST, 30}, {NOTE_E6,  270}, {NOTE_REST, 30},
    // 第二句 (Ab 大調上行琶音)
    {NOTE_GS4, 100}, {NOTE_C5,  100}, {NOTE_DS5, 100},
    {NOTE_GS5, 100}, {NOTE_C6,  100}, {NOTE_DS6, 100},
    {NOTE_GS6, 300}, {NOTE_REST, 30}, {NOTE_DS6, 270}, {NOTE_REST, 30},
    // 第三句 (Bb 大調上行琶音 -> C7 終止)
    {NOTE_AS4, 100}, {NOTE_D5,  100}, {NOTE_F5,  100},
    {NOTE_AS5, 100}, {NOTE_D6,  100}, {NOTE_F6,  100},
    {NOTE_AS6, 300}, {NOTE_REST, 30},
    {NOTE_AS6,  90}, {NOTE_REST, 20},
    {NOTE_AS6,  90}, {NOTE_REST, 20},
    {NOTE_AS6,  90}, {NOTE_REST, 20},
    {NOTE_C7,  650}
};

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
void Update_Score_Display(uint16_t score);
void Update_Ammo_Matrix(uint8_t ammo);
void Buzzer_Play(uint32_t freq);
void Sound_Play(SoundID_t sfx_id);
void Sound_Update(void);
void Encoder_Init(void);
void Handle_Rotary_Encoder(void);
void Launch_Ultimate(bool consume_ammo);
void Trigger_Ultimate(void);
void Update_Ultimate(void);
void Cheat_DIP_Init(void);
void Handle_Cheat_DIP(void);
void LCD_Draw_Shockwave(uint8_t gx);
void LCD_Draw_Enemy_Area(void);
void Draw_Victory_Screen(void);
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

/* --- 點矩陣彈夾更新函式 (中間四排顯示彈藥，最外層左右兩排作為大招充能閃爍提示) --- */
void Update_Ammo_Matrix(uint8_t ammo) {
    if (ammo > 8) ammo = 8;

    uint8_t ammo_pattern = 0x00;
    switch (ammo) {
        case 0: ammo_pattern = 0x00; break;
        case 1: ammo_pattern = 0x80; break;
        case 2: ammo_pattern = 0xC0; break;
        case 3: ammo_pattern = 0xE0; break;
        case 4: ammo_pattern = 0xF0; break;
        case 5: ammo_pattern = 0xF8; break;
        case 6: ammo_pattern = 0xFC; break;
        case 7: ammo_pattern = 0xFE; break;
        case 8: ammo_pattern = 0xFF; break;
    }

    // 中間四排 (col=2~5) 顯示彈藥數量
    for (uint8_t col = 2; col < 6; col++) {
        dot_matrix_data[col] = ammo_pattern;
    }

    // 保留 col=1 與 col=6 作為暗格分隔，避免與中間彈夾混在一起
    dot_matrix_data[1] = 0x00;
    dot_matrix_data[6] = 0x00;

    // 最外層左右兩排 (col=7 為最左排、col=0 為最右排)：子彈 >= 3 顆且未在釋放大招時閃爍提示
    uint8_t side_pattern = 0x00;
    if (game_state == STATE_PLAYING && ammo >= ULT_AMMO_COST && !ult_active && cheat_ult_remaining == 0 && ult_led_blink_on) {
        side_pattern = 0xFF;
    }
    dot_matrix_data[0] = side_pattern;
    dot_matrix_data[7] = side_pattern;
}

/* --- 繪圖函式實作 --- */

/* 繪製我方戰機（機頭朝右）- v2.3 精緻化造型 */
void LCD_Draw_Player(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (CELL_H / 2);

    // 1. 上下機翼（白色，靠近左側）
    ST7735_FillRectangleFast(px + 8, py + 2, 5, CELL_H - 4, ST7735_WHITE);
    ST7735_FillRectangleFast(px, mid_y - 5, 3, 10, ST7735_WHITE);
    // 2. 主機身（青藍色，橫向）
    ST7735_FillRectangleFast(px + 2, mid_y - 3, CELL_W - 4, 6, COLOR_PLAYER_CYAN);
    // 3. 機頭尖端（白色）
    ST7735_FillRectangleFast(px + CELL_W - 4, mid_y - 1, 4, 2, ST7735_WHITE);
}

/* 繪製敵方戰機（起點 6, 1，機頭朝左，佔據 3 格）- 依 enemy_damage 呈現 0~2 階破損造型，3 階完全消失 */
void LCD_Draw_Enemy(uint8_t gx, uint8_t gy) {
    if (enemy_damage >= ENEMY_MAX_HITS) {
        return; // 被大招擊中 3 次後完全消失
    }

    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t mid_y = py + (3 * CELL_H / 2); // 取 3 格的中間點

    if (enemy_damage == 0) {
        // === 階段 0：完好無損的大型 Boss 造型 ===
        // 1. 敵機厚重機翼（紅色）
        ST7735_FillRectangleFast(px + 8, py + 11, 15, 2 * CELL_H + 4, ST7735_RED);
        // 2. 朝左雙炮管（紅色）
        ST7735_FillRectangleFast(px,     py + CELL_H,         9, 6, ST7735_RED);
        ST7735_FillRectangleFast(px,     py + 2 * CELL_H - 5, 9, 6, ST7735_RED);
        ST7735_FillRectangleFast(px + 2, py + CELL_H - 9,     9, 4, ST7735_RED);
        ST7735_FillRectangleFast(px + 2, py + 2 * CELL_H + 5, 9, 4, ST7735_RED);
        // 3. 中央能量核心（亮黃色）
        ST7735_FillRectangleFast(px + 13, mid_y - 9, 10, 18, ST7735_YELLOW);
    } else if (enemy_damage == 1) {
        // === 階段 1：輕度破損（上方外砲斷裂、上翼出現爆裂缺口與焦痕） ===
        // 1. 機翼主體（上方缺損一角）
        ST7735_FillRectangleFast(px + 11, py + 14, 12, 12, ST7735_RED);
        ST7735_FillRectangleFast(px + 8,  py + 26, 15, CELL_H + 15, ST7735_RED);
        // 2. 剩餘砲管（上外砲已炸毀，上主砲縮短破損）
        ST7735_FillRectangleFast(px + 3, py + CELL_H + 1,     6, 5, COLOR_DARK_RED);
        ST7735_FillRectangleFast(px,     py + 2 * CELL_H - 5, 9, 6, ST7735_RED);
        ST7735_FillRectangleFast(px + 2, py + 2 * CELL_H + 5, 9, 4, ST7735_RED);
        // 3. 中央能量核心（出現裂痕與橘色火花）
        ST7735_FillRectangleFast(px + 13, mid_y - 9, 10, 18, ST7735_YELLOW);
        ST7735_FillRectangleFast(px + 14, mid_y - 5, 5,  3,  ST7735_BLACK);
        ST7735_FillRectangleFast(px + 16, mid_y - 2, 4,  2,  COLOR_ORANGE);
        // 4. 裝甲破洞與焦黑彈痕
        ST7735_FillRectangleFast(px + 9,  py + 31, 4, 5, ST7735_BLACK);
        ST7735_FillRectangleFast(px + 10, py + 53, 5, 3, COLOR_ORANGE);
    } else {
        // === 階段 2：重度破損（僅剩殘骸裝甲、單側斷砲與外露不穩定核心） ===
        // 1. 殘破機體裝甲（暗紅與鮮紅殘塊）
        ST7735_FillRectangleFast(px + 11, py + 22, 11, 16, COLOR_DARK_RED);
        ST7735_FillRectangleFast(px + 9,  py + 38, 13, 19, ST7735_RED);
        ST7735_FillRectangleFast(px + 13, py + 57, 9,  9,  COLOR_DARK_RED);
        // 2. 僅存一截焦黑斷裂砲管
        ST7735_FillRectangleFast(px + 4, py + 2 * CELL_H - 4, 5, 4, COLOR_DARK_RED);
        // 3. 嚴重破裂的能量核心（半毀橘紅閃爍感）
        ST7735_FillRectangleFast(px + 14, mid_y - 7, 8, 13, COLOR_ORANGE);
        ST7735_FillRectangleFast(px + 16, mid_y - 3, 5, 6,  ST7735_YELLOW);
        // 4. 多處大面積焦黑破口與火花
        ST7735_FillRectangleFast(px + 10, py + 41, 5, 4, ST7735_BLACK);
        ST7735_FillRectangleFast(px + 15, mid_y + 2, 5, 3, ST7735_BLACK);
        ST7735_FillRectangleFast(px + 12, py + 25, 3, 3, COLOR_ORANGE);
    }
}

/* 繪製橫跨 y=0~4 的藍色能量衝擊波（大招特效） */
void LCD_Draw_Shockwave(uint8_t gx) {
    uint16_t px = GET_PX(gx);

    // 外層深藍能量場 -> 中層青藍電漿波 -> 前緣亮白高能核心
    ST7735_FillRectangleFast(px + 2,  0, CELL_W - 4,  LCD_H, ST7735_BLUE);
    ST7735_FillRectangleFast(px + 6,  0, CELL_W - 10, LCD_H, COLOR_PLAYER_CYAN);
    ST7735_FillRectangleFast(px + 11, 0, 5,           LCD_H, ST7735_WHITE);
}

/* 繪製敵方子彈（紅外框 + 黃內核） */
void LCD_Draw_Enemy_Bullet(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t cx = px + (CELL_W / 2);
    uint16_t cy = py + (CELL_H / 2);

    ST7735_FillRectangleFast(cx - 4, cy - 4, 8, 8, ST7735_RED);
    ST7735_FillRectangleFast(cx - 2, cy - 2, 4, 4, ST7735_YELLOW);
}

/* 繪製我方子彈（青藍外框 + 亮白內核橫向雷射彈） */
void LCD_Draw_Player_Bullet(uint8_t gx, uint8_t gy) {
    uint16_t px = GET_PX(gx);
    uint16_t py = GET_PY(gy);
    uint16_t cx = px + (CELL_W / 2);
    uint16_t cy = py + (CELL_H / 2);

    ST7735_FillRectangleFast(cx - 6, cy - 3, 12, 6, COLOR_PLAYER_CYAN);
    ST7735_FillRectangleFast(cx - 4, cy - 1, 8, 2, ST7735_WHITE);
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

/* 繪製完整棋盤格背景 */
void LCD_Draw_Checkerboard(void) {
    for (uint8_t x = 0; x < 7; x++) {
        for (uint8_t y = 0; y < 5; y++) {
            LCD_Draw_Cell_Background(x, y);
        }
    }
}

/* 重繪敵機所在區域 (x=6, y=1~3) 的棋盤格背景與當前破損外觀 */
void LCD_Draw_Enemy_Area(void) {
    for (uint8_t y = 1; y <= 3; y++) {
        LCD_Draw_Cell_Background(6, y);
    }
    LCD_Draw_Enemy(6, 1);
}

/* --- 遊戲畫面狀態提示 --- */
void Draw_Ready_Screen(void) {
    enemy_damage = 0;
    LCD_Draw_Checkerboard();
    LCD_Draw_Player(0, 2);
    LCD_Draw_Enemy(6, 1);
    ST7735_WriteString(17, 59, "PRESS SW1 TO START", Font_7x10, ST7735_WHITE, ST7735_BLACK);
}

void Draw_Pause_Screen(void) {
    ST7735_WriteString(47, 55, "PAUSED", Font_11x18, ST7735_WHITE, ST7735_BLACK);
}

void Draw_GameOver_Screen(void) {
    ST7735_WriteString(31, 55, "GAME OVER", Font_11x18, ST7735_RED, ST7735_BLACK);
}

void Draw_Victory_Screen(void) {
    // "YOU WIN!!!" 共 10 字元 * 11px = 110px，置中 x = (160 - 110) / 2 = 25, y = 55
    ST7735_WriteString(25, 55, "YOU WIN!!!", Font_11x18, ST7735_YELLOW, ST7735_BLACK);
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
    ammo_count = 0;
    ammo_charge_sec = 0;
    consecutive_full_waves = 0;
    enemy_damage = 0;
    ult_active = false;
    ult_x = 1;
    ult_led_blink_on = false;
    ult_enc_detents = 0;
    cheat_ult_remaining = 0;
    tick_500ms_count = 0;
    seg_blink_on = true;

    __disable_irq();
    enc_detent_delta = 0;
    enc_quad_accum = 0;
    __enable_irq();

    tick_last_500ms = ms_tick;
    ult_last_step_ms = ms_tick;
    ult_led_last_blink_ms = ms_tick;
    ult_enc_last_move_ms = ms_tick;
    cheat_ult_next_ms = ms_tick;
    Cheat_DIP_Init();

    Update_Score_Display(survival_score);
    Update_Ammo_Matrix(ammo_count);

    // 直接重繪棋盤格覆蓋全螢幕，避免先塗黑造成的畫面閃爍
    LCD_Draw_Checkerboard();
    LCD_Draw_Player(0, player_y);
    LCD_Draw_Enemy(6, 1);
}

/* 生成一波新子彈（依 survival_score 動態調整數量，且 5 顆全滿彈幕最多連續 2 排） */
void Spawn_Bullet_Wave(void) {
    uint8_t count;

    if (survival_score > 30) {
        if (consecutive_full_waves >= 2) {
            // 已連續生成 2 排 5 顆子彈，本波限制為 2~4 顆，避免出現連續第 3 排
            count = (rand() % 3) + 2; // 產生 2~4 顆
        } else {
            count = (rand() % 4) + 2; // 產生 2~5 顆
        }
    } else {
        count = (rand() % 3) + 2;     // 產生 2~4 顆
    }

    if (count == 5) {
        consecutive_full_waves++;
    } else {
        consecutive_full_waves = 0;
    }

    uint8_t spawned = 0;
    while (spawned < count) {
        uint8_t rand_y = rand() % 5;
        // 從 x=5 出現；若該格剛好有我方子彈 (2)，直接抵消並消耗該次生成額度
        if (bullet_grid[5][rand_y] == 0) {
            bullet_grid[5][rand_y] = 1;
            spawned++;
        } else if (bullet_grid[5][rand_y] == 2) {
            bullet_grid[5][rand_y] = 0;
            spawned++;
        }
    }
}

/* 雙方子彈推進與碰撞抵消（兩階段更新，徹底防止相向子彈擦身穿模） */
void Update_Bullets(void) {
    /* 第一階段：先推進我方子彈（向右 x+1，由右往左掃描 x=5 到 x=1） */
    for (int x = 5; x >= 1; x--) {
        for (int y = 0; y < 5; y++) {
            if (bullet_grid[x][y] == 2) {
                bullet_grid[x][y] = 0;
                if (x < 5) {
                    if (bullet_grid[x + 1][y] == 1) {
                        // 撞上前方敵方子彈，互相抵消！
                        bullet_grid[x + 1][y] = 0;
                    } else {
                        bullet_grid[x + 1][y] = 2;
                    }
                }
                // 若 x == 5 繼續向右飛行則飛出戰場（或擊中敵機消失）
            }
        }
    }

    /* 第二階段：再推進敵方子彈（向左 x-1，由左往右掃描 x=0 到 x=5） */
        for (int x = 0; x <= 5; x++) {
            for (int y = 0; y < 5; y++) {
                if (bullet_grid[x][y] == 1) {
                    bullet_grid[x][y] = 0; // 先清除原本這格的子彈

                    if (x > 0) {
                        if (bullet_grid[x - 1][y] == 2) {
                            // 撞上剛剛飛過來的我方子彈，互相抵消！
                            bullet_grid[x - 1][y] = 0;
                        } else {
                            bullet_grid[x - 1][y] = 1;
                        }
                    }
                    // 若 x == 0，代表子彈已經飛過戰機最左排，直接清除消失（不寫入 x-1）
                }
            }
        }
}

/* 蜂鳴器控制函式 */
void Buzzer_Play(uint32_t freq) {
    if (freq == 0) {
        __HAL_TIM_SET_COMPARE(&htim21, TIM_CHANNEL_1, 0); // 關閉 PWM
    } else {
        // 時脈為 32MHz，PSC 為 31，計數頻率為 1MHz (1000000)
        uint32_t arr_val = (1000000 / freq) - 1;
        __HAL_TIM_SET_AUTORELOAD(&htim21, arr_val);                     // 設定音調
        if (__HAL_TIM_GET_COUNTER(&htim21) > arr_val) {
            __HAL_TIM_SET_COUNTER(&htim21, 0); // 避免由低頻切高頻時 CNT 溢位延遲
        }
        __HAL_TIM_SET_COMPARE(&htim21, TIM_CHANNEL_1, (arr_val + 1) / 2); // 50% 音量
    }
}

/* 啟動指定音效副程式 */
void Sound_Play(SoundID_t sfx_id) {
    switch (sfx_id) {
        case SFX_BOOT:
            current_melody = MELODY_BOOT;
            melody_len = sizeof(MELODY_BOOT) / sizeof(Note_t);
            break;
        case SFX_SHOOT:
            current_melody = MELODY_SHOOT;
            melody_len = sizeof(MELODY_SHOOT) / sizeof(Note_t);
            break;
        case SFX_ULTIMATE:
            current_melody = MELODY_ULTIMATE;
            melody_len = sizeof(MELODY_ULTIMATE) / sizeof(Note_t);
            break;
        case SFX_GAMEOVER:
            current_melody = MELODY_GAMEOVER;
            melody_len = sizeof(MELODY_GAMEOVER) / sizeof(Note_t);
            break;
        case SFX_VICTORY:
            current_melody = MELODY_VICTORY;
            melody_len = sizeof(MELODY_VICTORY) / sizeof(Note_t);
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

/* 非阻塞式音效推進副程式 (放於主迴圈) */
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
        ult_active = false;
        cheat_ult_remaining = 0;
        ult_led_blink_on = false;
        seg_blink_on = true;
        Update_Score_Display(survival_score);
        Update_Ammo_Matrix(ammo_count);
        Draw_GameOver_Screen();    // 顯示遊戲結束文字
        Sound_Play(SFX_GAMEOVER);  // 播放 Game Over 旋律
    }
}

/* 網格畫面更新 (結合底層驅動) */
void LCD_Render_Grid(void) {
    for (uint8_t x = 0; x < 6; x++) { // 不重畫敵機所在的 x=6
        if (ult_active && x == ult_x) {
            // 衝擊波所在的整排：清除該排子彈並重繪背景邊緣 + 衝擊波
            for (uint8_t y = 0; y < 5; y++) {
                bullet_grid[x][y] = 0;
                LCD_Draw_Cell_Background(x, y);
            }
            LCD_Draw_Shockwave(x);
            continue;
        }

        for (uint8_t y = 0; y < 5; y++) {

            // 清空該格時，畫回原本的棋盤格底色
            LCD_Draw_Cell_Background(x, y);

            // 畫子彈
            if (bullet_grid[x][y] == 1) {
                LCD_Draw_Enemy_Bullet(x, y);
            } else if (bullet_grid[x][y] == 2) {
                LCD_Draw_Player_Bullet(x, y);
            }

            // 畫玩家 (若在此格)
            if (x == 0 && y == player_y) {
                LCD_Draw_Player(0, player_y);
            }
        }
    }
}

/* --- 旋轉編碼器正交解碼與大招控制 --- */

/* 初始化旋轉編碼器目前 A/B 相電位 (PB14 / PB15) */
void Encoder_Init(void) {
    uint8_t a = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_SET) ? 1 : 0;
    uint8_t b = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15) == GPIO_PIN_SET) ? 1 : 0;
    enc_prev_state = (a << 1) | b;
    enc_quad_accum = 0;
    enc_detent_delta = 0;
}

/* 於 TIM6 1ms 中斷內執行格雷碼狀態機解碼，天然抑制機械彈跳 */
static void Encoder_Read_ISR(void) {
    static const int8_t enc_table[16] = {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0
    };

    uint8_t a = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_SET) ? 1 : 0;
    uint8_t b = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15) == GPIO_PIN_SET) ? 1 : 0;
    uint8_t curr_state = (a << 1) | b;
    uint8_t idx = (enc_prev_state << 2) | curr_state;
    int8_t step = enc_table[idx];
    enc_prev_state = curr_state;

    if (step != 0) {
        enc_quad_accum += step;
        if (enc_quad_accum >= ENC_STEPS_PER_DETENT) {
            enc_quad_accum -= ENC_STEPS_PER_DETENT;
            if (enc_detent_delta < 120) enc_detent_delta++;
        } else if (enc_quad_accum <= -ENC_STEPS_PER_DETENT) {
            enc_quad_accum += ENC_STEPS_PER_DETENT;
            if (enc_detent_delta > -120) enc_detent_delta--;
        }
    }
}

/* 實際發射大招衝擊波：可選擇是否消耗子彈（一般操作扣 3 顆、金手指免消耗） */
void Launch_Ultimate(bool consume_ammo) {
    if (ult_active) return;
    if (consume_ammo) {
        if (ammo_count < ULT_AMMO_COST) return;
        ammo_count -= ULT_AMMO_COST;
    }

    ult_active = true;
    ult_x = 1;
    ult_last_step_ms = ms_tick;
    ult_led_blink_on = false;
    ult_enc_detents = 0;

    Update_Ammo_Matrix(ammo_count);
    Sound_Play(SFX_ULTIMATE);

    // 清除 x=1 整排子彈並立即繪製衝擊波
    for (uint8_t y = 0; y < 5; y++) {
        bullet_grid[1][y] = 0;
        LCD_Draw_Cell_Background(1, y);
    }
    LCD_Draw_Shockwave(1);
}

/* 觸發大招：固定扣除 3 顆子彈、播放高頻音效並於 x=1 生成藍色衝擊波 */
void Trigger_Ultimate(void) {
    Launch_Ultimate(true);
}

/* 讀取三位指撥開關原始電位 (bit0=SW1/PB12, bit1=SW2/PB11, bit2=SW3/PB10，上撥為 1) */
static uint8_t DIP_Read_Raw_Mask(void) {
    uint8_t mask = 0;
    if (HAL_GPIO_ReadPin(DIP_SW_PORT, DIP_SW1_PIN) == GPIO_PIN_SET) mask |= 0x01;
    if (HAL_GPIO_ReadPin(DIP_SW_PORT, DIP_SW2_PIN) == GPIO_PIN_SET) mask |= 0x02;
    if (HAL_GPIO_ReadPin(DIP_SW_PORT, DIP_SW3_PIN) == GPIO_PIN_SET) mask |= 0x04;
    return mask;
}

/* 初始化金手指指撥開關狀態：僅當全部下撥 (000) 時才進入待機就緒，避免開機或重開誤觸 */
void Cheat_DIP_Init(void) {
    uint8_t raw_mask = DIP_Read_Raw_Mask();
    dip_sample_prev = raw_mask;
    dip_stable_mask = raw_mask;
    dip_stable_cnt = DIP_DEBOUNCE_SAMPLES;
    dip_last_sample_ms = ms_tick;
    cheat_dip_state = (raw_mask == 0x00) ? CHEAT_ARMED : CHEAT_WAIT_ALL_OFF;
}

/* 非阻塞式指撥開關金手指偵測：遊戲中依序上撥 1 → 2 → 3 (000→001→011→111) 自動連發 3 發大招 */
void Handle_Cheat_DIP(void) {
    if (ms_tick - dip_last_sample_ms < DIP_SAMPLE_MS) {
        return;
    }
    dip_last_sample_ms = ms_tick;

    uint8_t raw_mask = DIP_Read_Raw_Mask();
    if (raw_mask == dip_sample_prev) {
        if (dip_stable_cnt < DIP_DEBOUNCE_SAMPLES) {
            dip_stable_cnt++;
        }
        if (dip_stable_cnt >= DIP_DEBOUNCE_SAMPLES) {
            dip_stable_mask = raw_mask;
        }
    } else {
        dip_sample_prev = raw_mask;
        dip_stable_cnt = 1;
        return;
    }

    // 非遊戲進行中不觸發金手指，並依目前開關位置同步待歸零狀態
    if (game_state != STATE_PLAYING) {
        cheat_dip_state = (dip_stable_mask == 0x00) ? CHEAT_ARMED : CHEAT_WAIT_ALL_OFF;
        return;
    }

    switch (cheat_dip_state) {
        case CHEAT_WAIT_ALL_OFF:
            if (dip_stable_mask == 0x00) {
                cheat_dip_state = CHEAT_ARMED;
            }
            break;

        case CHEAT_ARMED:
            if (dip_stable_mask == 0x01) {
                cheat_dip_state = CHEAT_STEP1;
            } else if (dip_stable_mask != 0x00) {
                cheat_dip_state = CHEAT_WAIT_ALL_OFF;
            }
            break;

        case CHEAT_STEP1:
            if (dip_stable_mask == 0x03) {
                cheat_dip_state = CHEAT_STEP2;
            } else if (dip_stable_mask == 0x00) {
                cheat_dip_state = CHEAT_ARMED;
            } else if (dip_stable_mask != 0x01) {
                cheat_dip_state = CHEAT_WAIT_ALL_OFF;
            }
            break;

        case CHEAT_STEP2:
            if (dip_stable_mask == 0x07) {
                // 完成 1 → 2 → 3 上撥順序：立即連發 3 發大招（須全部下撥歸零才可再次觸發）
                cheat_dip_state = CHEAT_WAIT_ALL_OFF;
                if (!ult_active) {
                    cheat_ult_remaining = CHEAT_ULT_BURST_COUNT - 1;
                    Launch_Ultimate(false);
                } else {
                    cheat_ult_remaining = CHEAT_ULT_BURST_COUNT;
                }
            } else if (dip_stable_mask == 0x00) {
                cheat_dip_state = CHEAT_ARMED;
            } else if (dip_stable_mask != 0x03) {
                cheat_dip_state = CHEAT_WAIT_ALL_OFF;
            }
            break;
    }
}

/* 主迴圈輪詢編碼器累積格數：左或右轉達 2 格以上即發動大招 */
void Handle_Rotary_Encoder(void) {
    __disable_irq();
    int8_t delta = enc_detent_delta;
    enc_detent_delta = 0;
    __enable_irq();

    // 僅在遊戲進行中、子彈 >= 3 且無大招飛行/金手指連發時累計旋轉格數
    if (game_state != STATE_PLAYING || ammo_count < ULT_AMMO_COST || ult_active || cheat_ult_remaining > 0) {
        ult_enc_detents = 0;
        return;
    }

    if (delta != 0) {
        ult_enc_detents += delta;
        ult_enc_last_move_ms = ms_tick;

        if (ult_enc_detents >= ULT_TRIGGER_DETENTS || ult_enc_detents <= -ULT_TRIGGER_DETENTS) {
            ult_enc_detents = 0;
            Trigger_Ultimate();
        }
    } else if (ult_enc_detents != 0 && (ms_tick - ult_enc_last_move_ms >= ULT_ENC_TIMEOUT_MS)) {
        // 超過 1 秒未繼續轉動則歸零，防止零星誤觸長期累積
        ult_enc_detents = 0;
    }
}

/* 推進藍色衝擊波 (每 0.2 秒一格，擊中 x=6 敵機後清彈、破壞敵機並判定勝利；支援金手指自動連發) */
void Update_Ultimate(void) {
    if (game_state != STATE_PLAYING) return;

    if (!ult_active) {
        if (cheat_ult_remaining > 0 && (ms_tick - cheat_ult_next_ms >= CHEAT_ULT_INTERVAL_MS)) {
            cheat_ult_remaining--;
            Launch_Ultimate(false);
        }
        return;
    }

    if (ms_tick - ult_last_step_ms >= ULT_STEP_MS) {
        ult_last_step_ms = ms_tick;

        // 恢復衝擊波離開的該排棋盤格背景（以及可能殘留的子彈）
        for (uint8_t y = 0; y < 5; y++) {
            LCD_Draw_Cell_Background(ult_x, y);
            if (bullet_grid[ult_x][y] == 1) {
                LCD_Draw_Enemy_Bullet(ult_x, y);
            } else if (bullet_grid[ult_x][y] == 2) {
                LCD_Draw_Player_Bullet(ult_x, y);
            }
        }

        ult_x++;

        if (ult_x < 6) {
            // 推進至下一格 (x = 2 ~ 5)，順勢清除該排子彈並繪製衝擊波
            for (uint8_t y = 0; y < 5; y++) {
                bullet_grid[ult_x][y] = 0;
                LCD_Draw_Cell_Background(ult_x, y);
            }
            LCD_Draw_Shockwave(ult_x);
        } else {
            // 擊中敵機 (x = 6)：衝擊波消失、清除全屏子彈並破壞敵機
            ult_active = false;

            for (uint8_t x = 0; x < 7; x++) {
                for (uint8_t y = 0; y < 5; y++) {
                    bullet_grid[x][y] = 0;
                }
            }
            LCD_Render_Grid();

            if (enemy_damage < ENEMY_MAX_HITS) {
                enemy_damage++;
            }
            LCD_Draw_Enemy_Area();

            // 判定是否已擊毀敵機，否則接續金手指連發或恢復點矩陣大招提示
            if (enemy_damage >= ENEMY_MAX_HITS) {
                cheat_ult_remaining = 0;
                game_state = STATE_VICTORY;
                seg_blink_on = true;
                ult_led_blink_on = false;
                tick_last_500ms = ms_tick;
                Update_Score_Display(survival_score);
                Update_Ammo_Matrix(ammo_count);
                Draw_Victory_Screen();
                Sound_Play(SFX_VICTORY);
            } else if (cheat_ult_remaining > 0) {
                cheat_ult_next_ms = ms_tick;
            } else if (ammo_count >= ULT_AMMO_COST) {
                ult_led_blink_on = true;
                ult_led_last_blink_ms = ms_tick;
                Update_Ammo_Matrix(ammo_count);
            }
        }
    }
}

/* 按鍵處理函式 (非阻塞式邊緣觸發防彈跳) */
void Handle_Buttons(void) {
    static uint32_t last_btn_time = 0;

    // 定義按鍵的上一狀態，用來偵測「邊緣觸發 (Edge Trigger)」
    static GPIO_PinState last_sw1_state = GPIO_PIN_SET;
    static GPIO_PinState last_sw2_state = GPIO_PIN_SET;
    static GPIO_PinState last_sw3_state = GPIO_PIN_SET;
    static GPIO_PinState last_sw5_state = GPIO_PIN_SET; // 旋轉編碼器按鍵 (PB7)

    // 讀取當前按鍵狀態
    GPIO_PinState curr_sw1_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3);
    GPIO_PinState curr_sw2_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_4);
    GPIO_PinState curr_sw3_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_6);
    GPIO_PinState curr_sw5_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7);

    // 每 50ms 檢查一次按鍵狀態 (非阻塞式防彈跳)
    if (ms_tick - last_btn_time >= 50) {

        /* === 處理 SW1 (開始/暫停/重置) === */
        if (last_sw1_state == GPIO_PIN_SET && curr_sw1_state == GPIO_PIN_RESET) {
            if (game_state == STATE_READY || game_state == STATE_GAMEOVER || game_state == STATE_VICTORY) {
                srand(ms_tick);
                Sound_Play(SFX_NONE);
                Game_Reset();
                game_state = STATE_PLAYING;
            } else if (game_state == STATE_PLAYING) {
                game_state = STATE_PAUSED;
                ult_led_blink_on = false;
                Update_Ammo_Matrix(ammo_count);
                Draw_Pause_Screen();
            } else if (game_state == STATE_PAUSED) {
                tick_last_500ms = ms_tick;       // 重置節拍基準，避免解除暫停瞬間子彈跳格
                ult_last_step_ms = ms_tick;      // 避免衝擊波於解除暫停瞬間跳格
                ult_led_last_blink_ms = ms_tick;
                cheat_ult_next_ms = ms_tick;
                ult_enc_detents = 0;
                game_state = STATE_PLAYING;
                if (ammo_count >= ULT_AMMO_COST && !ult_active && cheat_ult_remaining == 0) {
                    ult_led_blink_on = true;
                    Update_Ammo_Matrix(ammo_count);
                }
                LCD_Render_Grid();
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
                }
            }
        }
        last_sw3_state = curr_sw3_state;

        /* === 處理旋轉編碼器按鍵 SW5 / PB7 (發射我方子彈) === */
        if (game_state == STATE_PLAYING) {
            if (last_sw5_state == GPIO_PIN_SET && curr_sw5_state == GPIO_PIN_RESET) {
            	if (ammo_count > 0 && bullet_grid[1][player_y] != 2 && !(ult_active && ult_x == 1)) {
                    ammo_count--;
                    Update_Ammo_Matrix(ammo_count);
                    Sound_Play(SFX_SHOOT);

                    // 生成於我方戰機前方一格 (x=1, player_y)
                    if (bullet_grid[1][player_y] == 1) {
                        // 若前方一格剛好有敵方子彈，發射瞬間直接抵消！
                        bullet_grid[1][player_y] = 0;
                        LCD_Draw_Cell_Background(1, player_y);
                    } else {
                        bullet_grid[1][player_y] = 2;
                        LCD_Draw_Player_Bullet(1, player_y);
                    }
                }
            }
        }
        last_sw5_state = curr_sw5_state;

        // 更新檢查時間
        last_btn_time = ms_tick;
    }
}

/* 七段顯示器更新數值函式 (支援前綴 0 遮沒) */
void Update_Score_Display(uint16_t score) {
    if ((game_state == STATE_GAMEOVER || game_state == STATE_VICTORY) && !seg_blink_on) {
        // 遊戲結束或勝利閃爍時，關閉所有數字
        seg7_data[0] = 10; seg7_data[1] = 10; seg7_data[2] = 10; seg7_data[3] = 10;
        return;
    }

    uint8_t thousands = score / 1000;
    uint8_t hundreds  = (score / 100) % 10;
    uint8_t tens      = (score / 10) % 10;
    uint8_t units     = score % 10;

    // 前綴 0 遮沒 (不顯示前面的 0)
    seg7_data[0] = (score >= 1000) ? thousands : 10;
    seg7_data[1] = (score >= 100)  ? hundreds  : 10;
    seg7_data[2] = (score >= 10)   ? tens      : 10;
    seg7_data[3] = units; // 個位數永遠顯示
}

/* 七段與點矩陣硬體掃描函式 */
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
    if (scan_cnt < 8) { // 8x8 點矩陣 (彈夾顯示)
        uint8_t current_col = dot_matrix_data[scan_cnt];
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4,  (current_col & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_5,  (current_col & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6,  (current_col & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7,  (current_col & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8,  (current_col & 0x10) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9,  (current_col & 0x20) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, (current_col & 0x40) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, (current_col & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    } else {            // 四位七段顯示器 (存活時間)
        uint8_t current_seg = seg7_table[seg7_data[scan_cnt - 8]];
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4,  (current_seg & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_5,  (current_seg & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6,  (current_seg & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7,  (current_seg & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8,  (current_seg & 0x10) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9,  (current_seg & 0x20) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, (current_seg & 0x40) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, (current_seg & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

    scan_cnt++;
    if (scan_cnt >= 12) scan_cnt = 0;
}

/* TIM6 中斷回呼函式 (每 1ms 觸發) */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM6) {
        Display_Output();   // 負責刷新點矩陣與七段顯示器
        Encoder_Read_ISR(); // 1ms 取樣旋轉編碼器 PB14/PB15 正交訊號
        ms_tick++;          // 遊戲計時器遞增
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

    /* 開機時繪製包含提示文字的 READY 畫面 */
    Draw_Ready_Screen();
    game_state = STATE_READY;
    Update_Score_Display(0);
    Update_Ammo_Matrix(0);

    /* 初始化旋轉編碼器與金手指指撥開關初始狀態，避免首次中斷或開機誤判 */
    Encoder_Init();
    Cheat_DIP_Init();

    // 啟動蜂鳴器 PWM 與 TIM6 中斷
    HAL_TIM_PWM_Start(&htim21, TIM_CHANNEL_1);
    HAL_TIM_Base_Start_IT(&htim6);

    // 播放開機音效 (非阻塞，不影響畫面與七段顯示器)
    Sound_Play(SFX_BOOT);

    tick_last_500ms = ms_tick;
    ult_last_step_ms = ms_tick;
    ult_led_last_blink_ms = ms_tick;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1)
    {
        /* --- 非阻塞式音效推進 --- */
        Sound_Update();

        /* --- 金手指指撥開關 (1 → 2 → 3) 順序偵測 --- */
        Handle_Cheat_DIP();

        /* --- 旋轉編碼器偵測與大招觸發 --- */
        Handle_Rotary_Encoder();

        /* --- 藍色衝擊波推進 (每 0.2 秒一格) --- */
        Update_Ultimate();

        /* --- 大招充能完成提示：點矩陣最外層左右兩排閃爍 (每 500ms) --- */
        if (game_state == STATE_PLAYING && ammo_count >= ULT_AMMO_COST && !ult_active && cheat_ult_remaining == 0) {
            if (ms_tick - ult_led_last_blink_ms >= ULT_LED_BLINK_MS) {
                ult_led_last_blink_ms = ms_tick;
                ult_led_blink_on = !ult_led_blink_on;
                Update_Ammo_Matrix(ammo_count);
            }
        }

        /* --- 遊戲主邏輯 (每 500ms 觸發) --- */
        if (ms_tick - tick_last_500ms >= 500) {
            tick_last_500ms = ms_tick;

            if (game_state == STATE_PLAYING) {
                tick_500ms_count++;

                Update_Bullets();

                // 每 1.0 秒計分與彈藥充能
                if (tick_500ms_count % 2 == 0) {
                    if (survival_score < 9999) survival_score++;
                    Update_Score_Display(survival_score);

                    // 每 7 秒儲存一顆子彈（上限 8 顆）
                    if (ammo_count < 8) {
                        ammo_charge_sec++;
                        if (ammo_charge_sec >= 7) {
                            ammo_charge_sec = 0;
                            ammo_count++;
                            if (ammo_count == ULT_AMMO_COST && !ult_active && cheat_ult_remaining == 0) {
                                ult_led_blink_on = true;
                                ult_led_last_blink_ms = ms_tick;
                            }
                            Update_Ammo_Matrix(ammo_count);
                        }
                    } else {
                        ammo_charge_sec = 0; // 已滿 8 顆時歸零充能計時
                    }
                }

                // 每 1.5 秒生成一波新子彈
                if (tick_500ms_count % 3 == 0) {
                    Spawn_Bullet_Wave();
                }

                if (tick_500ms_count >= 6) {
                    tick_500ms_count = 0;
                }

                LCD_Render_Grid();
                Check_Collision();

            } else if (game_state == STATE_GAMEOVER || game_state == STATE_VICTORY) {
                seg_blink_on = !seg_blink_on; // 切換閃爍狀態
                Update_Score_Display(survival_score);
            }
        }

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

  /*Configure GPIO pins : PB3 PB4 PB6 PB7 PB10 PB11 PB12 PB14 PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_14|GPIO_PIN_15;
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
