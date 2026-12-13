#pragma once
#include <Arduino.h>

// ============================================================================
// TerraSense-EW v8.6 — Hardware Pinout (ESP32-S3-WROOM-1-N8R2)
// Carefully selected to avoid Strapping Pins (GPIO0, 3, 45, 46),
// USB D-/D+ (GPIO19, 20), and internal Octal SPI Flash/PSRAM (GPIO26-37).
// ============================================================================

// --- Analog Inputs (ADC1 ONLY — Safe & Accurate, No RF/SPI Conflict) ---
constexpr uint8_t PIN_SOIL_ADC        = 1;   // ADC1_CH0: Capacitive soil probe (hollow-pole routing)
constexpr uint8_t PIN_BAT_ADC         = 2;   // ADC1_CH1: LiFePO4 3.2V divider (2:1 ratio)

// --- Power Management & Hardware Watchdog (RTC GPIOs) ---
constexpr uint8_t PIN_SENSOR_PWR_EN   = 4;   // RTC_GPIO4: TPS22918 Load Switch EN (HIGH = Sensors ON)
constexpr uint8_t PIN_WDT_DONE        = 5;   // RTC_GPIO5: TPL5010 Watchdog DONE pulse
constexpr uint8_t PIN_BAT_CHG_STAT    = 6;   // RTC_GPIO6: MPPT Charger Status (Open-Drain, Pull-up)

// --- Shared I2C Bus (Sensirion SPS30 + Bosch BME688) ---
constexpr uint8_t PIN_I2C_SDA         = 8;   // GPIO8: I2C Data (4.7k pull-up to 3V3_SENS)
constexpr uint8_t PIN_I2C_SCL         = 9;   // GPIO9: I2C Clock (4.7k pull-up to 3V3_SENS)

// --- SPI Bus — NiceRF LoRa1262-TCXO (SX1262 @ 868 MHz) ---
constexpr uint8_t PIN_LORA_NSS        = 10;  // FSPI CS0
constexpr uint8_t PIN_LORA_MOSI       = 11;  // FSPI D (MOSI)
constexpr uint8_t PIN_LORA_SCK        = 12;  // FSPI CLK
constexpr uint8_t PIN_LORA_MISO       = 13;  // FSPI Q (MISO)
constexpr uint8_t PIN_LORA_RST        = 14;  // SX1262 NRESET
constexpr uint8_t PIN_LORA_BUSY       = 15;  // SX1262 BUSY status
constexpr uint8_t PIN_LORA_DIO1       = 16;  // SX1262 IRQ (DIO1)

// --- Field Service / Debug Header ---
constexpr uint8_t PIN_USER_LED        = 21;  // Status LED (Active HIGH, disabled in field sleep)

// ============================================================================
// Duty Cycle & Early-Warning Thresholds
// ============================================================================
constexpr uint32_t SLEEP_NORMAL_SEC   = 600; // 10 min routine telemetry
constexpr uint32_t SLEEP_ALERT_SEC    = 30;  // 30 sec rapid tracking during smoke anomaly
constexpr uint32_t SPS30_WARMUP_MS    = 8000;// Fan stabilization before reading

// Smoke / Fire Anomaly Triggers (Multi-Modal Fusion)
constexpr float PM25_ALERT_THRESHOLD  = 35.0f; // ug/m3 sudden spike
constexpr float VOC_DROP_RATIO        = 0.75f; // 25% drop in MOX gas resistance

// ============================================================================
// Compact Binary LoRa Payload (25 Bytes — Fast Air-Time, Low Duty Cycle)
// ============================================================================
#pragma pack(push, 1)
struct TelemetryPacket {
    uint16_t magic;          // 0x5453 ("TS")                  [2B]
    uint32_t node_id;        // Unique hardware chip ID         [4B]
    uint8_t  status_flags;   // Bit0:Fire | Bit1:LowBat | Bit2:Fault | Bit3:Charging [1B]
    int16_t  temp_c_x100;    // Temperature in 0.01 C           [2B]
    uint16_t rh_pct_x100;    // Relative Humidity in 0.01 %     [2B]
    uint16_t pressure_hpa;   // Barometric pressure (hPa)       [2B]
    uint32_t gas_ohms;       // BME688 MOX Gas Resistance (Ohm) [4B]
    uint16_t pm1_0_x10;      // PM1.0 (0.1 ug/m3)               [2B]
    uint16_t pm2_5_x10;      // PM2.5 (0.1 ug/m3)               [2B]
    uint16_t pm10_x10;       // PM10  (0.1 ug/m3)               [2B]
    uint16_t soil_raw;       // Sub-surface capacitive moisture [2B]
    uint16_t vbat_mv;        // LiFePO4 battery voltage (mV)    [2B]
};
#pragma pack(pop)
static_assert(sizeof(TelemetryPacket) == 25, "TelemetryPacket size mismatch!");
