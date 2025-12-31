# ESP32 Монитор качества воды - WQM-359 8-в-1

[![PlatformIO](https://img.shields.io/badge/PlatformIO-Ready-orange.svg)](https://platformio.org/)
[![ESP32](https://img.shields.io/badge/ESP32-Supported-green.svg)](https://www.espressif.com/en/products/socs/esp32)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Профессиональная система мониторинга качества воды с подключением WiFi и передачей данных по MQTT. Мониторинг 6 критических параметров воды в реальном времени.

## 📊 Возможности

### Измеряемые параметры
- **pH** - Кислотность/Щелочность (0-14 pH)
- **ORP** - Окислительно-восстановительный потенциал (-2000 до +2000 мВ)
- **TDS** - Общее содержание растворенных веществ (ppm)
- **EC** - Электропроводность (μS/см)
- **Соленость** - Концентрация соли (ppt)
- **Температура** - Температура воды (°C)

### Подключение и коммуникация
- ✅ WiFi с автоматическим переподключением
- ✅ WiFiManager для простой настройки (режим AP: `WQM359-AP`)
- ✅ MQTT клиент с QoS 1 и флагами retain
- ✅ Настраиваемые параметры MQTT брокера
- ✅ JSON формат сообщений с временными метками

### Продвинутые функции
- 🌐 Веб-интерфейс для настройки и мониторинга
- 🔄 OTA (Over-The-Air) обновления прошивки
- 📈 Усреднение данных (скользящее среднее по 5 сэмплам)
- 🔧 Температурная компенсация для TDS/EC
- 💾 Хранение конфигурации в SPIFFS
- 🐛 Подробное логирование для отладки
- ⚡ Автоматическое переподключение для WiFi и MQTT
- 📡 RESTful JSON API для интеграции
- 🎯 Два режима работы датчиков: UART и аналоговые

## 🔧 Требования к аппаратуре

### Основные компоненты
- **Плата ESP32** (ESP32-WROOM-32, ESP32-DevKitC или аналогичная)
- **Датчик качества воды WQM-359 8-в-1** (или отдельные датчики)
- **Блок питания** (5В, минимум 1А)

### Варианты подключения датчиков

#### Вариант 1: UART коммуникация с модулем WQM-359
```
ESP32 Пин     WQM-359        Описание
---------     -------        -----------
GPIO 16 (RX)  TX             UART передача в ESP32
GPIO 17 (TX)  RX             UART прием из ESP32
GND           GND            Общая земля
5V            VCC            Питание
```

#### Вариант 2: Аналоговые датчики (отдельные)
```
ESP32 Пин     Датчик         Описание
---------     ------         -----------
GPIO 34       pH зонд        Аналоговый pH датчик
GPIO 35       ORP зонд       Окислительно-восстановительный потенциал
GPIO 32       TDS зонд       Общее содержание растворенных веществ
GPIO 33       EC зонд        Электропроводность
GPIO 25       Salt зонд      Измерение солености
GPIO 26       Температура    Температурный датчик (LM35/NTC)
GND           Все GND        Общая земля
3.3V          Все VCC        Питание датчиков
```

### Конфигурация пинов
Измените константы в `include/config.h` в соответствии с вашей схемой:
```cpp
#define UART_SENSOR_RX 16
#define UART_SENSOR_TX 17
#define PIN_PH_SENSOR 34
#define PIN_ORP_SENSOR 35
// ... и т.д.
```

## 📥 Установка

### Метод 1: PlatformIO (Рекомендуется)

1. **Установите PlatformIO**
   - [PlatformIO IDE](https://platformio.org/platformio-ide) (расширение VS Code)
   - Или PlatformIO Core CLI: `pip install platformio`

2. **Клонируйте или скопируйте проект**
   ```bash
   cd esp32-wqm359-mqtt
   ```

3. **Настройте порт загрузки**
   Отредактируйте `platformio.ini`:
   ```ini
   upload_port = COM3  ; Windows
   ; или
   upload_port = /dev/ttyUSB0  ; Linux/Mac
   ```

4. **Соберите и загрузите**
   ```bash
   pio run --target upload
   ```

5. **Мониторинг Serial вывода**
   ```bash
   pio device monitor
   ```

### Метод 2: Arduino IDE

1. **Установите поддержку ESP32**
   - Файл → Настройки → Дополнительные ссылки для Менеджера плат:
   - Добавьте: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Инструменты → Плата → Менеджер плат → Поиск "ESP32" → Установить

2. **Установите библиотеки**
   - Скетч → Подключить библиотеку → Управлять библиотеками
   - Установите:
     - WiFiManager от tzapu (v2.0.16-rc.2)
     - PubSubClient от Nick O'Leary (v2.8)
     - ArduinoJson от Benoit Blanchon (v6.21.3)

3. **Настройте плату**
   - Инструменты → Плата → ESP32 Arduino → ESP32 Dev Module
   - Инструменты → Скорость загрузки → 921600
   - Инструменты → Размер Flash → 4MB
   - Инструменты → Схема разделов → Default 4MB with spiffs

4. **Загрузите скетч**

## ⚙️ Конфигурация

### Первоначальная настройка WiFi

1. **Включите ESP32**
2. **Подключитесь к WiFi AP** с именем `WQM359-AP` (пароль: `waterquality`)
3. **Настройте WiFi** через captive portal (откроется автоматически)
4. **Устройство перезагрузится** и подключится к вашей сети

### Конфигурация MQTT

#### Способ 1: Веб-интерфейс (рекомендуется)
1. Откройте браузер: `http://[ESP32_IP]`
2. Нажмите кнопку "Настройки"
3. Введите параметры MQTT:
   - IP/hostname брокера
   - Порт (по умолчанию: 1883)
   - Имя пользователя
   - Пароль
   - Интервал публикации (мс)
   - Режим датчиков (UART/Аналоговые/Авто)
4. Нажмите "Сохранить настройки"

#### Способ 2: В коде (до загрузки)
Отредактируйте `include/config.h`:
```cpp
#define MQTT_BROKER "192.168.1.100"
#define MQTT_PORT 1883
#define MQTT_USER "mqtt_user"
#define MQTT_PASSWORD "mqtt_password"
#define MQTT_PUBLISH_INTERVAL 30000  // миллисекунды
```

## 📡 MQTT топики

### Публикуемые топики

| Топик | Описание | Единица | Формат |
|-------|----------|---------|--------|
| `water_monitor/ph` | Уровень pH | pH | JSON |
| `water_monitor/orp` | Окислительно-восстановительный потенциал | мВ | JSON |
| `water_monitor/tds` | Общее содержание растворенных веществ | ppm | JSON |
| `water_monitor/ec` | Электропроводность | μS/см | JSON |
| `water_monitor/salt` | Соленость | ppt | JSON |
| `water_monitor/temperature` | Температура воды | °C | JSON |
| `water_monitor/status` | Статус устройства | - | JSON |

### Формат сообщений

```json
{
  "timestamp": 1735689720,
  "sensor": "ph",
  "value": 7.2,
  "unit": "pH",
  "device_id": "ESP32_WQM359"
}
```

### Примеры подписки

**С помощью mosquitto_sub:**
```bash
# Подписка на все топики
mosquitto_sub -h 192.168.1.100 -t "water_monitor/#" -u mqtt_user -P mqtt_password

# Подписка на конкретный датчик
mosquitto_sub -h 192.168.1.100 -t "water_monitor/ph" -u mqtt_user -P mqtt_password
```

**С помощью Python (paho-mqtt):**
```python
import paho.mqtt.client as mqtt
import json

def on_message(client, userdata, msg):
    data = json.loads(msg.payload)
    print(f"{data['sensor']}: {data['value']} {data['unit']}")

client = mqtt.Client()
client.username_pw_set("mqtt_user", "mqtt_password")
client.on_message = on_message
client.connect("192.168.1.100", 1883)
client.subscribe("water_monitor/#")
client.loop_forever()
```

## 🌐 Веб-интерфейс

Доступ: `http://[ESP32_IP]/`

### Доступные страницы

1. **Главная** (`/`)
   - Показания всех датчиков в реальном времени
   - Статус WiFi и MQTT подключения
   - Автообновление каждые 5 секунд
   - Современный адаптивный дизайн

2. **Настройки** (`/config`)
   - Настройки MQTT брокера
   - Выбор режима датчиков (UART/Analog/Auto)
   - Интервал публикации
   - Сохранение конфигурации

3. **Калибровка** (`/calibration`)
   - Пошаговая калибровка каждого датчика
   - Интерактивный процесс с эталонными растворами
   - Автоматическое сохранение коэффициентов

4. **Статус API** (`/status`)
   - JSON endpoint со всеми данными
   - Системная информация
   - Для интеграции с внешними системами

5. **Перезагрузка** (`/restart`)
   - Удаленная перезагрузка устройства

### Пример использования API

```bash
# Получение JSON статуса
curl http://192.168.1.100/status

# Ответ:
{
  "wifi_connected": true,
  "mqtt_connected": true,
  "wifi_rssi": -45,
  "ip_address": "192.168.1.100",
  "ssid": "MyWiFi",
  "uptime": 3600,
  "free_heap": 250000,
  "chip_model": "ESP32-D0WDQ6",
  "cpu_freq": 240,
  "sensors": {
    "ph": 7.2,
    "orp": 350.5,
    "tds": 245.3,
    "ec": 490.6,
    "salinity": 0.25,
    "temperature": 24.8,
    "timestamp": 1735689720
  }
}
```

## 🔄 OTA обновления

### Включение OTA
OTA включено по умолчанию. **ВАЖНО:** Измените пароль в `include/config.h`:
```cpp
#define OTA_PASSWORD "waterquality"  // ИЗМЕНИТЕ ЭТО!
```

### Загрузка через OTA (PlatformIO)

1. **Узнайте IP адрес ESP32** (проверьте serial monitor или веб-интерфейс)

2. **Используйте OTA профиль:**
   ```bash
   pio run -e esp32dev_ota --target upload
   ```

3. **Или отредактируйте platformio.ini:**
   ```ini
   [env:esp32dev_ota]
   upload_port = 192.168.1.100  ; IP адрес вашего ESP32
   ```

### Загрузка через OTA (Arduino IDE)
1. Инструменты → Порт → Network ports
2. Выберите: `wqm359-monitor at 192.168.1.100`
3. Нажмите Загрузить

## 🔧 Калибровка датчиков

Подробные инструкции смотрите в [CALIBRATION.md](CALIBRATION.md)

### Краткое руководство

**pH калибровка:**
- Используйте буферные растворы pH 4.0, 7.0 и 10.0
- Двухточечная калибровка для повышения точности

**TDS/EC калибровка:**
- Используйте стандартный раствор 1413 μS/см
- Обязательна температурная компенсация

**ORP калибровка:**
- Используйте стандартный раствор +200 мВ или +475 мВ

## 📊 Интеграция

### Home Assistant

Добавьте в `configuration.yaml`:
```yaml
mqtt:
  sensor:
    - name: "pH бассейна"
      state_topic: "water_monitor/ph"
      value_template: "{{ value_json.value }}"
      unit_of_measurement: "pH"
      
    - name: "Температура воды"
      state_topic: "water_monitor/temperature"
      value_template: "{{ value_json.value }}"
      unit_of_measurement: "°C"
      device_class: temperature
      
    - name: "TDS"
      state_topic: "water_monitor/tds"
      value_template: "{{ value_json.value }}"
      unit_of_measurement: "ppm"
```

### Node-RED

Пример потока для обработки данных:
```json
[
    {
        "id": "mqtt_in",
        "type": "mqtt in",
        "topic": "water_monitor/#",
        "broker": "mqtt_broker"
    },
    {
        "id": "json_parse",
        "type": "json"
    },
    {
        "id": "debug",
        "type": "debug"
    }
]
```

### InfluxDB + Grafana

```javascript
// Node-RED поток в InfluxDB
msg.payload = [{
    measurement: "water_quality",
    fields: {
        value: msg.payload.value
    },
    tags: {
        sensor: msg.payload.sensor,
        device: msg.payload.device_id
    },
    timestamp: msg.payload.timestamp * 1000000000
}];
return msg;
```

## 🐛 Решение проблем

### WiFi не подключается
- Проверьте SSID и пароль
- ESP32 поддерживает только WiFi 2.4 ГГц
- Попробуйте сбросить настройки: раскомментируйте `wm.resetSettings()` в коде
- Проверьте силу сигнала WiFi

### MQTT не подключается
- Проверьте IP адрес и порт брокера
- Проверьте имя пользователя и пароль
- Протестируйте брокер: `mosquitto_pub -h [broker] -t test -m "hello"`
- Проверьте файрвол
- Коды ошибок смотрите в Serial Monitor

### Неправильные показания датчиков
- Откалибруйте датчики (см. CALIBRATION.md)
- Проверьте соединения проводов
- Увеличьте `AVERAGING_SAMPLES` в config.h
- Проверьте питание датчиков (3.3В или 5В)
- Убедитесь в отсутствии электромагнитных помех

### Коды ошибок MQTT
```
-4 : MQTT_CONNECTION_TIMEOUT
-3 : MQTT_CONNECTION_LOST
-2 : MQTT_CONNECT_FAILED
-1 : MQTT_DISCONNECTED
 0 : MQTT_CONNECTED
 1 : MQTT_BAD_PROTOCOL
 2 : MQTT_BAD_CLIENT_ID
 3 : MQTT_UNAVAILABLE
 4 : MQTT_BAD_CREDENTIALS
 5 : MQTT_UNAUTHORIZED
```

## 📈 Производительность

- **Время загрузки**: ~5-10 секунд
- **Подключение WiFi**: ~3-5 секунд
- **Подключение MQTT**: ~1-2 секунды
- **Чтение датчиков**: ~100-500 мс на датчик
- **Использование памяти**: ~150 КБ RAM, ~900 КБ Flash
- **Потребление энергии**: ~150-250 мА @ 5В

## 📝 Структура проекта

```
esp32-wqm359-mqtt/
├── platformio.ini          # Конфигурация PlatformIO
├── include/
│   ├── config.h           # Настраиваемые константы
│   ├── sensors.h          # Интерфейс датчиков
│   ├── wifi_manager.h     # Управление WiFi
│   ├── mqtt_handler.h     # MQTT клиент
│   └── web_server.h       # Веб-интерфейс
├── src/
│   ├── main.cpp           # Главный файл программы
│   ├── config_manager.cpp # Управление конфигурацией
│   ├── sensors.cpp        # Реализация работы с датчиками
│   ├── wifi_manager.cpp   # Реализация WiFi
│   ├── mqtt_handler.cpp   # Реализация MQTT
│   ├── web_server.cpp     # Реализация веб-сервера
│   └── ota_handler.cpp    # OTA обновления
├── README.md               # Этот файл
├── CALIBRATION.md          # Руководство по калибровке
├── QUICKSTART.md           # Быстрый старт
└── LICENSE                 # Лицензия MIT
```

## 🔒 Безопасность

- **Измените пароль OTA** в config.h
- **Используйте надежные учетные данные MQTT**
- Рассмотрите использование **MQTT через TLS** (требует изменений кода)
- Отключите веб-сервер в продакшене если не нужен
- Регулярно **обновляйте прошивку**

## 📄 Лицензия

Лицензия MIT - смотрите файл [LICENSE](LICENSE) для деталей

## 👥 Участие в разработке

Приветствуются вклады! Пожалуйста:
1. Сделайте форк репозитория
2. Создайте ветку функции
3. Зафиксируйте изменения
4. Отправьте в ветку
5. Создайте Pull Request

## 🙏 Благодарности

- Команда ESP32 Arduino Core
- Библиотека PubSubClient от Nick O'Leary
- WiFiManager от tzapu
- ArduinoJson от Benoit Blanchon

## 📚 Справочные материалы

- [Документация ESP32](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)
- [Протокол MQTT](https://mqtt.org/)
- [Параметры качества воды](https://www.usgs.gov/mission-areas/water-resources/science/water-quality-information)
- [PlatformIO Documentation](https://docs.platformio.org/)

## 📞 Поддержка

Если у вас возникли вопросы или проблемы:
- Проверьте раздел "Решение проблем" выше
- Посмотрите Serial Monitor вывод для диагностики
- Проверьте веб-интерфейс `/status` для системной информации

---

**Версия**: 1.0.0  
**Последнее обновление**: 2026-01-01  
**Протестировано с**: ESP32-WROOM-32, PlatformIO 6.x, Arduino Framework

**Сделано с ❤️ для точного мониторинга качества воды**

