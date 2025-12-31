/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация веб-сервера
 */

#include "../include/web_server.h"
#include "../include/sensors.h"
#include "../include/mqtt_handler.h"
#include "../include/wifi_manager.h"

// Объявление внешних функций
extern bool saveConfiguration(const SystemConfig* config);

// ============================================================================
// КОНСТРУКТОР
// ============================================================================

WebServerManager::WebServerManager() : server(WEB_SERVER_PORT) {
    sensors = nullptr;
    mqtt = nullptr;
    wifi = nullptr;
    config = nullptr;
}

// ============================================================================
// ИНИЦИАЛИЗАЦИЯ
// ============================================================================

void WebServerManager::begin(SensorManager* sensorMgr, MQTTHandler* mqttHandler,
                             WiFiConnectionManager* wifiMgr, SystemConfig* cfg) {
    Serial.println(F("\n>>> Запуск веб-сервера..."));
    
    sensors = sensorMgr;
    mqtt = mqttHandler;
    wifi = wifiMgr;
    config = cfg;
    
    // Регистрация обработчиков маршрутов
    server.on("/", [this]() { this->handleRoot(); });
    server.on("/config", [this]() { this->handleConfig(); });
    server.on("/save", HTTP_POST, [this]() { this->handleSaveConfig(); });
    server.on("/calibration", [this]() { this->handleCalibration(); });
    server.on("/calibrate", HTTP_POST, [this]() { this->handleCalibrateAction(); });
    server.on("/status", [this]() { this->handleStatus(); });
    server.on("/restart", [this]() { this->handleRestart(); });
    server.onNotFound([this]() { this->handleNotFound(); });
    
    server.begin();
    Serial.printf("✓ Веб-сервер запущен на порту %d\n", WEB_SERVER_PORT);
    Serial.printf("  Доступ: http://%s/\n", WiFi.localIP().toString().c_str());
}

void WebServerManager::handleClient() {
    server.handleClient();
}

void WebServerManager::stop() {
    server.stop();
}

// ============================================================================
// ОБРАБОТЧИКИ СТРАНИЦ
// ============================================================================

void WebServerManager::handleRoot() {
    String html = generateHomePage();
    server.send(200, "text/html", html);
}

void WebServerManager::handleConfig() {
    String html = generateConfigPage();
    server.send(200, "text/html", html);
}

void WebServerManager::handleSaveConfig() {
    // Обработка формы конфигурации
    if (server.hasArg("mqttBroker")) {
        strlcpy(config->mqttBroker, server.arg("mqttBroker").c_str(), sizeof(config->mqttBroker));
    }
    if (server.hasArg("mqttPort")) {
        config->mqttPort = server.arg("mqttPort").toInt();
    }
    if (server.hasArg("mqttUser")) {
        strlcpy(config->mqttUser, server.arg("mqttUser").c_str(), sizeof(config->mqttUser));
    }
    if (server.hasArg("mqttPassword")) {
        strlcpy(config->mqttPassword, server.arg("mqttPassword").c_str(), sizeof(config->mqttPassword));
    }
    if (server.hasArg("publishInterval")) {
        config->publishInterval = server.arg("publishInterval").toInt();
    }
    if (server.hasArg("sensorMode")) {
        config->sensorMode = (SensorMode)server.arg("sensorMode").toInt();
    }
    
    // Сохранение конфигурации
    saveConfiguration(config);
    
    // Страница подтверждения
    String html = generatePageHeader("Конфигурация сохранена");
    html += F("<div class='alert alert-success'>");
    html += F("<h2>✓ Конфигурация успешно сохранена!</h2>");
    html += F("<p>Настройки будут применены после перезагрузки устройства.</p>");
    html += F("</div>");
    html += F("<div style='text-align:center;margin-top:20px;'>");
    html += F("<button onclick=\"location.href='/'\">Вернуться на главную</button>");
    html += F("<button onclick=\"location.href='/restart'\">Перезагрузить сейчас</button>");
    html += F("</div>");
    html += generatePageFooter();
    
    server.send(200, "text/html", html);
}

