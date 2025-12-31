/**
 * ESP32 WQM-359 Water Quality Monitor
 * Реализация модуля работы с датчиками
 */

#include "../include/sensors.h"

// ============================================================================
// КОНСТРУКТОР
// ============================================================================

SensorManager::SensorManager() 
    : mode(SENSOR_MODE_AUTO),
      initialized(false),
      bufferIndex(0),
      buffersInitialized(false),
      phOffset(PH_CALIBRATION_OFFSET),
      phSlope(PH_CALIBRATION_SLOPE),
      orpOffset(ORP_CALIBRATION_OFFSET),
      tdsFactor(TDS_CALIBRATION_FACTOR),
      ecFactor(EC_CALIBRATION_FACTOR) {
    
    memset(&currentData, 0, sizeof(SensorData));
    currentData.valid = false;
}

// ============================================================================
// ИНИЦИАЛИЗАЦИЯ И НАСТРОЙКА
// ============================================================================

bool SensorManager::begin(SensorMode sensorMode) {
    Serial.println(F("\n>>> Инициализация датчиков..."));
    
    mode = sensorMode;
    
    // Инициализация UART для связи с модулем WQM-359
    if (mode == SENSOR_MODE_UART || mode == SENSOR_MODE_AUTO) {
        Serial2.begin(UART_BAUD_RATE, SERIAL_8N1, UART_SENSOR_RX, UART_SENSOR_TX);
        Serial.printf("  ✓ UART инициализирован (RX:%d, TX:%d, %d baud)\n", 
                     UART_SENSOR_RX, UART_SENSOR_TX, UART_BAUD_RATE);
    }
    
    // Настройка аналоговых пинов
    if (mode == SENSOR_MODE_ANALOG || mode == SENSOR_MODE_AUTO) {
        pinMode(PIN_PH_SENSOR, INPUT);
        pinMode(PIN_ORP_SENSOR, INPUT);
        pinMode(PIN_TDS_SENSOR, INPUT);
        pinMode(PIN_EC_SENSOR, INPUT);
        pinMode(PIN_SALT_SENSOR, INPUT);
        pinMode(PIN_TEMP_SENSOR, INPUT);
        Serial.println(F("  ✓ Аналоговые пины настроены"));
    }
    
    // Инициализация буферов для усреднения
    for (int i = 0; i < AVERAGING_SAMPLES; i++) {
        phBuffer[i] = 7.0;      // Нейтральный pH
        orpBuffer[i] = 0.0;
        tdsBuffer[i] = 0.0;
        ecBuffer[i] = 0.0;
        saltBuffer[i] = 0.0;
        tempBuffer[i] = 25.0;   // Комнатная температура
    }
    
    initialized = true;
    Serial.println(F("✓ Датчики успешно инициализированы"));
    
    return true;
}

void SensorManager::setCalibration(float phOff, float phSlp, float orpOff, 
                                   float tdsFact, float ecFact) {
    phOffset = phOff;
    phSlope = phSlp;
    orpOffset = orpOff;
    tdsFactor = tdsFact;
    ecFactor = ecFact;
    
    Serial.println(F("\n>>> Обновление калибровочных коэффициентов..."));
    Serial.printf("  pH: offset=%.3f, slope=%.3f\n", phOffset, phSlope);
    Serial.printf("  ORP: offset=%.3f\n", orpOffset);
    Serial.printf("  TDS: factor=%.3f\n", tdsFactor);
    Serial.printf("  EC: factor=%.3f\n", ecFactor);
}

void SensorManager::setMode(SensorMode sensorMode) {
    if (mode != sensorMode) {
        mode = sensorMode;
        Serial.printf("Режим датчиков изменен на: %d\n", mode);
    }
}

// ============================================================================
// ЧТЕНИЕ ДАННЫХ
// ============================================================================

