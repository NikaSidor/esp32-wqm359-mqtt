/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация MQTT клиента
 */

#include "../include/mqtt_handler.h"

// ============================================================================
// КОНСТРУКТОР
// ============================================================================

MQTTHandler::MQTTHandler() 
    : mqttClient(espClient),
      port(MQTT_PORT),
      connected(false),
      lastReconnectAttempt(0),
      reconnectAttempts(0),
      reconnectDelay(5000) {
    
    strcpy(broker, MQTT_BROKER);
    strcpy(user, MQTT_USER);
    strcpy(password, MQTT_PASSWORD);
}

// ============================================================================
// ИНИЦИАЛИЗАЦИЯ И НАСТРОЙКА
// ============================================================================

void MQTTHandler::begin(const char* mqttBroker, int mqttPort, 
                        const char* mqttUser, const char* mqttPassword) {
    Serial.println(F("\n>>> Инициализация MQTT клиента..."));
    
    setServer(mqttBroker, mqttPort);
    setCredentials(mqttUser, mqttPassword);
    
    mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    mqttClient.setCallback(messageCallback);
    
    Serial.printf("  Брокер: %s:%d\n", broker, port);
    Serial.printf("  Пользователь: %s\n", user);
}

void MQTTHandler::setServer(const char* mqttBroker, int mqttPort) {
    strlcpy(broker, mqttBroker, sizeof(broker));
    port = mqttPort;
    mqttClient.setServer(broker, port);
}

void MQTTHandler::setCredentials(const char* mqttUser, const char* mqttPassword) {
    strlcpy(user, mqttUser, sizeof(user));
    strlcpy(password, mqttPassword, sizeof(password));
}

// ============================================================================
// ПОДКЛЮЧЕНИЕ И ОТКЛЮЧЕНИЕ
// ============================================================================

bool MQTTHandler::connect() {
    return attemptConnection();
}

void MQTTHandler::disconnect() {
    if (mqttClient.connected()) {
        // Публикуем статус offline перед отключением
        publishStatus("offline");
        mqttClient.disconnect();
    }
    connected = false;
}

bool MQTTHandler::reconnect() {
    unsigned long currentMillis = millis();
    
    // Проверка задержки между попытками
    if (currentMillis - lastReconnectAttempt < reconnectDelay) {
        return false;
    }
    
    lastReconnectAttempt = currentMillis;
    reconnectAttempts++;
    
    Serial.printf("\n>>> Попытка подключения к MQTT #%d...\n", reconnectAttempts);
    
    bool result = attemptConnection();
    
    if (result) {
        reconnectAttempts = 0;
        reconnectDelay = 5000;
    } else {
        calculateReconnectDelay();
    }
    
    return result;
}

bool MQTTHandler::attemptConnection() {
    if (!WiFi.isConnected()) {
        Serial.println(F("  ! WiFi не подключен"));
        return false;
    }
    
    Serial.print(F("  Подключение к MQTT брокеру... "));
    
    // Попытка подключения с учетными данными
    bool result = mqttClient.connect(MQTT_CLIENT_ID, user, password);
    
    if (result) {
        connected = true;
        Serial.println(F("✓ Успешно!"));
        
        // Публикация статуса онлайн
        publishStatus("online");
        
        // Подписка на топики управления (опционально)
        // subscribe("water_monitor/control/#");
        
    } else {
        connected = false;
        int state = mqttClient.state();
        Serial.printf("✗ Ошибка [%d]: %s\n", 
                     state, getMQTTErrorDescription(state).c_str());
    }
    
    return result;
}

void MQTTHandler::calculateReconnectDelay() {
    // Экспоненциальная задержка с максимумом 60 секунд
    reconnectDelay = min(reconnectDelay * 2, 60000UL);
    Serial.printf("  Следующая попытка через %lu мс\n", reconnectDelay);
}

// ============================================================================
// ПРОВЕРКА СОСТОЯНИЯ
// ============================================================================

bool MQTTHandler::isConnected() {
    bool current = mqttClient.connected();
    if (current != connected) {
        connected = current;
        if (!connected) {
            Serial.println(F("\n✗ MQTT соединение потеряно"));
        }
    }
    return connected;
}

