/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация OTA (Over-The-Air) обновлений
 */

#include <Arduino.h>
#include <ArduinoOTA.h>
#include "../include/config.h"

// Предварительное объявление (для отключения MQTT)
extern void disconnectMQTT();

// ============================================================================
// ИНИЦИАЛИЗАЦИЯ OTA
// ============================================================================

/**
 * Настройка OTA обновлений
 * 
 * @return true если успешно инициализировано
 */
bool setupOTA() {
    Serial.println(F("\n>>> Настройка OTA обновлений..."));
    
    // Установка hostname
    ArduinoOTA.setHostname(OTA_HOSTNAME);
    
    // Установка пароля для защиты
    ArduinoOTA.setPassword(OTA_PASSWORD);
    
    // Установка порта (по умолчанию 3232)
    ArduinoOTA.setPort(OTA_PORT);
    
    // Callback при старте обновления
    ArduinoOTA.onStart([]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH) {
            type = "sketch";
        } else {  // U_SPIFFS
            type = "filesystem";
        }
        
        Serial.println("\n>>> OTA обновление начато: " + type);
        
        // Отключение MQTT для освобождения ресурсов
        disconnectMQTT();
        
        // Мигание LED для индикации
        pinMode(LED_BUILTIN, OUTPUT);
        digitalWrite(LED_BUILTIN, HIGH);
    });
    
    // Callback при завершении обновления
    ArduinoOTA.onEnd([]() {
        digitalWrite(LED_BUILTIN, LOW);
        Serial.println(F("\n>>> OTA обновление завершено!"));
        Serial.println(F("  Перезагрузка..."));
    });
    
    // Callback для отображения прогресса
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        unsigned int percent = (progress * 100) / total;
        
        // Вывод прогресса каждые 10%
        static unsigned int lastPercent = 0;
        if (percent / 10 != lastPercent / 10) {
            Serial.printf("  Прогресс: %u%%\n", percent);
            lastPercent = percent;
        }
        
        // Мигание LED
        static unsigned long lastBlink = 0;
        if (millis() - lastBlink > 200) {
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            lastBlink = millis();
        }
    });
    
    // Callback при ошибке
    ArduinoOTA.onError([](ota_error_t error) {
        digitalWrite(LED_BUILTIN, LOW);
        
        Serial.printf("✗ OTA Ошибка [%u]: ", error);
        
        switch (error) {
            case OTA_AUTH_ERROR:
                Serial.println(F("Ошибка аутентификации"));
                Serial.println(F("  Проверьте пароль OTA"));
                break;
            case OTA_BEGIN_ERROR:
                Serial.println(F("Ошибка начала обновления"));
                Serial.println(F("  Недостаточно места или поврежденная прошивка"));
                break;
            case OTA_CONNECT_ERROR:
                Serial.println(F("Ошибка подключения"));
                Serial.println(F("  Проверьте сетевое соединение"));
                break;
            case OTA_RECEIVE_ERROR:
                Serial.println(F("Ошибка приема данных"));
                Serial.println(F("  Прервано соединение во время загрузки"));
                break;
            case OTA_END_ERROR:
                Serial.println(F("Ошибка завершения"));
                Serial.println(F("  Поврежденные данные прошивки"));
                break;
            default:
                Serial.println(F("Неизвестная ошибка"));
        }
    });
    
    // Запуск OTA сервиса
    ArduinoOTA.begin();
    
    Serial.println(F("✓ OTA обновления включены"));
    Serial.printf("  Hostname: %s\n", OTA_HOSTNAME);
    Serial.printf("  Порт: %d\n", OTA_PORT);
    Serial.println(F("  ВАЖНО: Смените пароль OTA в config.h!"));
    
    return true;
}

/**
 * Обработка OTA запросов (вызывать в loop)
 */
void handleOTA() {
    ArduinoOTA.handle();
}

/**
 * Проверка доступности OTA обновления
 * 
 * @return true если OTA готово к использованию
 */
bool isOTAReady() {
    return WiFi.isConnected();
}

/**
 * Вывод инструкций по использованию OTA
 */
void printOTAInstructions() {
    Serial.println(F("\n=== ИНСТРУКЦИИ ПО OTA ОБНОВЛЕНИЮ ==="));
    Serial.println(F(""));
    Serial.println(F("Метод 1: PlatformIO"));
    Serial.println(F("1. Добавьте в platformio.ini:"));
    Serial.println(F("   [env:esp32dev_ota]"));
    Serial.println(F("   extends = env:esp32dev"));
    Serial.println(F("   upload_protocol = espota"));
    Serial.printf( "   upload_port = %s\n", WiFi.localIP().toString().c_str());
    Serial.println(F("   upload_flags = "));
    Serial.printf( "       --auth=%s\n", OTA_PASSWORD);
    Serial.println(F(""));
    Serial.println(F("2. Загрузите: pio run -e esp32dev_ota --target upload"));
    Serial.println(F(""));
    Serial.println(F("Метод 2: Arduino IDE"));
    Serial.println(F("1. Инструменты → Порт → Network ports"));
    Serial.printf( "2. Выберите: %s at %s\n", OTA_HOSTNAME, WiFi.localIP().toString().c_str());
    Serial.println(F("3. Нажмите Загрузить"));
    Serial.println(F(""));
    Serial.println(F("====================================\n"));
}

/**
 * Отключение OTA (для экономии ресурсов)
 */
void disableOTA() {
    Serial.println(F(">>> OTA обновления отключены"));
    ArduinoOTA.end();
}

