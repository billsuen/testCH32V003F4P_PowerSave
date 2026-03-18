# testCH32V003F4P_PowerSave

這是一個基於 WCH CH32V003F4P6 微控制器的專案，主要展示了電源管理、PWM LED 控制以及電池電壓偵測功能。

## 主要功能

1.  **多模式操作**：透過外部按鈕切換不同的工作模式。
    *   模式 0：關閉 / 待機預備。
    *   模式 1：低亮度 (PWM Duty 300/1023)。
    *   模式 2：高亮度 (PWM Duty 1023/1023)。
2.  **自動省電機制 (Power Save)**：
    *   當 PWM 佔空比超過 70% 且持續時間超過 180 秒時，系統會自動開始逐步降低 PWM 輸出，以節省電量或防止過熱。
    *   每 2 秒降低一個步階。
3.  **電池電壓監測**：
    *   利用內部 Vref (1.2V) 測量 VDD 電壓，並計算出精確的毫伏特 (mV) 數值。
4.  **低功耗待機模式 (Standby Mode)**：
    *   在模式 0 閒置超過 1 秒後，系統會自動進入 Standby 模式以達到極低功耗。
    *   可透過外部中斷 (Wakeup pin) 喚醒。

## 函式庫與模組說明

### 1. PowerSave 模組 (`powerSave.c/h`)
負責處理高亮度下的自動降功率邏輯。
*   `PowerSave_Init()`: 初始化省電模組。
*   `PowerSave_Start()`: 當 PWM 超過門檻時啟動計時。
*   `PowerSave_Stop()`: 停止計時並重置狀態。
*   `PowerSave_ApplyLimit(uint16_t requestedDuty)`: 根據目前的省電狀態，返回限制後的 PWM 佔空比。

### 2. Service 模組 (`service.c/h`)
提供高層級的應用服務。
*   `Service_Init()`: 初始化服務模組。
*   `Service_GetMode()`: 獲取目前的操作模式。
*   `Service_GetBatteryMilliVolts()`: 獲取計算後的電池電壓 (mV)。
*   `Service_IsSleepTimeoutReached()`: 檢查是否達到進入休眠的超時時間。

### 3. Setup 模組 (`setup.c/h`)
底層硬體配置，包含 GPIO、Timer (PWM)、ADC 及電源配置。
*   `Setup_Init()`: 初始化所有週邊硬體。
*   `Setup_SetLedDuty(uint16_t duty)`: 設定 LED 的 PWM 佔空比。
*   `Setup_PrepareForStandby()`: 進入待機模式前的硬體設定（如關閉 IO 以省電）。
*   `Setup_RestoreAfterStandby()`: 喚醒後的硬體還原設定。

### 4. Main 進入點 (`main.c`)
主迴圈邏輯，負責模式切換、調用省電模組以及管理進入待機模式的時機。

## 硬體連接 (預設)
*   **LED PWM**: PD2 (TIM1_CH1)
*   **按鈕 (Switch)**: PD3 (EXTI)
*   **Debug Serial**: PD5 (TX), PD6 (RX) - 57600bps

## 編譯與開發工具
*   IDE: MounRiver Studio
*   MCU: CH32V003F4P6
