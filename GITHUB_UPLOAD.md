# Инструкция по загрузке проекта в GitHub

Проект уже инициализирован как Git репозиторий и готов к загрузке в GitHub.

## 📋 Шаг 1: Создание репозитория на GitHub

1. **Войдите в GitHub**
   - Откройте [github.com](https://github.com)
   - Войдите в свой аккаунт

2. **Создайте новый репозиторий**
   - Нажмите кнопку **"+"** в правом верхнем углу
   - Выберите **"New repository"**

3. **Настройте репозиторий**
   ```
   Repository name: esp32-wqm359-mqtt
   Description: ESP32 Water Quality Monitor WQM-359 8-in-1 with MQTT support
   
   Visibility:
   ☐ Public  (рекомендуется для open-source проекта)
   ☑ Private (если хотите приватный репозиторий)
   
   ⚠️ НЕ ИНИЦИАЛИЗИРУЙТЕ с README, .gitignore или лицензией!
   (У нас уже есть все эти файлы)
   ```

4. **Нажмите "Create repository"**

## 🔗 Шаг 2: Подключение локального репозитория к GitHub

После создания репозитория GitHub покажет инструкции. Выполните команды:

### Вариант A: Через HTTPS (проще)

```bash
cd e:\cursor\esp32-wqm359-mqtt

# Добавьте remote (замените YOUR_USERNAME на ваш GitHub username)
git remote add origin https://github.com/YOUR_USERNAME/esp32-wqm359-mqtt.git

# Переименуйте ветку в main (если нужно)
git branch -M main

# Загрузите код
git push -u origin main
```

### Вариант B: Через SSH (если настроен)

```bash
cd e:\cursor\esp32-wqm359-mqtt

# Добавьте remote
git remote add origin git@github.com:YOUR_USERNAME/esp32-wqm359-mqtt.git

# Переименуйте ветку
git branch -M main

# Загрузите код
git push -u origin main
```

## 🔐 Шаг 3: Аутентификация

При первом push через HTTPS GitHub попросит:
- **Username**: ваш GitHub username
- **Password**: используйте Personal Access Token (не пароль!)

### Создание Personal Access Token:

1. GitHub → Settings → Developer settings → Personal access tokens → Tokens (classic)
2. Generate new token (classic)
3. Настройки:
   ```
   Note: ESP32 WQM-359 Project
   Expiration: 90 days (или No expiration)
   Scopes: ✅ repo (все подпункты)
   ```
4. Generate token
5. **Скопируйте токен** (он показывается только один раз!)
6. Используйте токен как пароль при push

## ✅ Шаг 4: Проверка

После успешной загрузки:

1. Откройте репозиторий на GitHub
2. Убедитесь, что все файлы загружены
3. Проверьте README.md - он должен отображаться на главной странице

## 📝 Шаг 5: Настройка репозитория (опционально)

### Добавьте описание и теги

На странице репозитория:
- **About** → Edit → Добавьте описание:
  ```
  Professional ESP32 water quality monitoring system with MQTT support. 
  Monitors pH, ORP, TDS, EC, salinity, and temperature.
  ```
- **Topics**: Добавьте теги:
  ```
  esp32, arduino, mqtt, water-quality, iot, platformio, 
  sensors, ph-sensor, tds-sensor, home-assistant
  ```

### Настройте README как главную страницу

GitHub автоматически покажет README.md на главной странице репозитория.

## 🔄 Дальнейшие обновления

После первого push, для обновления кода:

```bash
cd e:\cursor\esp32-wqm359-mqtt

# Добавьте изменения
git add .

# Создайте коммит
git commit -m "Описание изменений"

# Загрузите в GitHub
git push
```

## 📦 Альтернативный способ: GitHub CLI

Если установлен GitHub CLI:

```bash
# Авторизация
gh auth login

# Создание репозитория и push одной командой
cd e:\cursor\esp32-wqm359-mqtt
gh repo create esp32-wqm359-mqtt --public --source=. --remote=origin --push
```

## 🎯 Готовые команды для копирования

Замените `YOUR_USERNAME` на ваш GitHub username и выполните:

```bash
cd e:\cursor\esp32-wqm359-mqtt
git remote add origin https://github.com/YOUR_USERNAME/esp32-wqm359-mqtt.git
git branch -M main
git push -u origin main
```

## 🆘 Решение проблем

### Ошибка: "remote origin already exists"
```bash
git remote remove origin
git remote add origin https://github.com/YOUR_USERNAME/esp32-wqm359-mqtt.git
```

### Ошибка: "failed to push some refs"
```bash
# Сначала получите изменения (если репозиторий не пустой)
git pull origin main --allow-unrelated-histories
# Затем push
git push -u origin main
```

### Ошибка аутентификации
- Убедитесь, что используете Personal Access Token, а не пароль
- Проверьте, что токен имеет права `repo`
- Попробуйте использовать SSH вместо HTTPS

## 📚 Полезные ссылки

- [GitHub Docs](https://docs.github.com/)
- [Git Handbook](https://guides.github.com/introduction/git-handbook/)
- [Personal Access Tokens](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/creating-a-personal-access-token)

---

**После загрузки ваш проект будет доступен по адресу:**
`https://github.com/YOUR_USERNAME/esp32-wqm359-mqtt`

Удачи! 🚀

