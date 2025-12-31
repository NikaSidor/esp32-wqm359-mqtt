/**
 * ============================================================================
 * ESP32 WQM-359 Water Quality Monitor - MQTT Edition
 * ============================================================================
 * 
 * Профессиональная система мониторинга качества воды с передачей данных по MQTT
 * 
 * Особенности:
 * - 6 параметров воды: pH, ORP, TDS, EC, Соленость, Температура
 * - WiFi подключение с автоконфигурацией (WiFiManager)
 * - MQTT клиент с QoS 1 и retain флагом
 * - Два режима датчиков: UART модуль WQM-359 или аналоговые датчики
 * - Веб-интерфейс для настройки и мониторинга
 * - OTA обновления прошивки
 * - Автоматическое усреднение и температурная компенсация
 * - Хранение конфигурации в SPIFFS
 * 
 * Автор: ESP32 WQM-359 Project
 * Дата: 2026-01-01
 * Версия: 1.0.0
 * Лицензия: MIT
 * 
 * ============================================================================
 */

#include <Arduino.h>
#include <time.h>
#include "config.h"

// Объявление внешних функций из модулей
// Конфигурация
extern bool initFileSystem();
extern bool loadConfiguration(SystemConfig* config);
extern bool saveConfiguration(const SystemConfig* config);
extern void printConfiguration(const SystemConfig* config);

// OTA
extern bool setupOTA();
extern void handleOTA();
extern void printOTAInstructions();

// Подключение модулей
#include "sensors.h"
#include "wifi_manager.h"
#include "mqtt_handler.h"
#include "web_server.h"

// ============================================================================
// ГЛОБАЛЬНЫЕ ОБЪЕКТЫ
// ============================================================================

// Конфигурация системы
SystemConfig systemConfig;

// Менеджеры модулей
SensorManager sensors;
WiFiConnectionManager wifiManager;
MQTTHandler mqttHandler;
WebServerManager webServer;

// Флаги статуса
bool systemInitialized = false;

// Таймеры
unsigned long lastSensorRead = 0;
unsigned long lastMqttPublish = 0;
unsigned long lastWifiCheck = 0;
unsigned long lastMqttCheck = 0;
unsigned long lastStatusPrint = 0;

// ============================================================================
// ОБЪЯВЛЕНИЯ ФУНКЦИЙ
// ============================================================================

void setupTime();
void printWelcomeBanner();
void printSystemInfo();
void blinkLED(int times, int delayMs = 100);
void publishAllSensorData();
void printPeriodicStatus();

// Вспомогательная функция для отключения MQTT (используется в OTA)
void disconnectMQTT() {
    mqttHandler.disconnect();
}

// ============================================================================
// ФУНКЦИЯ НАСТРОЙКИ (SETUP)
// ============================================================================

void setup() {
    // Инициализация Serial для отладки
    Serial.begin(SERIAL_BAUD_RATE);
    delay(1000);
    
    // Вывод приветственного баннера
    printWelcomeBanner();
    
    // Инициализация встроенного светодиода
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
    
    // Шаг 1: Инициализация файловой системы SPIFFS
    if (!initFileSystem()) {
        Serial.println(F("✗ КРИТИЧЕСКАЯ ОШИБКА: SPIFFS не инициализирован"));
        blinkLED(10, 200);
    }
    
    // Шаг 2: Загрузка конфигурации
    loadConfiguration(&systemConfig);
    printConfiguration(&systemConfig);
    
    // Шаг 3: Инициализация WiFi подключения
    if (!wifiManager.begin()) {
        Serial.println(F("✗ ПРЕДУПРЕЖДЕНИЕ: WiFi не подключен"));
        Serial.println(F("  Система будет работать в автономном режиме"));
    } else {
        blinkLED(3);
    }
    
    // Шаг 4: Синхронизация времени через NTP
    setupTime();
    
    // Шаг 5: Инициализация MQTT клиента
    mqttHandler.begin(systemConfig.mqttBroker, systemConfig.mqttPort,
                      systemConfig.mqttUser, systemConfig.mqttPassword);
    
    if (wifiManager.isConnected()) {
        mqttHandler.connect();
    }
    
    // Шаг 6: Инициализация датчиков
    if (!sensors.begin(systemConfig.sensorMode)) {
        Serial.println(F("✗ ОШИБКА: Датчики не инициализированы"));
    } else {
        // Установка калибровочных коэффициентов
        sensors.setCalibration(systemConfig.phOffset, systemConfig.phSlope,
                              systemConfig.orpOffset, systemConfig.tdsFactor,
                              systemConfig.ecFactor);
    }
    
    // Шаг 7: Запуск веб-сервера
    webServer.begin(&sensors, &mqttHandler, &wifiManager, &systemConfig);
    
    // Шаг 8: Настройка OTA обновлений
    if (systemConfig.enableOTA && wifiManager.isConnected()) {
        setupOTA();
        printOTAInstructions();
    }
    
    // Вывод системной информации
    printSystemInfo();
    
    // Финальная индикация успешного запуска
    systemInitialized = true;
    Serial.println(F("\n╔════════════════════════════════════════╗"));
    Serial.println(F("║   ✓ СИСТЕМА УСПЕШНО ИНИЦИАЛИЗИРОВАНА   ║"));
    Serial.println(F("║      НАЧАЛО МОНИТОРИНГА ВОДЫ           ║"));
    Serial.println(F("╚════════════════════════════════════════╝\n"));
    
    blinkLED(5, 50);
    
    // Первое чтение датчиков
    sensors.readAllSensors();
}

