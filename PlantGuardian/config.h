// ============================================================
//  Plant Guardian - Configuration
//  Edit the values in this file before uploading.
// ============================================================
#pragma once

// ---------- WiFi ----------
#define WIFI_SSID     "Noobs"
#define WIFI_PASSWORD "1223334444"

// ---------- Pin map (ESP32 DevKit v1, 30-pin) ----------
#define PIN_SOIL_AOUT   34   
#define PIN_DHT         4    // DHT11/DHT22 data pin (needs 10k pull-up to 3V3)
#define DHTTYPE         DHT22 // change to DHT11 if that's what you have
#define PIN_RELAY       26   // Relay module IN pin (controls the water pump)
#define PIN_STATUS_LED  2    // Onboard LED, blinks to show WiFi/loop activity
#define PIN_OLED_SDA    21   // OLED I2C data
#define PIN_OLED_SCL    22   // OLED I2C clock


#define RELAY_ACTIVE_LOW true
#define SOIL_RAW_DRY  3000   
#define SOIL_RAW_WET  1200  

#define SOIL_DRY_THRESHOLD   30   
#define SOIL_WET_THRESHOLD   80  

// ---------- Ideal ranges used for the Plant Health score ----------
#define IDEAL_SOIL_MIN   40
#define IDEAL_SOIL_MAX   80
#define IDEAL_TEMP_MIN   18.0
#define IDEAL_TEMP_MAX   30.0
#define IDEAL_HUM_MIN    40.0
#define IDEAL_HUM_MAX    70.0

#define PUMP_MAX_RUN_MS   (30UL * 1000UL)   // 30 seconds


#define NTP_SERVER      "pool.ntp.org"
#define GMT_OFFSET_SEC  (6*3600)   // Bangladesh = UTC+6. Change if you're elsewhere.


#define SENSOR_READ_INTERVAL_MS   2000UL   
#define HISTORY_LOG_INTERVAL_MS   60000UL 
#define HISTORY_LENGTH             30     