void MQTTHandler::loop() {
    if (mqttClient.connected()) {
        mqttClient.loop();
    }
}

int MQTTHandler::getState() const {
    return mqttClient.state();
}

String MQTTHandler::getStateDescription() const {
    return getMQTTErrorDescription(getState());
}

// ============================================================================
// ПУБЛИКАЦИЯ ДАННЫХ
// ============================================================================

bool MQTTHandler::publishSensorData(const char* topic, const char* sensorName, 
                                    float value, const char* unit, 
                                    unsigned long timestamp) {
    if (!connected) {
        return false;
    }
    
    // Создание JSON сообщения
    String json = createSensorJSON(sensorName, value, unit, timestamp);
    
    // Публикация с QoS и retain
    bool result = mqttClient.publish(topic, json.c_str(), MQTT_RETAIN);
    
    if (result) {
        Serial.printf("  ✓ %s: %.2f %s\n", sensorName, value, unit);
    } else {
        Serial.printf("  ✗ Не удалось опубликовать %s\n", sensorName);
    }
    
    return result;
}

bool MQTTHandler::publishJSON(const char* topic, const char* jsonString, bool retain) {
    if (!connected) {
        return false;
    }
    
    return mqttClient.publish(topic, jsonString, retain);
}

bool MQTTHandler::publishStatus(const char* status) {
    StaticJsonDocument<128> doc;
    doc["status"] = status;
    doc["timestamp"] = time(nullptr);
    doc["device_id"] = MQTT_CLIENT_ID;
    
    char jsonBuffer[128];
    serializeJson(doc, jsonBuffer);
    
    return publishJSON(TOPIC_STATUS, jsonBuffer, true);
}

// ============================================================================
// ПОДПИСКА
// ============================================================================

bool MQTTHandler::subscribe(const char* topic) {
    if (!connected) {
        return false;
    }
    
    bool result = mqttClient.subscribe(topic, MQTT_QOS);
    
    if (result) {
        Serial.printf("✓ Подписка на топик: %s\n", topic);
    } else {
        Serial.printf("✗ Не удалось подписаться на: %s\n", topic);
    }
    
    return result;
}

bool MQTTHandler::unsubscribe(const char* topic) {
    if (!connected) {
        return false;
    }
    
    return mqttClient.unsubscribe(topic);
}

// ============================================================================
// CALLBACK ФУНКЦИИ
// ============================================================================

void MQTTHandler::messageCallback(char* topic, byte* payload, unsigned int length) {
    Serial.print(F("\n>>> Получено MQTT сообщение ["));
    Serial.print(topic);
    Serial.print(F("]: "));
    
    // Вывод полезной нагрузки
    for (unsigned int i = 0; i < length; i++) {
        Serial.print((char)payload[i]);
    }
    Serial.println();
    
    // Здесь можно добавить обработку команд управления
    // Например, калибровка, изменение интервалов и т.д.
}

// ============================================================================
// ФУНКЦИИ-ПОМОЩНИКИ
// ============================================================================

String createSensorJSON(const char* sensorName, float value, 
                       const char* unit, unsigned long timestamp) {
    StaticJsonDocument<256> doc;
    
    doc["timestamp"] = timestamp;
    doc["sensor"] = sensorName;
    doc["value"] = round(value * 100) / 100.0;  // Округление до 2 знаков
    doc["unit"] = unit;
    doc["device_id"] = MQTT_CLIENT_ID;
    
    String output;
    serializeJson(doc, output);
    return output;
}

String createStatusJSON(bool wifiConnected, bool mqttConnected, 
                       int rssi, const String& ipAddress, 
                       unsigned long uptime, size_t freeHeap) {
    StaticJsonDocument<512> doc;
    
    doc["wifi_connected"] = wifiConnected;
    doc["mqtt_connected"] = mqttConnected;
    doc["wifi_rssi"] = rssi;
    doc["ip_address"] = ipAddress;
    doc["uptime"] = uptime;
    doc["free_heap"] = freeHeap;
    doc["timestamp"] = time(nullptr);
    doc["device_id"] = MQTT_CLIENT_ID;
    
    String output;
    serializeJson(doc, output);
    return output;
}