// ============================================================================
// ГЛАВНЫЙ ЦИКЛ (LOOP)
// ============================================================================

void loop() {
    unsigned long currentMillis = millis();
    
    // ========================================================================
    // 1. ПРОВЕРКА ПОДКЛЮЧЕНИЙ
    // ========================================================================
    
    // Проверка WiFi подключения
    if (currentMillis - lastWifiCheck >= WIFI_RECONNECT_INTERVAL) {
        lastWifiCheck = currentMillis;
        wifiManager.checkConnection();
    }
    
    // Проверка MQTT подключения
    if (wifiManager.isConnected()) {
        if (currentMillis - lastMqttCheck >= MQTT_RECONNECT_INTERVAL) {
            lastMqttCheck = currentMillis;
            
            if (!mqttHandler.isConnected()) {
                mqttHandler.reconnect();
            }
        }
        
        // Обработка входящих MQTT сообщений
        mqttHandler.loop();
    }
    
    // ========================================================================
    // 2. ЧТЕНИЕ ДАТЧИКОВ
    // ========================================================================
    
    if (currentMillis - lastSensorRead >= SENSOR_READ_INTERVAL) {
        lastSensorRead = currentMillis;
        
        if (sensors.readAllSensors()) {
            // Вывод данных в Serial каждые 30 секунд
            if (currentMillis - lastStatusPrint >= 30000) {
                lastStatusPrint = currentMillis;
                sensors.printSensorData();
                printPeriodicStatus();
            }
        } else {
            Serial.println(F("⚠ Не удалось прочитать данные датчиков"));
        }
    }
    
    // ========================================================================
    // 3. ПУБЛИКАЦИЯ В MQTT
    // ========================================================================
    
    if (mqttHandler.isConnected() && 
        currentMillis - lastMqttPublish >= (unsigned long)systemConfig.publishInterval) {
        lastMqttPublish = currentMillis;
        
        if (sensors.isDataValid()) {
            Serial.println(F("\n>>> Публикация данных в MQTT..."));
            publishAllSensorData();
            Serial.println(F(">>> Публикация завершена\n"));
            blinkLED(1, 50);
        }
    }
    
    // ========================================================================
    // 4. ОБРАБОТКА ВЕБ-СЕРВЕРА
    // ========================================================================
    
    webServer.handleClient();
    
    // ========================================================================
    // 5. ОБРАБОТКА OTA ОБНОВЛЕНИЙ
    // ========================================================================
    
    if (systemConfig.enableOTA && wifiManager.isConnected()) {
        handleOTA();
    }
    
    // ========================================================================
    // 6. ЗАЩИТА ОТ WATCHDOG
    // ========================================================================
    
    delay(10);  // Небольшая задержка для предотвращения перезагрузки watchdog
}

// ============================================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================================

/**
 * Настройка синхронизации времени с NTP сервером
 */
