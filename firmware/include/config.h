#pragma once
#include <Arduino.h>

// ============================================================================
// TerraSense-EW v8.6 — Hardware Pinout & System Parameters
// ============================================================================

// Switched Power Rail (TPS22918 Load Switch — Cuts power to sensors in sleep)
constexpr uint8_t PIN_SENSOR_PWR_EN   = 4;   // HIGH = Sensors ON, LOW = Zero leakage

// External Hardware Watchdog (TPL5010)
constexpr uint8_t PIN_WDT_DONE        = 5;   // Pulse HIGH to pet hardware watchdog

// Shared I2C Bus (SPS30 Particulate + BME688 Gas/Climate)
constexpr uint8_t PIN_I2C_SDA         = 8;
constexpr uint8_t PIN_I2C_SCL         = 9;

// Sub-Surface Capacitive Soil Moisture Probe (Internal Hollow-Pole Routing)
constexpr uint8_t PIN_SOIL_ADC        = 1;   // ADC1_CH0 (Safe with Wi-Fi/RF)
constexpr uint8_t PIN_BAT_ADC         = 2;   // Battery voltage divider (LiFePO4 3.2V)

// SPI Bus — NiceRF LoRa1262-TCXO (SX1262 @ 868 MHz)
constexpr uint8_t PIN_LORA_NSS        = 10;
constexpr uint8_t PIN_LORA_SCK        = 12;
constexpr uint8_t PIN_LORA_MOSI       = 11;
constexpr uint8_t PIN_LORA_MISO       = 13;
constexpr uint8_t PIN_LORA_RST        = 14;
constexpr uint8_t PIN_LORA_BUSY       = 15;
constexpr uint8_t PIN_LORA_DIO1       = 16;

// ============================================================================
// Duty Cycle & Early-Warning Thresholds
// ============================================================================
constexpr uint32_t SLEEP_NORMAL_SEC   = 600; // 10 min routine telemetry (Energy saving)
constexpr uint32_t SLEEP_ALERT_SEC    = 30;  // 30 sec rapid tracking during smoke anomaly
constexpr uint32_t SPS30_WARMUP_MS    = 8000;// Fan stabilization before reading

// Smoke / Fire Anomaly Triggers (Multi-Modal Fusion)
constexpr float PM25_ALERT_THRESHOLD  = 35.0f; // ug/m3 sudden spike
constexpr float VOC_DROP_RATIO        = 0.75f; // 25% drop in MOX gas resistance

// ============================================================================
// Compact Binary LoRa Payload (18 Bytes — Fast Air-Time, Low Duty Cycle)
// ============================================================================
#pragma pack(push, 1)
struct TelemetryPacket {
    uint16_t magic;          // 0x5453 ("TS")
    uint32_t node_id;        // Unique hardware chip ID
    uint8_t  status_flags;   // Bit 0: Fire Alert | Bit 1: Low Bat | Bit 2: Sensor Fault
    int16_t  temp_c_x100;    // Temperature in 0.01 C
    uint16_t rh_pct_x100;    // Relative Humidity in 0.01 %
    uint16_t pressure_hpa;   // Barometric pressure (hPa)
    uint32_t gas_ohms;       // BME688 MOX Gas Resistance (Ohms)
    uint16_t pm1_0_x10;      // PM1.0 (0.1 ug/m3)
    uint16_t pm2_5_x10;      // PM2.5 (0.1 ug/m3)
    uint16_t pm10_x10;       // PM10  (0.1 ug/m3)
    uint16_t soil_raw;       // Sub-surface capacitive moisture raw/calibrated
    uint16_t vbat_mv;        // LiFePO4 battery voltage (mV)
};
#pragma pack(pop)
