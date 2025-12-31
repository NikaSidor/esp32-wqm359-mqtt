/**
 * ESP32 WQM-359 Water Quality Monitor
 * Модуль веб-сервера
 * 
 * Предоставляет веб-интерфейс для мониторинга и настройки
 * Страницы: главная, конфигурация, калибровка, статус API
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "config.h"

// Предварительное объявление классов
class SensorManager;
class MQTTHandler;
class WiFiConnectionManager;

// ============================================================================
// КЛАСС ВЕБ-СЕРВЕРА
// ============================================================================

class WebServerManager {
private:
    WebServer server;
    
    // Указатели на другие модули (для получения данных)
    SensorManager* sensors;
    MQTTHandler* mqtt;
    WiFiConnectionManager* wifi;
    SystemConfig* config;
    
    // Обработчики страниц
    void handleRoot();
    void handleConfig();
    void handleSaveConfig();
    void handleCalibration();
    void handleCalibrateAction();
    void handleStatus();
    void handleRestart();
    void handleNotFound();
    
    // Генерация HTML страниц
    String generatePageHeader(const String& title);
    String generatePageFooter();
    String generateNavigationMenu();
    String generateCSS();
    
    String generateHomePage();
    String generateConfigPage();
    String generateCalibrationPage();
    String generateStatusJSON();
    
public:
    WebServerManager();
    
    // Инициализация
    void begin(SensorManager* sensorMgr, MQTTHandler* mqttHandler, 
               WiFiConnectionManager* wifiMgr, SystemConfig* cfg);
    
    // Основной цикл обработки
    void handleClient();
    
    // Управление сервером
    void stop();
};

// ============================================================================
// HTML ШАБЛОНЫ И СТИЛИ
// ============================================================================

// CSS стили для всех страниц
const char CSS_STYLES[] PROGMEM = R"CSS(
body {
    font-family: Arial, Helvetica, sans-serif;
    margin: 0;
    padding: 20px;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    min-height: 100vh;
}
.container {
    max-width: 900px;
    margin: 0 auto;
    background: white;
    padding: 30px;
    border-radius: 15px;
    box-shadow: 0 10px 40px rgba(0,0,0,0.2);
}
h1 {
    color: #333;
    text-align: center;
    margin-bottom: 10px;
    font-size: 2em;
}
h2 {
    color: #555;
    border-bottom: 3px solid #667eea;
    padding-bottom: 10px;
    margin-top: 30px;
}
.nav-menu {
    display: flex;
    justify-content: center;
    gap: 10px;
    margin: 20px 0;
    flex-wrap: wrap;
}
.nav-menu button {
    background: #667eea;
    color: white;
    border: none;
    padding: 10px 20px;
    border-radius: 8px;
    cursor: pointer;
    font-size: 14px;
    transition: all 0.3s;
}
.nav-menu button:hover {
    background: #5568d3;
    transform: translateY(-2px);
    box-shadow: 0 4px 12px rgba(102, 126, 234, 0.4);
}
.sensor-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 20px;
    margin: 25px 0;
}
.sensor-card {
    background: linear-gradient(135deg, #f5f7fa 0%, #c3cfe2 100%);
    padding: 20px;
    border-radius: 12px;
    border-left: 5px solid #667eea;
    transition: transform 0.3s;
}
.sensor-card:hover {
    transform: translateY(-5px);
    box-shadow: 0 8px 20px rgba(0,0,0,0.1);
}
.sensor-label {
    color: #666;
    font-size: 14px;
    font-weight: bold;
    text-transform: uppercase;
    margin-bottom: 8px;
}
.sensor-value {
    font-size: 32px;
    font-weight: bold;
    color: #667eea;
    margin: 5px 0;
}
.sensor-unit {
    color: #888;
    font-size: 16px;
}
.status-badge {
    display: inline-block;
    padding: 8px 16px;
    border-radius: 20px;
    font-weight: bold;
    margin: 5px;
}
.status-online {
    background: #d4edda;
    color: #155724;
}
.status-offline {
    background: #f8d7da;
    color: #721c24;
}
.form-group {
    margin: 20px 0;
}
label {
    display: block;
    margin: 12px 0 5px;
    color: #555;
    font-weight: bold;
}
input, select {
    width: 100%;
    padding: 12px;
    margin-bottom: 15px;
    border: 2px solid #ddd;
    border-radius: 8px;
    box-sizing: border-box;
    font-size: 14px;
    transition: border-color 0.3s;
}
input:focus, select:focus {
    outline: none;
    border-color: #667eea;
}
button[type="submit"] {
    background: #667eea;
    color: white;
    border: none;
    padding: 14px 28px;
    border-radius: 8px;
    cursor: pointer;
    width: 100%;
    font-size: 16px;
    font-weight: bold;
    transition: all 0.3s;
}
button[type="submit"]:hover {
    background: #5568d3;
    transform: translateY(-2px);
    box-shadow: 0 6px 16px rgba(102, 126, 234, 0.4);
}
.alert {
    padding: 15px;
    margin: 15px 0;
    border-radius: 8px;
}
.alert-success {
    background: #d4edda;
    color: #155724;
    border-left: 4px solid #28a745;
}
.alert-info {
    background: #d1ecf1;
    color: #0c5460;
    border-left: 4px solid #17a2b8;
}
.footer {
    text-align: center;
    margin-top: 30px;
    padding-top: 20px;
    border-top: 2px solid #eee;
    color: #999;
    font-size: 14px;
}
@media (max-width: 600px) {
    .container {
        padding: 15px;
    }
    .sensor-grid {
        grid-template-columns: 1fr;
    }
}
)CSS";

#endif // WEB_SERVER_H