void setupTime() {
    if (!wifiManager.isConnected()) {
        Serial.println(F("  ! Пропуск синхронизации времени (WiFi не подключен)"));
        return;
    }
    
    Serial.println(F("\n>>> Синхронизация времени с NTP..."));
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    
    int attempts = 0;
    while (time(nullptr) < 100000 && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();
    
    if (time(nullptr) > 100000) {
        time_t now = time(nullptr);
        Serial.println(F("✓ Время синхронизировано"));
        Serial.print(F("  Текущее время: "));
        Serial.println(ctime(&now));
    } else {
        Serial.println(F("✗ Не удалось синхронизировать время"));
    }
}

/**
 * Публикация всех данных датчиков в MQTT
 */
void publishAllSensorData() {
    unsigned long timestamp = time(nullptr);
    
    mqttHandler.publishSensorData(TOPIC_PH, "ph", 
                                  sensors.getPH(), "pH", timestamp);
    
    mqttHandler.publishSensorData(TOPIC_ORP, "orp", 
                                  sensors.getORP(), "mV", timestamp);
    
    mqttHandler.publishSensorData(TOPIC_TDS, "tds", 
                                  sensors.getTDS(), "ppm", timestamp);
    
    mqttHandler.publishSensorData(TOPIC_EC, "ec", 
                                  sensors.getEC(), "μS/cm", timestamp);
    
    mqttHandler.publishSensorData(TOPIC_SALT, "salinity", 
                                  sensors.getSalinity(), "ppt", timestamp);
    
    mqttHandler.publishSensorData(TOPIC_TEMP, "temperature", 
                                  sensors.getTemperature(), "°C", timestamp);
}

/**
 * Мигание встроенного светодиода
 */
void blinkLED(int times, int delayMs) {
    for (int i = 0; i < times; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(delayMs);
        digitalWrite(LED_BUILTIN, LOW);
        delay(delayMs);
    }
}

/**
 * Вывод приветственного баннера
 */
void printWelcomeBanner() {
    Serial.println(F("\n\n"));
    Serial.println(F("╔════════════════════════════════════════════════════════╗"));
    Serial.println(F("║                                                        ║"));
    Serial.println(F("║        ESP32 WATER QUALITY MONITOR WQM-359             ║"));
    Serial.println(F("║              8-in-1 MQTT Edition                       ║"));
    Serial.println(F("║                                                        ║"));
    Serial.println(F("║  Мониторинг параметров качества воды в реальном времени ║"));
    Serial.println(F("║                                                        ║"));
    Serial.println(F("║  Параметры: pH | ORP | TDS | EC | Соленость | Темп.   ║"));
    Serial.println(F("║                                                        ║"));
    Serial.println(F("║  Версия: 1.0.0                                         ║"));
    Serial.println(F("║  Дата: 2026-01-01                                      ║"));
    Serial.println(F("║  Лицензия: MIT                                         ║"));
    Serial.println(F("║                                                        ║"));
    Serial.println(F("╚════════════════════════════════════════════════════════╝"));
    Serial.println(F(""));
}

/**
 * Вывод информации о системе
 */
void printSystemInfo() {
    Serial.println(F("\n╔════════ ИНФОРМАЦИЯ О СИСТЕМЕ ════════╗"));
    Serial.printf("║ Модель чипа:  %-24s║\n", ESP.getChipModel());
    Serial.printf("║ Частота CPU:  %-24d║\n", ESP.getCpuFreqMHz());
    Serial.printf("║ Свободная RAM: %-23d║\n", ESP.getFreeHeap());
    Serial.printf("║ Размер Flash: %-24d║\n", ESP.getFlashChipSize());
    
    if (wifiManager.isConnected()) {
        Serial.printf("║ IP адрес:     %-24s║\n", wifiManager.getIPAddress().c_str());
        Serial.printf("║ MAC адрес:    %-24s║\n", wifiManager.getMacAddress().c_str());
    }
    
    Serial.println(F("╚═══════════════════════════════════════╝\n"));
}

/**
 * Периодический вывод статуса системы
 */
void printPeriodicStatus() {
    Serial.println(F("\n─────── СТАТУС СИСТЕМЫ ───────"));
    Serial.printf("WiFi:  %s\n", wifiManager.isConnected() ? "✓ Подключен" : "✗ Отключен");
    Serial.printf("MQTT:  %s\n", mqttHandler.isConnected() ? "✓ Подключен" : "✗ Отключен");
    
    if (wifiManager.isConnected()) {
        Serial.printf("RSSI:  %d dBm\n", wifiManager.getRSSI());
    }
    
    Serial.printf("Uptime: %lu сек\n", millis() / 1000);
    Serial.printf("Free Heap: %u байт\n", ESP.getFreeHeap());
    Serial.println(F("──────────────────────────────\n"));
}

