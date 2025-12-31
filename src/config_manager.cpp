/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация модуля управления конфигурацией
 * 
 * Загрузка и сохранение настроек в SPIFFS
 */

#include <Arduino.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include "../include/config.h"

// ============================================================================
// ФУНКЦИИ УПРАВЛЕНИЯ КОНФИГУРАЦИЕЙ
// ============================================================================

/**
 * Инициализация SPIFFS файловой системы
 * 
 * @return true если успешно, false при ошибке
 */
bool initFileSystem() {
    Serial.println(F("\n>>> Инициализация SPIFFS..."));
    
    if (!SPIFFS.begin(true)) {
        Serial.println(F("✗ ОШИБКА: Не удалось смонтировать SPIFFS"));
        return false;
    }
    
    // Вывод информации о файловой системе
    size_t totalBytes = SPIFFS.totalBytes();
    size_t usedBytes = SPIFFS.usedBytes();
    
    Serial.printf("✓ SPIFFS успешно смонтирован\n");
    Serial.printf("  Всего: %u байт\n", totalBytes);
    Serial.printf("  Использовано: %u байт (%.1f%%)\n", 
                  usedBytes, (usedBytes * 100.0 / totalBytes));
    
    return true;
}

/**
 * Загрузка конфигурации из SPIFFS
 * 
 * @param config Указатель на структуру конфигурации
 * @return true если успешно загружено, false если используются значения по умолчанию
 */
bool loadConfiguration(SystemConfig* config) {
    Serial.println(F("\n>>> Загрузка конфигурации..."));
    
    // Установка значений по умолчанию
    strcpy(config->mqttBroker, MQTT_BROKER);
    config->mqttPort = MQTT_PORT;
    strcpy(config->mqttUser, MQTT_USER);
    strcpy(config->mqttPassword, MQTT_PASSWORD);
    config->publishInterval = MQTT_PUBLISH_INTERVAL;
    config->sensorMode = SENSOR_MODE_AUTO;
    config->enableOTA = OTA_ENABLED;
    
    // Калибровочные коэффициенты по умолчанию
    config->phOffset = PH_CALIBRATION_OFFSET;
    config->phSlope = PH_CALIBRATION_SLOPE;
    config->orpOffset = ORP_CALIBRATION_OFFSET;
    config->tdsFactor = TDS_CALIBRATION_FACTOR;
    config->ecFactor = EC_CALIBRATION_FACTOR;
    
    // Попытка открыть файл конфигурации
    File configFile = SPIFFS.open(CONFIG_FILE, "r");
    if (!configFile) {
        Serial.println(F("  ! Файл конфигурации не найден"));
        Serial.println(F("  Используются значения по умолчанию"));
        return false;
    }
    
    // Чтение и парсинг JSON
    size_t size = configFile.size();
    if (size > CONFIG_MAX_SIZE) {
        Serial.println(F("  ! Файл конфигурации слишком большой"));
        configFile.close();
        return false;
    }
    
    StaticJsonDocument<CONFIG_MAX_SIZE> doc;
    DeserializationError error = deserializeJson(doc, configFile);
    configFile.close();
    
    if (error) {
        Serial.print(F("  ! Ошибка парсинга JSON: "));
        Serial.println(error.c_str());
        Serial.println(F("  Используются значения по умолчанию"));
        return false;
    }
    
    // Загрузка значений из JSON
    if (doc.containsKey("mqttBroker")) 
        strlcpy(config->mqttBroker, doc["mqttBroker"], sizeof(config->mqttBroker));
    if (doc.containsKey("mqttPort")) 
        config->mqttPort = doc["mqttPort"];
    if (doc.containsKey("mqttUser")) 
        strlcpy(config->mqttUser, doc["mqttUser"], sizeof(config->mqttUser));
    if (doc.containsKey("mqttPassword")) 
        strlcpy(config->mqttPassword, doc["mqttPassword"], sizeof(config->mqttPassword));
    if (doc.containsKey("publishInterval")) 
        config->publishInterval = doc["publishInterval"];
    if (doc.containsKey("sensorMode")) 
        config->sensorMode = (SensorMode)doc["sensorMode"].as<int>();
    if (doc.containsKey("enableOTA")) 
        config->enableOTA = doc["enableOTA"];
    
    // Калибровочные коэффициенты
    if (doc.containsKey("phOffset")) 
        config->phOffset = doc["phOffset"];
    if (doc.containsKey("phSlope")) 
        config->phSlope = doc["phSlope"];
    if (doc.containsKey("orpOffset")) 
        config->orpOffset = doc["orpOffset"];
    if (doc.containsKey("tdsFactor")) 
        config->tdsFactor = doc["tdsFactor"];
    if (doc.containsKey("ecFactor")) 
        config->ecFactor = doc["ecFactor"];
    
    Serial.println(F("✓ Конфигурация успешно загружена"));
    Serial.printf("  MQTT Брокер: %s:%d\n", config->mqttBroker, config->mqttPort);
    Serial.printf("  Интервал публикации: %d мс\n", config->publishInterval);
    Serial.printf("  Режим датчиков: %d\n", config->sensorMode);
    
    return true;
}

