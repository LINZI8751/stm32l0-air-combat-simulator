# v0.0: TFT LCD 驅動整合與靜態場景建置

## 📌 版本摘要 (Summary)
本版本為 STM32 期末專題（橫向彈幕射擊遊戲）的初始架構版本。成功將 1.77 吋 ST7735 TFT LCD 驅動程式移植至 STM32 Nucleo-L053R8 開發板，並完成底層 SPI 通訊與基礎圖形渲染測試。遊戲畫面的 $7 \times 5$ 網格座標系統已建立，實體畫面顯示對齊無誤。

## ✨ 核心功能與新增項目 (Features)
* **硬體驅動移植**：
  * 成功整合 `st7735` 底層驅動庫至 STM32CubeIDE 專案。
  * 修正 `stm32l0xx_hal.h` 相容性問題，並排除不必要的 CMSIS-RTOS/NN 模組依賴。
  * 完成 SPI1 (16MHz) 與控制腳位 (RST, CS, DC) 的配置。
* **網格座標系統建置**：
  * 實作橫向 $160 \times 128$ 解析度的空間劃分。
  * 建立 $7 \times 5$ 遊戲網格，透過取整數微調（`CELL_W=23`, `CELL_H=26`），完美解決邊緣雜訊與座標偏移問題。
* **幾何圖形渲染 (Graphics)**：
  * **我方戰機**：實作 `LCD_Draw_Player()`（青藍色機身、白色機翼，位於網格最左側）。
  * **敵方戰機**：實作 `LCD_Draw_Enemy()`（紅色裝甲、黃色核心，固定於網格右側）。
  * **子彈**：實作 `LCD_Draw_Bullet()`（橘黃雙色能量彈）。
  * **背景**：實作 `LCD_Draw_Checkerboard()` 棋盤格測試函式，驗證像素對齊精準度。

## 🛠️ 開發環境與硬體 (Environment & Hardware)
* **MCU**: Cortex-M0+ STM32L053R8 (WorldSkills Chinese Taipei 教育板)
* **IDE**: STM32CubeIDE 
* **Display**: 1.77" TFT LCD (ST7735, 128x160 旋轉橫置)

## 🚀 下一步計畫 (Next Steps for v0.1)
* 引入核心狀態機 (`Game_Main_Loop`) 控制遊戲流程 (Ready, Playing, Game Over)。
* 實作 500ms 定時器 (Timer/Tick)，讓子彈與畫面產生動態推進效果。
* 整合外部中斷或 GPIO 輪詢，讀取實體按鈕 (SW1~SW3) 控制戰機上下移動。