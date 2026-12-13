#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <RadioLib.h>
#include <Adafruit_BME680.h>
#include <SensirionI2CSps30.h>
#include <driver/gpio.h>
#include "config.h"

// SX1262 Radio Instance (NiceRF LoRa1262-TCXO @ 868 MHz)
SX1262 radio = new Module(PIN_LORA_NSS, PIN_LORA_DIO1, PIN_LORA_RST, PIN_LORA_BUSY);
Adafruit_BME680 bme;
SensirionI2CSps30 sps30;

// Persistent baseline in RTC memory across Deep Sleep cycles
RTC_DATA_ATTR float baseline_gas_ohms = 0.0f;
RTC_DATA_ATTR uint32_t boot_count = 0;

void petHardwareWatchdog() {
    pinMode(PIN_WDT_DONE, OUTPUT);
    digitalWrite(PIN_WDT_DONE, HIGH);
    delayMicroseconds(50);
    digitalWrite(PIN_WDT_DONE, LOW);
}

uint16_t readBatteryMv() {
    // 2:1 voltage divider on LiFePO4 cell (3.2V nominal)
    uint32_t raw = analogReadMilliVolts(PIN_BAT_ADC);
    return static_cast<uint16_t>(raw * 2);
}

bool initAndTransmitLoRa(const TelemetryPacket& pkt) {
    SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS);

    // 868.1 MHz, BW 125 kHz, SF9, CR 4/7, SyncWord 0x12, +14 dBm, 1.8V TCXO
    int state = radio.begin(868.1, 125.0, 9, 7, 0x12, 14, 8, 1.8);
    if (state != RADIOLIB_ERR_NONE) {
        return false;
    }

    // Random jitter (0-250ms) to avoid packet collisions across mesh nodes
    delay(esp_random() % 250);

    state = radio.transmit(reinterpret_cast<const uint8_t*>(&pkt), sizeof(TelemetryPacket));
    radio.sleep(); // Put SX1262 into warm sleep (~160 nA)
    return (state == RADIOLIB_ERR_NONE);
}

void setup() {
    boot_count++;

    // 1. Release RTC GPIO hold and power up switched sensor rail (TPS22918)
    gpio_hold_dis(static_cast<gpio_num_t>(PIN_SENSOR_PWR_EN));
    pinMode(PIN_SENSOR_PWR_EN, OUTPUT);
    digitalWrite(PIN_SENSOR_PWR_EN, HIGH);

    pinMode(PIN_BAT_CHG_STAT, INPUT_PULLUP);
    delay(100);

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

    TelemetryPacket pkt = {};
    pkt.magic   = 0x5453; // "TS"
    pkt.node_id = static_cast<uint32_t>(ESP.getEfuseMac() & 0xFFFFFFFF);
    pkt.vbat_mv = readBatteryMv();
    if (pkt.vbat_mv < 2950) pkt.status_flags |= (1 << 1); // Low battery flag
    if (digitalRead(PIN_BAT_CHG_STAT) == LOW) pkt.status_flags |= (1 << 3); // Solar charging active

    // 2. Initialize BME688 & trigger non-blocking measurement in parallel
    bool bme_ok = bme.begin(0x76, &Wire);
    if (bme_ok) {
        bme.setTemperatureOversampling(BME680_OS_8X);
        bme.setHumidityOversampling(BME680_OS_2X);
        bme.setPressureOversampling(BME680_OS_4X);
        bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
        bme.setGasHeater(320, 150);
        bme.beginReading();
    } else {
        pkt.status_flags |= (1 << 2);
    }

    // 3. Initialize & start Sensirion SPS30 fan
    sps30.begin(&Wire);
    uint16_t sps_err = sps30.startMeasurement(SPS30_OUTPUT_FORMAT_FLOAT);
    if (sps_err != 0) {
        pkt.status_flags |= (1 << 2);
    }

    // 4. Light-sleep MCU during 8s SPS30 fan stabilization while keeping sensor rail HIGH
    gpio_hold_en(static_cast<gpio_num_t>(PIN_SENSOR_PWR_EN));
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(SPS30_WARMUP_MS) * 1000ULL);
    esp_light_sleep_start();
    gpio_hold_dis(static_cast<gpio_num_t>(PIN_SENSOR_PWR_EN));

    // 5. Collect BME688 results
    if (bme_ok && bme.endReading()) {
        pkt.temp_c_x100  = static_cast<int16_t>(bme.temperature * 100.0f);
        pkt.rh_pct_x100  = static_cast<uint16_t>(bme.humidity * 100.0f);
        pkt.pressure_hpa = static_cast<uint16_t>(bme.pressure / 100.0f);
        pkt.gas_ohms     = bme.gas_resistance;
    }

    // 6. Collect SPS30 particulate readings
    float mc1p0 = 0, mc2p5 = 0, mc4p0 = 0, mc10p0 = 0;
    float nc0p5 = 0, nc1p0 = 0, nc2p5 = 0, nc4p0 = 0, nc10p0 = 0, typSize = 0;
    if (sps30.readMeasurement(mc1p0, mc2p5, mc4p0, mc10p0,
                              nc0p5, nc1p0, nc2p5, nc4p0, nc10p0, typSize) == 0) {
        pkt.pm1_0_x10 = static_cast<uint16_t>(mc1p0 * 10.0f);
        pkt.pm2_5_x10 = static_cast<uint16_t>(mc2p5 * 10.0f);
        pkt.pm10_x10  = static_cast<uint16_t>(mc10p0 * 10.0f);
    } else {
        pkt.status_flags |= (1 << 2);
    }

    // 7. Read sub-surface capacitive soil moisture probe (ADC1_CH0)
    pkt.soil_raw = static_cast<uint16_t>(analogRead(PIN_SOIL_ADC));

    // 8. Cut power to all external sensors immediately
    sps30.stopMeasurement();
    digitalWrite(PIN_SENSOR_PWR_EN, LOW);

    // 9. Multi-Modal Smoke/Fire Fusion Check
    if (baseline_gas_ohms == 0.0f && pkt.gas_ohms > 0) {
        baseline_gas_ohms = static_cast<float>(pkt.gas_ohms);
    }
    bool pm_spike  = (mc2p5 > PM25_ALERT_THRESHOLD) && (mc1p0 / (mc10p0 + 0.1f) > 0.65f);
    bool voc_spike = (baseline_gas_ohms > 0.0f) && (pkt.gas_ohms < baseline_gas_ohms * VOC_DROP_RATIO);

    if (pm_spike || voc_spike) {
        pkt.status_flags |= (1 << 0); // Early Fire/Smoke Alert Flag
    } else if (pkt.gas_ohms > 0) {
        baseline_gas_ohms = (baseline_gas_ohms * 0.95f) + (pkt.gas_ohms * 0.05f);
    }

    // 10. Transmit 868 MHz LoRa Packet
    initAndTransmitLoRa(pkt);

    // 11. Pet Hardware Watchdog & Enter Ultra-Low-Power Deep Sleep
    petHardwareWatchdog();
    uint32_t sleep_sec = (pkt.status_flags & 0x01) ? SLEEP_ALERT_SEC : SLEEP_NORMAL_SEC;
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleep_sec) * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {
    // Never reached
}
