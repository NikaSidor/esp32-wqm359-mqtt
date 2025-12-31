/**
 * ESP32 WQM-359 Water Quality Monitor
 * Модуль MQTT клиента
 * 
 * Публикация данных датчиков в MQTT с QoS 1 и retain флагом
 * Автоматическое переподключение
 */

#ifndef MQTT_HANDLER_H
#define MQTT_HANDLER_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

// ============================================================================
// КЛАСС MQTT КЛИЕНТА
// ============================================================================

class MQTTHandler {
private:
    WiFiClient espClient;
    PubSubClient mqttClient;
    
    char broker[64];
    int port;
    char user[32];
    char password[64];
    bool connected;
    
    unsigned long lastReconnectAttempt;
    int reconnectAttempts;
    unsigned long reconnectDelay;
    
    // Callback функция для входящих сообщений
    static void messageCallback(char* topic, byte* payload, unsigned int length);
    
    // Приватные методы
    bool attemptConnection();
    void calculateReconnectDelay();
    
public:
    MQTTHandler();
    
    // Инициализация и настройка
    void begin(const char* mqttBroker, int mqttPort, const char* mqttUser, const char* mqttPassword);
    void setServer(const char* mqttBroker, int mqttPort);
    void setCredentials(const char* mqttUser, const char* mqttPassword);
    
    // Подключение и отключение
    bool connect();
    void disconnect();
    bool reconnect();
    
    // Проверка состояния
    bool isConnected();
    void loop();
    int getState() const;
    String getStateDescription() const;
    
    // Публикация данных
    bool publishSensorData(const char* topic, const char* sensorName, float value, const char* unit, unsigned long timestamp);
    bool publishJSON(const char* topic, const char* jsonString, bool retain = MQTT_RETAIN);
    bool publishStatus(const char* status);
    
    // Подписка (для будущего функционала управления)
    bool subscribe(const char* topic);
    bool unsubscribe(const char* topic);
};

// ============================================================================
// ФУНКЦИИ-ПОМОЩНИКИ
// ============================================================================

// Создание JSON сообщения для датчика
String createSensorJSON(const char* sensorName, float value, const char* unit, unsigned long timestamp);

// Создание JSON сообщения статуса системы
String createStatusJSON(bool wifiConnected, bool mqttConnected, int rssi, const String& ipAddress, unsigned long uptime, size_t freeHeap);

// Получение описания кода ошибки MQTT
inline String getMQTTErrorDescription(int errorCode) {
    switch (errorCode) {
        case -4: return "MQTT_CONNECTION_TIMEOUT";
        case -3: return "MQTT_CONNECTION_LOST";
        case -2: return "MQTT_CONNECT_FAILED";
        case -1: return "MQTT_DISCONNECTED";
        case 0:  return "MQTT_CONNECTED";
        case 1:  return "MQTT_BAD_PROTOCOL";
        case 2:  return "MQTT_BAD_CLIENT_ID";
        case 3:  return "MQTT_UNAVAILABLE";
        case 4:  return "MQTT_BAD_CREDENTIALS";
        case 5:  return "MQTT_UNAUTHORIZED";
        default: return "UNKNOWN_ERROR";
    }
}

#endif // MQTT_HANDLER_H

