/**
 * ESP32 WQM-359 Water Quality Monitor
 * Модуль управления WiFi подключением
 * 
 * Использует WiFiManager для простой настройки
 * Автоматическое переподключение при потере связи
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include "config.h"

// ============================================================================
// КЛАСС УПРАВЛЕНИЯ WiFi
// ============================================================================

class WiFiConnectionManager {
private:
    bool connected;
    unsigned long lastCheckTime;
    unsigned long lastReconnectAttempt;
    int reconnectAttempts;
    WiFiManager wifiManager;
    
    // Приватные методы
    void printConnectionInfo();
    void blinkStatusLED(int times);
    
public:
    WiFiConnectionManager();
    
    // Инициализация и подключение
    bool begin();
    bool connectWithManager();
    bool connectWithCredentials(const char* ssid, const char* password);
    
    // Проверка состояния
    bool isConnected();
    void checkConnection();
    bool reconnect();
    
    // Получение информации
    String getIPAddress() const;
    int getRSSI() const;
    String getSSID() const;
    String getMacAddress() const;
    
    // Управление
    void disconnect();
    void resetSettings();
    
    // Callback для WiFiManager
    static void configModeCallback(WiFiManager *myWiFiManager);
};

// ============================================================================
// ГЛОБАЛЬНЫЕ ФУНКЦИИ-ПОМОЩНИКИ
// ============================================================================

// Проверка качества сигнала WiFi
inline String getSignalQuality(int rssi) {
    if (rssi > -50) return "Отличный";
    if (rssi > -60) return "Хороший";
    if (rssi > -70) return "Средний";
    if (rssi > -80) return "Слабый";
    return "Очень слабый";
}

// Преобразование RSSI в процент
inline int rssiToPercent(int rssi) {
    if (rssi >= -50) return 100;
    if (rssi <= -100) return 0;
    return 2 * (rssi + 100);
}

#endif // WIFI_MANAGER_H