/**
 * Сохранение конфигурации в SPIFFS
 * 
 * @param config Указатель на структуру конфигурации
 * @return true если успешно сохранено, false при ошибке
 */
bool saveConfiguration(const SystemConfig* config) {
    Serial.println(F("\n>>> Сохранение конфигурации..."));
    
    // Создание JSON документа
    StaticJsonDocument<CONFIG_MAX_SIZE> doc;
    
    doc["mqttBroker"] = config->mqttBroker;
    doc["mqttPort"] = config->mqttPort;
    doc["mqttUser"] = config->mqttUser;
    doc["mqttPassword"] = config->mqttPassword;
    doc["publishInterval"] = config->publishInterval;
    doc["sensorMode"] = (int)config->sensorMode;
    doc["enableOTA"] = config->enableOTA;
    
    // Калибровочные коэффициенты
    doc["phOffset"] = config->phOffset;
    doc["phSlope"] = config->phSlope;
    doc["orpOffset"] = config->orpOffset;
    doc["tdsFactor"] = config->tdsFactor;
    doc["ecFactor"] = config->ecFactor;
    
    // Открытие файла для записи
    File configFile = SPIFFS.open(CONFIG_FILE, "w");
    if (!configFile) {
        Serial.println(F("✗ Не удалось открыть файл для записи"));
        return false;
    }
    
    // Запись JSON в файл
    if (serializeJson(doc, configFile) == 0) {
        Serial.println(F("✗ Не удалось записать JSON в файл"));
        configFile.close();
        return false;
    }
    
    configFile.close();
    Serial.println(F("✓ Конфигурация успешно сохранена"));
    
    return true;
}

/**
 * Сброс конфигурации к значениям по умолчанию
 * 
 * @return true если успешно, false при ошибке
 */
bool resetConfiguration() {
    Serial.println(F("\n>>> Сброс конфигурации..."));
    
    if (SPIFFS.exists(CONFIG_FILE)) {
        if (SPIFFS.remove(CONFIG_FILE)) {
            Serial.println(F("✓ Файл конфигурации удален"));
            return true;
        } else {
            Serial.println(F("✗ Не удалось удалить файл конфигурации"));
            return false;
        }
    }
    
    Serial.println(F("  ! Файл конфигурации не существует"));
    return true;
}

/**
 * Вывод текущей конфигурации в Serial
 * 
 * @param config Указатель на структуру конфигурации
 */
void printConfiguration(const SystemConfig* config) {
    Serial.println(F("\n=== ТЕКУЩАЯ КОНФИГУРАЦИЯ ==="));
    Serial.printf("MQTT Брокер: %s:%d\n", config->mqttBroker, config->mqttPort);
    Serial.printf("MQTT Пользователь: %s\n", config->mqttUser);
    Serial.printf("Интервал публикации: %d мс\n", config->publishInterval);
    Serial.printf("Режим датчиков: %d\n", config->sensorMode);
    Serial.printf("OTA включен: %s\n", config->enableOTA ? "Да" : "Нет");
    Serial.println(F("\nКалибровочные коэффициенты:"));
    Serial.printf("  pH Offset: %.3f, Slope: %.3f\n", config->phOffset, config->phSlope);
    Serial.printf("  ORP Offset: %.3f\n", config->orpOffset);
    Serial.printf("  TDS Factor: %.3f\n", config->tdsFactor);
    Serial.printf("  EC Factor: %.3f\n", config->ecFactor);
    Serial.println(F("============================\n"));
}

/**
 * Проверка целостности конфигурации
 * 
 * @param config Указатель на структуру конфигурации
 * @return true если конфигурация корректна
 */
bool validateConfiguration(const SystemConfig* config) {
    bool valid = true;
    
    if (strlen(config->mqttBroker) == 0) {
        Serial.println(F("✗ MQTT брокер не задан"));
        valid = false;
    }
    
    if (config->mqttPort < 1 || config->mqttPort > 65535) {
        Serial.println(F("✗ Некорректный порт MQTT"));
        valid = false;
    }
    
    if (config->publishInterval < 1000 || config->publishInterval > 3600000) {
        Serial.println(F("✗ Некорректный интервал публикации"));
        valid = false;
    }
    
    return valid;
}