void WebServerManager::handleCalibration() {
    String html = generateCalibrationPage();
    server.send(200, "text/html", html);
}

void WebServerManager::handleCalibrateAction() {
    String result = "Калибровка выполнена";
    
    if (server.hasArg("sensor") && server.hasArg("value")) {
        String sensor = server.arg("sensor");
        float value = server.arg("value").toFloat();
        
        if (sensor == "ph") {
            sensors->calibratePH(value);
            config->phOffset = value - sensors->getPH();
        } else if (sensor == "orp") {
            sensors->calibrateORP(value);
            config->orpOffset = value - sensors->getORP();
        } else if (sensor == "tds") {
            sensors->calibrateTDS(value);
        }
        
        saveConfiguration(config);
    }
    
    server.send(200, "text/plain", result);
}

void WebServerManager::handleStatus() {
    String json = generateStatusJSON();
    server.send(200, "application/json", json);
}

void WebServerManager::handleRestart() {
    String html = generatePageHeader("Перезагрузка");
    html += F("<div class='alert alert-info'>");
    html += F("<h2>🔄 Устройство перезагружается...</h2>");
    html += F("<p>Пожалуйста, подождите 10-15 секунд.</p>");
    html += F("</div>");
    html += F("<script>setTimeout(function(){location.href='/'},15000)</script>");
    html += generatePageFooter();
    
    server.send(200, "text/html", html);
    
    delay(1000);
    ESP.restart();
}

void WebServerManager::handleNotFound() {
    String html = generatePageHeader("404 - Не найдено");
    html += F("<div class='alert alert-info'>");
    html += F("<h2>❌ 404 - Страница не найдена</h2>");
    html += F("<p>Запрошенная страница не существует.</p>");
    html += F("</div>");
    html += F("<div style='text-align:center;'>");
    html += F("<button onclick=\"location.href='/'\">Вернуться на главную</button>");
    html += F("</div>");
    html += generatePageFooter();
    
    server.send(404, "text/html", html);
}

// ============================================================================
// ГЕНЕРАЦИЯ HTML СТРАНИЦ
// ============================================================================

String WebServerManager::generatePageHeader(const String& title) {
    String html = F("<!DOCTYPE html><html lang='ru'><head>");
    html += F("<meta charset='UTF-8'>");
    html += F("<meta name='viewport' content='width=device-width,initial-scale=1.0'>");
    html += F("<title>");
    html += title;
    html += F(" - WQM-359</title>");
    html += F("<style>");
    html += FPSTR(CSS_STYLES);
    html += F("</style></head><body>");
    html += F("<div class='container'>");
    html += F("<h1>🌊 WQM-359 Monitor</h1>");
    html += generateNavigationMenu();
    return html;
}

String WebServerManager::generatePageFooter() {
    String html = F("<div class='footer'>");
    html += F("ESP32 WQM-359 Water Quality Monitor | ");
    html += F("Uptime: ");
    html += String(millis() / 1000);
    html += F(" сек | Free Heap: ");
    html += String(ESP.getFreeHeap());
    html += F(" bytes");
    html += F("</div></div></body></html>");
    return html;
}

String WebServerManager::generateNavigationMenu() {
    String html = F("<div class='nav-menu'>");
    html += F("<button onclick=\"location.href='/'\">Главная</button>");
    html += F("<button onclick=\"location.href='/config'\">Настройки</button>");
    html += F("<button onclick=\"location.href='/calibration'\">Калибровка</button>");
    html += F("<button onclick=\"location.href='/status'\">API</button>");
    html += F("<button onclick=\"location.href='/restart'\">Перезагрузка</button>");
    html += F("</div>");
    return html;
}

