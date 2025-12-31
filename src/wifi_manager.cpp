/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация модуля управления WiFi
 */

#include "../include/wifi_manager.h"

// ============================================================================
// КОНСТРУКТОР
// ============================================================================

WiFiConnectionManager::WiFiConnectionManager() 
    : connected(false),
      lastCheckTime(0),
      lastReconnectAttempt(0),
      reconnectAttempts(0) {
}

// ============================================================================
// ИНИЦИАЛИЗАЦИЯ И ПОДКЛЮЧЕНИЕ
// ============================================================================

bool WiFiConnectionManager::begin() {
    Serial.println(F("\n>>> Инициализация WiFi..."));
    
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    
    // Попытка подключения с WiFiManager
    if (!connectWithManager()) {
        Serial.println(F("  ! WiFiManager не сработал"));
        Serial.println(F("  Пробуем жестко заданные учетные данные..."));
        return connectWithCredentials(WIFI_SSID, WIFI_PASSWORD);
    }
    
    return true;
}

bool WiFiConnectionManager::connectWithManager() {
    wifiManager.setConfigPortalTimeout(WIFI_CONFIG_TIMEOUT);
    wifiManager.setAPCallback(configModeCallback);
    
    // Попытка автоподключения
    bool result = wifiManager.autoConnect(WIFI_AP_NAME, WIFI_AP_PASSWORD);
    
    if (result) {
        connected = true;
        printConnectionInfo();
        blinkStatusLED(3);
        return true;
    }
    
    return false;
}

bool WiFiConnectionManager::connectWithCredentials(const char* ssid, const char* password) {
    Serial.printf("  Подключение к: %s\n", ssid);
    
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();
    
    if (WiFi.status() == WL_CONNECTED) {
        connected = true;
        printConnectionInfo();
        blinkStatusLED(3);
        return true;
    }
    
    Serial.println(F("✗ Не удалось подключиться к WiFi"));
    connected = false;
    return false;
}

// ============================================================================
// ПРОВЕРКА СОСТОЯНИЯ
// ============================================================================

bool WiFiConnectionManager::isConnected() {
    return (WiFi.status() == WL_CONNECTED);
}

void WiFiConnectionManager::checkConnection() {
    bool currentStatus = isConnected();
    
    if (currentStatus != connected) {
        if (currentStatus) {
            // Восстановлено подключение
            connected = true;
            Serial.println(F("\n✓ WiFi подключение восстановлено"));
            printConnectionInfo();
            reconnectAttempts = 0;
        } else {
            // Потеряно подключение
            connected = false;
            Serial.println(F("\n✗ WiFi подключение потеряно"));
        }
    }
    
    // Попытка переподключения если отключены
    if (!connected) {
        unsigned long currentMillis = millis();
        if (currentMillis - lastReconnectAttempt >= WIFI_RECONNECT_INTERVAL) {
            lastReconnectAttempt = currentMillis;
            reconnect();
        }
    }
}

bool WiFiConnectionManager::reconnect() {
    if (isConnected()) {
        connected = true;
        return true;
    }
    
    reconnectAttempts++;
    Serial.printf("\n>>> Попытка переподключения WiFi #%d...\n", reconnectAttempts);
    
    WiFi.disconnect();
    delay(100);
    WiFi.reconnect();
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();
    
    if (WiFi.status() == WL_CONNECTED) {
        connected = true;
        reconnectAttempts = 0;
        Serial.println(F("✓ WiFi успешно переподключен!"));
        printConnectionInfo();
        return true;
    }
    
    Serial.println(F("✗ Переподключение не удалось"));
    return false;
}

// ============================================================================
// ПОЛУЧЕНИЕ ИНФОРМАЦИИ
// ============================================================================

String WiFiConnectionManager::getIPAddress() const {
    return WiFi.localIP().toString();
}

int WiFiConnectionManager::getRSSI() const {
    return WiFi.RSSI();
}

String WiFiConnectionManager::getSSID() const {
    return WiFi.SSID();
}

String WiFiConnectionManager::getMacAddress() const {
    return WiFi.macAddress();
}

// ============================================================================
// УПРАВЛЕНИЕ
// ============================================================================

void WiFiConnectionManager::disconnect() {
    Serial.println(F("\n>>> Отключение от WiFi..."));
    WiFi.disconnect();
    connected = false;
}

void WiFiConnectionManager::resetSettings() {
    Serial.println(F("\n>>> Сброс настроек WiFi..."));
    wifiManager.resetSettings();
    Serial.println(F("✓ Настройки сброшены"));
}

// ============================================================================
// CALLBACK И ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================================

void WiFiConnectionManager::configModeCallback(WiFiManager *myWiFiManager) {
    Serial.println(F("\n>>> Режим конфигурации WiFi"));
    Serial.print(F("  AP SSID: "));
    Serial.println(myWiFiManager->getConfigPortalSSID());
    Serial.print(F("  AP IP: "));
    Serial.println(WiFi.softAPIP());
    Serial.println(F("  Подключитесь к AP для настройки"));
}

void WiFiConnectionManager::printConnectionInfo() {
    Serial.println(F("\n=== ИНФОРМАЦИЯ О WiFi ПОДКЛЮЧЕНИИ ==="));
    Serial.printf("SSID: %s\n", getSSID().c_str());
    Serial.printf("IP адрес: %s\n", getIPAddress().c_str());
    Serial.printf("MAC адрес: %s\n", getMacAddress().c_str());
    Serial.printf("Сила сигнала: %d dBm (%s)\n", getRSSI(), getSignalQuality(getRSSI()).c_str());
    Serial.printf("Шлюз: %s\n", WiFi.gatewayIP().toString().c_str());
    Serial.printf("DNS: %s\n", WiFi.dnsIP().toString().c_str());
    Serial.println(F("====================================\n"));
}

void WiFiConnectionManager::blinkStatusLED(int times) {
    pinMode(LED_BUILTIN, OUTPUT);
    for (int i = 0; i < times; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(LED_BLINK_DURATION);
        digitalWrite(LED_BUILTIN, LOW);
        delay(LED_BLINK_DURATION);
    }
}