bool SensorManager::readAllSensors() {
    if (!initialized) {
        Serial.println(F("✗ Датчики не инициализированы"));
        return false;
    }
    
    bool success = false;
    
    // Попытка чтения через UART
    if (mode == SENSOR_MODE_UART) {
        success = readUARTData();
    }
    // Чтение аналоговых датчиков
    else if (mode == SENSOR_MODE_ANALOG) {
        // Сначала читаем температуру (нужна для компенсации)
        float temp = readTemperatureSensor();
        addToBuffer(tempBuffer, temp);
        currentData.temperature = calculateAverage(tempBuffer, AVERAGING_SAMPLES);
        
        // Читаем все остальные датчики
        float ph = readPHSensor();
        addToBuffer(phBuffer, ph);
        currentData.ph = calculateAverage(phBuffer, AVERAGING_SAMPLES);
        
        float orp = readORPSensor();
        addToBuffer(orpBuffer, orp);
        currentData.orp = calculateAverage(orpBuffer, AVERAGING_SAMPLES);
        
        float tds = readTDSSensor();
        addToBuffer(tdsBuffer, tds);
        currentData.tds = calculateAverage(tdsBuffer, AVERAGING_SAMPLES);
        
        float ec = readECSensor();
        addToBuffer(ecBuffer, ec);
        currentData.ec = calculateAverage(ecBuffer, AVERAGING_SAMPLES);
        
        float salt = readSaltSensor();
        addToBuffer(saltBuffer, salt);
        currentData.salinity = calculateAverage(saltBuffer, AVERAGING_SAMPLES);
        
        success = true;
    }
    // Автоопределение режима
    else if (mode == SENSOR_MODE_AUTO) {
        // Пробуем UART, если не получается - используем аналоговый режим
        success = readUARTData();
        if (!success) {
            mode = SENSOR_MODE_ANALOG;
            return readAllSensors();
        }
    }
    
    if (success) {
        currentData.timestamp = time(nullptr);
        currentData.valid = true;
        
        // Увеличиваем индекс буфера
        bufferIndex = (bufferIndex + 1) % AVERAGING_SAMPLES;
        if (bufferIndex == 0) {
            buffersInitialized = true;
        }
    }
    
    return success;
}

// ============================================================================
// ЧТЕНИЕ UART
// ============================================================================

bool SensorManager::readUARTData() {
    // Проверка доступности данных
    if (!Serial2.available()) {
        return false;
    }
    
    // Чтение данных из UART
    String response = "";
    unsigned long startTime = millis();
    
    while (Serial2.available() && (millis() - startTime < UART_READ_TIMEOUT)) {
        char c = Serial2.read();
        response += c;
        delay(1);
    }
    
    if (response.length() > 0) {
        return parseUARTResponse(response.c_str());
    }
    
    return false;
}

bool SensorManager::parseUARTResponse(const char* response) {
    // Парсинг протокола WQM-359
    // Формат ответа зависит от конкретной реализации модуля
    // Это пример базового парсинга
    
    // Предполагаемый формат: "PH:7.2,ORP:350.5,TDS:245.3,EC:490.6,SALT:0.25,TEMP:24.8"
    
    String data = String(response);
    
    // Парсинг pH
    int phIndex = data.indexOf("PH:");
    if (phIndex >= 0) {
        float ph = data.substring(phIndex + 3, data.indexOf(',', phIndex)).toFloat();
        if (validateReading(ph, PH_MIN, PH_MAX)) {
            addToBuffer(phBuffer, ph);
            currentData.ph = calculateAverage(phBuffer, AVERAGING_SAMPLES);
        }
    }
    
    // Парсинг ORP
    int orpIndex = data.indexOf("ORP:");
    if (orpIndex >= 0) {
        float orp = data.substring(orpIndex + 4, data.indexOf(',', orpIndex)).toFloat();
        if (validateReading(orp, ORP_MIN, ORP_MAX)) {
            addToBuffer(orpBuffer, orp);
            currentData.orp = calculateAverage(orpBuffer, AVERAGING_SAMPLES);
        }
    }
    
    // Парсинг TDS
    int tdsIndex = data.indexOf("TDS:");
    if (tdsIndex >= 0) {
        float tds = data.substring(tdsIndex + 4, data.indexOf(',', tdsIndex)).toFloat();
        if (validateReading(tds, TDS_MIN, TDS_MAX)) {
            addToBuffer(tdsBuffer, tds);
            currentData.tds = calculateAverage(tdsBuffer, AVERAGING_SAMPLES);
        }
    }
    
    // Парсинг EC
    int ecIndex = data.indexOf("EC:");
    if (ecIndex >= 0) {
        float ec = data.substring(ecIndex + 3, data.indexOf(',', ecIndex)).toFloat();
        if (validateReading(ec, EC_MIN, EC_MAX)) {
            addToBuffer(ecBuffer, ec);
            currentData.ec = calculateAverage(ecBuffer, AVERAGING_SAMPLES);
        }
    }
    
    // Парсинг Salinity
    int saltIndex = data.indexOf("SALT:");
    if (saltIndex >= 0) {
        float salt = data.substring(saltIndex + 5, data.indexOf(',', saltIndex)).toFloat();
        if (validateReading(salt, SALT_MIN, SALT_MAX)) {
            addToBuffer(saltBuffer, salt);
            currentData.salinity = calculateAverage(saltBuffer, AVERAGING_SAMPLES);
        }
    }
    
    // Парсинг Temperature
    int tempIndex = data.indexOf("TEMP:");
    if (tempIndex >= 0) {
        float temp = data.substring(tempIndex + 5).toFloat();
        if (validateReading(temp, TEMP_MIN, TEMP_MAX)) {
            addToBuffer(tempBuffer, temp);
            currentData.temperature = calculateAverage(tempBuffer, AVERAGING_SAMPLES);
        }
    }
    
    return true;
}