String WebServerManager::generateHomePage() {
    String html = generatePageHeader("Главная");
    
    // Статус системы
    html += F("<h2>Статус системы</h2>");
    html += F("<div style='display:flex;gap:10px;flex-wrap:wrap;'>");
    
    if (wifi && wifi->isConnected()) {
        html += F("<span class='status-badge status-online'>WiFi: Подключен</span>");
    } else {
        html += F("<span class='status-badge status-offline'>WiFi: Отключен</span>");
    }
    
    if (mqtt && mqtt->isConnected()) {
        html += F("<span class='status-badge status-online'>MQTT: Подключен</span>");
    } else {
        html += F("<span class='status-badge status-offline'>MQTT: Отключен</span>");
    }
    
    html += F("</div>");
    
    // Показания датчиков
    if (sensors && sensors->isDataValid()) {
        html += F("<h2>Параметры воды</h2>");
        html += F("<div class='sensor-grid'>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>pH</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getPH(), 2);
        html += F("</div></div>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>ORP</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getORP(), 1);
        html += F("</div><div class='sensor-unit'>мВ</div></div>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>TDS</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getTDS(), 1);
        html += F("</div><div class='sensor-unit'>ppm</div></div>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>EC</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getEC(), 1);
        html += F("</div><div class='sensor-unit'>μS/см</div></div>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>Соленость</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getSalinity(), 2);
        html += F("</div><div class='sensor-unit'>ppt</div></div>");
        
        html += F("<div class='sensor-card'>");
        html += F("<div class='sensor-label'>Температура</div>");
        html += F("<div class='sensor-value'>");
        html += String(sensors->getTemperature(), 1);
        html += F("</div><div class='sensor-unit'>°C</div></div>");
        
        html += F("</div>");
    } else {
        html += F("<div class='alert alert-info'>");
        html += F("Ожидание данных от датчиков...");
        html += F("</div>");
    }
    
    // Автообновление страницы
    html += F("<script>setTimeout(function(){location.reload()},5000)</script>");
    
    html += generatePageFooter();
    return html;
}

String WebServerManager::generateConfigPage() {
    String html = generatePageHeader("Настройки");
    
    html += F("<h2>Конфигурация MQTT</h2>");
    html += F("<form action='/save' method='POST'>");
    
    html += F("<label>MQTT Брокер:</label>");
    html += F("<input name='mqttBroker' value='");
    html += config->mqttBroker;
    html += F("' placeholder='192.168.1.100' required>");
    
    html += F("<label>MQTT Порт:</label>");
    html += F("<input name='mqttPort' type='number' value='");
    html += String(config->mqttPort);
    html += F("' placeholder='1883' required>");
    
    html += F("<label>MQTT Пользователь:</label>");
    html += F("<input name='mqttUser' value='");
    html += config->mqttUser;
    html += F("'>");
    
    html += F("<label>MQTT Пароль:</label>");
    html += F("<input name='mqttPassword' type='password' value='");
    html += config->mqttPassword;
    html += F("'>");
    
    html += F("<h2>Настройки датчиков</h2>");
    
    html += F("<label>Интервал публикации (мс):</label>");
    html += F("<input name='publishInterval' type='number' value='");
    html += String(config->publishInterval);
    html += F("' min='1000' max='3600000' required>");
    
    html += F("<label>Режим датчиков:</label>");
    html += F("<select name='sensorMode'>");
    html += F("<option value='0'");
    if (config->sensorMode == SENSOR_MODE_UART) html += F(" selected");
    html += F(">UART</option>");
    html += F("<option value='1'");
    if (config->sensorMode == SENSOR_MODE_ANALOG) html += F(" selected");
    html += F(">Аналоговые</option>");
    html += F("<option value='2'");
    if (config->sensorMode == SENSOR_MODE_AUTO) html += F(" selected");
    html += F(">Авто</option>");
    html += F("</select>");
    
    html += F("<button type='submit'>Сохранить настройки</button>");
    html += F("</form>");
    
    html += generatePageFooter();
    return html;
}

String WebServerManager::generateCalibrationPage() {
    String html = generatePageHeader("Калибровка");
    
    html += F("<h2>Калибровка датчиков</h2>");
    html += F("<div class='alert alert-info'>");
    html += F("<strong>Инструкция:</strong> Поместите датчик в калибровочный раствор, ");
    html += F("дождитесь стабилизации показаний и введите эталонное значение.");
    html += F("</div>");
    
    // pH калибровка
    html += F("<div class='form-group'>");
    html += F("<h3>Калибровка pH</h3>");
    html += F("<p>Текущее значение: <strong>");
    if (sensors) html += String(sensors->getPH(), 2);
    html += F("</strong></p>");
    html += F("<label>Эталонное значение pH (4.0, 7.0, или 10.0):</label>");
    html += F("<input id='phValue' type='number' step='0.01' value='7.00'>");
    html += F("<button onclick=\"calibrate('ph')\">Калибровать pH</button>");
    html += F("</div>");
    
    // ORP калибровка
    html += F("<div class='form-group'>");
    html += F("<h3>Калибровка ORP</h3>");
    html += F("<p>Текущее значение: <strong>");
    if (sensors) html += String(sensors->getORP(), 1);
    html += F(" мВ</strong></p>");
    html += F("<label>Эталонное значение ORP (мВ):</label>");
    html += F("<input id='orpValue' type='number' step='0.1' value='200.0'>");
    html += F("<button onclick=\"calibrate('orp')\">Калибровать ORP</button>");
    html += F("</div>");
    
    // TDS калибровка
    html += F("<div class='form-group'>");
    html += F("<h3>Калибровка TDS</h3>");
    html += F("<p>Текущее значение: <strong>");
    if (sensors) html += String(sensors->getTDS(), 1);
    html += F(" ppm</strong></p>");
    html += F("<label>Эталонное значение TDS (ppm):</label>");
    html += F("<input id='tdsValue' type='number' step='0.1' value='1413.0'>");
    html += F("<button onclick=\"calibrate('tds')\">Калибровать TDS</button>");
    html += F("</div>");
    
    // JavaScript для калибровки
    html += F("<script>");
    html += F("function calibrate(sensor){");
    html += F("var value=document.getElementById(sensor+'Value').value;");
    html += F("fetch('/calibrate',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},");
    html += F("body:'sensor='+sensor+'&value='+value})");
    html += F(".then(r=>r.text()).then(d=>{alert(d);location.reload();});");
    html += F("}");
    html += F("</script>");
    
    html += generatePageFooter();
    return html;
}

String WebServerManager::generateStatusJSON() {
    StaticJsonDocument<1024> doc;
    
    // Статус подключений
    doc["wifi_connected"] = wifi ? wifi->isConnected() : false;
    doc["mqtt_connected"] = mqtt ? mqtt->isConnected() : false;
    
    if (wifi && wifi->isConnected()) {
        doc["wifi_rssi"] = wifi->getRSSI();
        doc["ip_address"] = wifi->getIPAddress();
        doc["ssid"] = wifi->getSSID();
    }
    
    // Системная информация
    doc["uptime"] = millis() / 1000;
    doc["free_heap"] = ESP.getFreeHeap();
    doc["chip_model"] = ESP.getChipModel();
    doc["cpu_freq"] = ESP.getCpuFreqMHz();
    
    // Данные датчиков
    if (sensors && sensors->isDataValid()) {
        JsonObject sensorData = doc.createNestedObject("sensors");
        sensorData["ph"] = sensors->getPH();
        sensorData["orp"] = sensors->getORP();
        sensorData["tds"] = sensors->getTDS();
        sensorData["ec"] = sensors->getEC();
        sensorData["salinity"] = sensors->getSalinity();
        sensorData["temperature"] = sensors->getTemperature();
        sensorData["timestamp"] = sensors->getTimestamp();
    }
    
    String output;
    serializeJsonPretty(doc, output);
    return output;
}

