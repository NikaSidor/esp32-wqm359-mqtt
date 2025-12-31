/**
 * ESP32 WQM-359 Water Quality Monitor
 * Конфигурационные константы
 * 
 * Здесь определены все настраиваемые параметры системы
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// КОНФИГУРАЦИЯ WiFi
// ============================================================================

// Резервные учетные данные WiFi (если WiFiManager не сработает)
#define WIFI_SSID "YourWiFiSSID"
#define WIFI_PASSWORD "YourWiFiPassword"
#define WIFI_RECONNECT_INTERVAL 5000  // мс - интервал проверки соединения

// WiFiManager настройки
#define WIFI_AP_NAME "WQM359-AP"
#define WIFI_AP_PASSWORD "waterquality"
#define WIFI_CONFIG_TIMEOUT 180  // секунды - таймаут портала конфигурации

// ============================================================================
// КОНФИГУРАЦИЯ MQTT
// ============================================================================

// Параметры подключения по умолчанию
#define MQTT_BROKER "192.168.1.100"
#define MQTT_PORT 1883
#define MQTT_USER "mqtt_user"
#define MQTT_PASSWORD "mqtt_password"
#define MQTT_CLIENT_ID "ESP32_WQM359"
#define MQTT_BASE_TOPIC "water_monitor"
#define MQTT_RECONNECT_INTERVAL 5000  // мс

// MQTT топики для датчиков
#define TOPIC_PH "water_monitor/ph"
#define TOPIC_ORP "water_monitor/orp"
#define TOPIC_TDS "water_monitor/tds"
#define TOPIC_EC "water_monitor/ec"
#define TOPIC_SALT "water_monitor/salt"
#define TOPIC_TEMP "water_monitor/temperature"
#define TOPIC_STATUS "water_monitor/status"

// QoS и Retain настройки
#define MQTT_QOS 1  // 0, 1, или 2
#define MQTT_RETAIN true
#define MQTT_BUFFER_SIZE 512  // Размер буфера для JSON сообщений

// ============================================================================
// КОНФИГУРАЦИЯ ДАТЧИКОВ
// ============================================================================

// Режим работы датчиков
typedef enum {
    SENSOR_MODE_UART = 0,    // UART коммуникация с модулем WQM-359
    SENSOR_MODE_ANALOG = 1,  // Аналоговые датчики на АЦП пинах
    SENSOR_MODE_AUTO = 2     // Автоопределение
} SensorMode;

// UART настройки (для модуля WQM-359)
#define UART_SENSOR_RX 16  // GPIO16 - RX
#define UART_SENSOR_TX 17  // GPIO17 - TX
#define UART_BAUD_RATE 9600
#define UART_READ_TIMEOUT 3000  // мс

// Пины аналоговых датчиков (альтернативный режим)
#define PIN_PH_SENSOR 34   // ADC1_CH6
#define PIN_ORP_SENSOR 35  // ADC1_CH7
#define PIN_TDS_SENSOR 32  // ADC1_CH4
#define PIN_EC_SENSOR 33   // ADC1_CH5
#define PIN_SALT_SENSOR 25 // ADC2_CH8
#define PIN_TEMP_SENSOR 26 // ADC2_CH9

// Настройки сбора данных
#define SENSOR_READ_INTERVAL 5000   // мс - интервал чтения датчиков
#define MQTT_PUBLISH_INTERVAL 30000 // мс - интервал публикации в MQTT
#define AVERAGING_SAMPLES 5         // Количество сэмплов для усреднения
#define SENSOR_TIMEOUT 3000         // мс - таймаут чтения датчика

// ============================================================================
// КАЛИБРОВОЧНЫЕ КОЭФФИЦИЕНТЫ ПО УМОЛЧАНИЮ
// ============================================================================

// pH калибровка (двухточечная: offset + slope)
#define PH_CALIBRATION_OFFSET 0.0  // Смещение при pH 7.0
#define PH_CALIBRATION_SLOPE 1.0   // Наклон (разница pH 4.0 и pH 10.0)
#define PH_VOLTAGE_NEUTRAL 2.5     // Напряжение при pH 7.0 (вольты)
#define PH_VOLTAGE_PER_UNIT 0.18   // Изменение напряжения на единицу pH

// ORP калибровка
#define ORP_CALIBRATION_OFFSET 0.0  // мВ - смещение
#define ORP_VOLTAGE_ZERO 1.65       // Напряжение при ORP=0 (вольты)

// TDS калибровка
#define TDS_CALIBRATION_FACTOR 0.5  // Коэффициент калибровки
#define TDS_REFERENCE_VOLTAGE 3.3   // Опорное напряжение АЦП

// EC калибровка
#define EC_CALIBRATION_FACTOR 1.0   // Коэффициент калибровки

// Температурная компенсация
#define TEMP_COMPENSATION_REFERENCE 25.0  // °C - эталонная температура
#define TDS_TEMP_COEFFICIENT 0.02         // Коэффициент для TDS
#define EC_TEMP_COEFFICIENT 0.019         // Коэффициент для EC

// Диапазоны валидных значений
#define PH_MIN 0.0
#define PH_MAX 14.0
#define ORP_MIN -2000.0
#define ORP_MAX 2000.0
#define TDS_MIN 0.0
#define TDS_MAX 10000.0
#define EC_MIN 0.0
#define EC_MAX 20000.0
#define SALT_MIN 0.0
#define SALT_MAX 50.0
#define TEMP_MIN -10.0
#define TEMP_MAX 100.0

// ============================================================================
// КОНФИГУРАЦИЯ ВЕБ-СЕРВЕРА
// ============================================================================

#define WEB_SERVER_PORT 80
#define WEB_UPDATE_INTERVAL 5000  // мс - интервал автообновления страницы

// ============================================================================
// КОНФИГУРАЦИЯ OTA
// ============================================================================

#define OTA_HOSTNAME "wqm359-monitor"
#define OTA_PASSWORD "waterquality"  // ИЗМЕНИТЕ ЭТО!
#define OTA_PORT 3232
#define OTA_ENABLED true

// ============================================================================
// КОНФИГУРАЦИЯ NTP (для временных меток)
// ============================================================================

#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET_SEC 0        // Секунды смещения от GMT (0 для UTC)
#define DAYLIGHT_OFFSET_SEC 0   // Секунды для летнего времени

// ============================================================================
// КОНФИГУРАЦИЯ ЛОГИРОВАНИЯ
// ============================================================================

#define SERIAL_BAUD_RATE 115200
#define DEBUG_ENABLED true

// Префиксы для логирования
#define LOG_SUCCESS "✓"
#define LOG_ERROR "✗"
#define LOG_ACTION ">>>"
#define LOG_INFO "ℹ"

// ============================================================================
// КОНФИГУРАЦИЯ ИНДИКАЦИИ
// ============================================================================

#define LED_BUILTIN 2  // Встроенный LED на GPIO2 (большинство плат ESP32)
#define LED_BLINK_DURATION 100  // мс

// ============================================================================
// КОНФИГУРАЦИЯ ФАЙЛОВОЙ СИСТЕМЫ
// ============================================================================

#define CONFIG_FILE "/config.json"
#define CONFIG_MAX_SIZE 1024  // байты

// ============================================================================
// СТРУКТУРЫ ДАННЫХ
// ============================================================================

// Структура конфигурации (сохраняется в SPIFFS)
struct SystemConfig {
    char mqttBroker[64];
    int mqttPort;
    char mqttUser[32];
    char mqttPassword[64];
    int publishInterval;
    SensorMode sensorMode;
    bool enableOTA;
    
    // Калибровочные коэффициенты
    float phOffset;
    float phSlope;
    float orpOffset;
    float tdsFactor;
    float ecFactor;
};

// Структура данных датчиков
struct SensorData {
    float ph;
    float orp;        // Окислительно-восстановительный потенциал (мВ)
    float tds;        // Общее содержание растворенных веществ (ppm)
    float ec;         // Электропроводность (μS/см)
    float salinity;   // Соленость (ppt)
    float temperature; // Температура (°C)
    unsigned long timestamp;
    bool valid;
};

#endif // CONFIG_H