// ============================================================================
// ЧТЕНИЕ АНАЛОГОВЫХ ДАТЧИКОВ
// ============================================================================

float SensorManager::readPHSensor() {
    int rawValue = analogRead(PIN_PH_SENSOR);
    float voltage = adcToVoltage(rawValue);
    float ph = voltageToPH(voltage, phOffset, phSlope);
    return constrain(ph, PH_MIN, PH_MAX);
}

float SensorManager::readORPSensor() {
    int rawValue = analogRead(PIN_ORP_SENSOR);
    float voltage = adcToVoltage(rawValue);
    float orp = voltageToORP(voltage, orpOffset);
    return constrain(orp, ORP_MIN, ORP_MAX);
}

float SensorManager::readTDSSensor() {
    int rawValue = analogRead(PIN_TDS_SENSOR);
    float voltage = adcToVoltage(rawValue);
    float tds = voltageToTDS(voltage, currentData.temperature, tdsFactor);
    return constrain(tds, TDS_MIN, TDS_MAX);
}

float SensorManager::readECSensor() {
    int rawValue = analogRead(PIN_EC_SENSOR);
    float voltage = adcToVoltage(rawValue);
    float ec = voltageToEC(voltage, currentData.temperature, ecFactor);
    return constrain(ec, EC_MIN, EC_MAX);
}

float SensorManager::readSaltSensor() {
    // Соленость вычисляется из EC
    float ec = currentData.ec > 0 ? currentData.ec : readECSensor();
    float salinity = ecToSalinity(ec);
    return constrain(salinity, SALT_MIN, SALT_MAX);
}

float SensorManager::readTemperatureSensor() {
    int rawValue = analogRead(PIN_TEMP_SENSOR);
    float voltage = adcToVoltage(rawValue);
    
    // Преобразование для датчика типа LM35 (10мВ/°C)
    float temperature = voltage * 100.0;
    
    return constrain(temperature, TEMP_MIN, TEMP_MAX);
}

// ============================================================================
// ВСПОМОГАТЕЛЬНЫЕ МЕТОДЫ
// ============================================================================

void SensorManager::addToBuffer(float* buffer, float value) {
    buffer[bufferIndex] = value;
}

float SensorManager::calculateAverage(float* buffer, int size) {
    float sum = 0.0;
    for (int i = 0; i < size; i++) {
        sum += buffer[i];
    }
    return sum / size;
}

bool SensorManager::validateReading(float value, float min, float max) {
    return (value >= min && value <= max);
}

float SensorManager::applyTemperatureCompensation(float value, float coefficient) {
    float temperature = currentData.temperature > 0 ? currentData.temperature : 25.0;
    float compensationFactor = 1.0 + coefficient * (temperature - TEMP_COMPENSATION_REFERENCE);
    return value / compensationFactor;
}

// ============================================================================
// КАЛИБРОВКА
// ============================================================================

void SensorManager::startCalibration() {
    Serial.println(F("\n>>> Режим калибровки активирован"));
    Serial.println(F("  Используйте функции calibratePH(), calibrateORP(), calibrateTDS()"));
}

bool SensorManager::calibratePH(float referenceValue) {
    Serial.printf("\n>>> Калибровка pH с эталоном: %.2f\n", referenceValue);
    
    // Чтение текущего сырого значения
    float currentReading = readPHSensor();
    
    // Вычисление нового offset
    phOffset = referenceValue - currentReading;
    
    Serial.printf("  Текущее показание: %.2f\n", currentReading);
    Serial.printf("  Новый offset: %.3f\n", phOffset);
    
    return true;
}

