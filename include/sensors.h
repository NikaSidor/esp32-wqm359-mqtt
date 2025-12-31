/**
 * ESP32 WQM-359 Water Quality Monitor
 * Модуль работы с датчиками
 * 
 * Поддерживает два режима:
 * - UART коммуникация с модулем WQM-359
 * - Чтение аналоговых датчиков на АЦП пинах
 */

#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include "config.h"

// ============================================================================
// КЛАСС УПРАВЛЕНИЯ ДАТЧИКАМИ
// ============================================================================

class SensorManager {
private:
    SensorMode mode;
    SensorData currentData;
    bool initialized;
    
    // Буферы для усреднения (кольцевые буферы)
    float phBuffer[AVERAGING_SAMPLES];
    float orpBuffer[AVERAGING_SAMPLES];
    float tdsBuffer[AVERAGING_SAMPLES];
    float ecBuffer[AVERAGING_SAMPLES];
    float saltBuffer[AVERAGING_SAMPLES];
    float tempBuffer[AVERAGING_SAMPLES];
    int bufferIndex;
    bool buffersInitialized;
    
    // Калибровочные коэффициенты
    float phOffset;
    float phSlope;
    float orpOffset;
    float tdsFactor;
    float ecFactor;
    
    // Приватные методы чтения отдельных датчиков
    float readPHSensor();
    float readORPSensor();
    float readTDSSensor();
    float readECSensor();
    float readSaltSensor();
    float readTemperatureSensor();
    
    // UART методы
    bool readUARTData();
    bool parseUARTResponse(const char* response);
    
    // Вспомогательные методы
    void addToBuffer(float* buffer, float value);
    float calculateAverage(float* buffer, int size);
    bool validateReading(float value, float min, float max);
    float applyTemperatureCompensation(float value, float coefficient);
    
public:
    SensorManager();
    
    // Инициализация и настройка
    bool begin(SensorMode sensorMode = SENSOR_MODE_AUTO);
    void setCalibration(float phOff, float phSlp, float orpOff, float tdsFact, float ecFact);
    void setMode(SensorMode sensorMode);
    SensorMode getMode() const { return mode; }
    
    // Чтение данных
    bool readAllSensors();
    SensorData getData() const { return currentData; }
    bool isDataValid() const { return currentData.valid; }
    
    // Получение отдельных значений
    float getPH() const { return currentData.ph; }
    float getORP() const { return currentData.orp; }
    float getTDS() const { return currentData.tds; }
    float getEC() const { return currentData.ec; }
    float getSalinity() const { return currentData.salinity; }
    float getTemperature() const { return currentData.temperature; }
    unsigned long getTimestamp() const { return currentData.timestamp; }
    
    // Калибровка
    void startCalibration();
    bool calibratePH(float referenceValue);
    bool calibrateORP(float referenceValue);
    bool calibrateTDS(float referenceValue);
    
    // Диагностика
    void printSensorData() const;
    bool checkSensorHealth();
};

// ============================================================================
// ФУНКЦИИ-ПОМОЩНИКИ
// ============================================================================

// Преобразование сырого АЦП значения в напряжение
inline float adcToVoltage(int adcValue) {
    return adcValue * (3.3 / 4095.0);
}

// Преобразование напряжения в pH
inline float voltageToPH(float voltage, float offset, float slope) {
    float ph = 7.0 + ((PH_VOLTAGE_NEUTRAL - voltage) / PH_VOLTAGE_PER_UNIT);
    return (ph * slope) + offset;
}

// Преобразование напряжения в ORP
inline float voltageToORP(float voltage, float offset) {
    return ((voltage - ORP_VOLTAGE_ZERO) / ORP_VOLTAGE_ZERO) * 2000.0 + offset;
}

// Преобразование напряжения в TDS (с температурной компенсацией)
float voltageToTDS(float voltage, float temperature, float factor);

// Преобразование напряжения в EC (с температурной компенсацией)
float voltageToEC(float voltage, float temperature, float factor);

// Вычисление солености из EC
inline float ecToSalinity(float ec) {
    return ec / 2000.0;  // Упрощенная формула
}

#endif // SENSORS_H