bool SensorManager::calibrateORP(float referenceValue) {
    Serial.printf("\n>>> Калибровка ORP с эталоном: %.1f мВ\n", referenceValue);
    
    float currentReading = readORPSensor();
    orpOffset = referenceValue - currentReading;
    
    Serial.printf("  Текущее показание: %.1f мВ\n", currentReading);
    Serial.printf("  Новый offset: %.3f\n", orpOffset);
    
    return true;
}

bool SensorManager::calibrateTDS(float referenceValue) {
    Serial.printf("\n>>> Калибровка TDS с эталоном: %.1f ppm\n", referenceValue);
    
    float currentReading = readTDSSensor();
    if (currentReading > 0) {
        tdsFactor = (referenceValue / currentReading) * tdsFactor;
    }
    
    Serial.printf("  Текущее показание: %.1f ppm\n", currentReading);
    Serial.printf("  Новый factor: %.3f\n", tdsFactor);
    
    return true;
}

// ============================================================================
// ДИАГНОСТИКА
// ============================================================================

void SensorManager::printSensorData() const {
    if (!currentData.valid) {
        Serial.println(F("\n✗ Данные датчиков недействительны"));
        return;
    }
    
    Serial.println(F("\n┌─────────────────────────────────┐"));
    Serial.println(F("│   ПОКАЗАНИЯ ДАТЧИКОВ КАЧЕСТВА   │"));
    Serial.println(F("│           ВОДЫ WQM-359          │"));
    Serial.println(F("├─────────────────────────────────┤"));
    Serial.printf("│ pH:          %6.2f           │\n", currentData.ph);
    Serial.printf("│ ORP:         %6.1f мВ        │\n", currentData.orp);
    Serial.printf("│ TDS:         %6.1f ppm       │\n", currentData.tds);
    Serial.printf("│ EC:          %6.1f μS/см     │\n", currentData.ec);
    Serial.printf("│ Соленость:   %6.2f ppt       │\n", currentData.salinity);
    Serial.printf("│ Температура: %6.1f °C        │\n", currentData.temperature);
    Serial.println(F("├─────────────────────────────────┤"));
    Serial.printf("│ Timestamp:   %10lu       │\n", currentData.timestamp);
    Serial.println(F("└─────────────────────────────────┘\n"));
}

bool SensorManager::checkSensorHealth() {
    // Базовая диагностика датчиков
    bool healthy = true;
    
    if (!validateReading(currentData.ph, PH_MIN, PH_MAX)) {
        Serial.println(F("⚠ pH вне допустимого диапазона"));
        healthy = false;
    }
    
    if (!validateReading(currentData.temperature, TEMP_MIN, TEMP_MAX)) {
        Serial.println(F("⚠ Температура вне допустимого диапазона"));
        healthy = false;
    }
    
    return healthy;
}

// ============================================================================
// ФУНКЦИИ-ПОМОЩНИКИ (реализация)
// ============================================================================

float voltageToTDS(float voltage, float temperature, float factor) {
    // Используем фактическую температуру для компенсации
    float temp = (temperature > 0) ? temperature : TEMP_COMPENSATION_REFERENCE;
    float compensationCoefficient = 1.0 + TDS_TEMP_COEFFICIENT * (temp - TEMP_COMPENSATION_REFERENCE);
    
    // Преобразование напряжения в TDS (полиномиальная аппроксимация)
    float tds = (133.42 * voltage * voltage * voltage 
                - 255.86 * voltage * voltage 
                + 857.39 * voltage) * factor;
    
    // Применение температурной компенсации
    tds = tds / compensationCoefficient;
    
    return max(0.0f, tds);
}

float voltageToEC(float voltage, float temperature, float factor) {
    float temp = (temperature > 0) ? temperature : TEMP_COMPENSATION_REFERENCE;
    float compensationCoefficient = 1.0 + EC_TEMP_COEFFICIENT * (temp - TEMP_COMPENSATION_REFERENCE);
    
    // EC примерно в 2 раза больше TDS
    float ec = (133.42 * voltage * voltage * voltage 
               - 255.86 * voltage * voltage 
               + 857.39 * voltage) * 2.0 * factor;
    
    ec = ec / compensationCoefficient;
    
    return max(0.0f, ec);
}

