# KL25Z: Arduino board package для FRDM-KL25Z (+ Avnet Wi-Go)

Пакет плат для **Boards Manager** Arduino IDE: ядро `kl25z` для NXP FRDM-KL25Z
(MKL25Z128VLK4, Cortex-M0+, 128 КБ Flash / 16 КБ RAM) со щитом Avnet Wi-Go
(`AES-KL-WIGO-ASY`). Пакет ставится из Arduino IDE / `arduino-cli` как обычная
платформа, без ручного копирования файлов в `Documents\Arduino\hardware`.

- **Пакет (packager):** `kl25z`
- **Архитектура:** `kl25z`
- **Плата:** `frdm_kl25z` — `FRDM-KL25Z (Wi-Go)`
- **FQBN:** `kl25z:kl25z:frdm_kl25z`

## Что поддерживается

| Узел | Реализация |
|---|---|
| GPIO, PWM, analogRead/Write, прерывания | Arduino API; `LED_BUILTIN` = синий светодиод D13 (PTD1, активный низкий); красный/зелёный — `LED_RED`/`LED_GREEN` (PTB18/PTB19) |
| `Serial` | UART0 через OpenSDA (USB CDC, 115200) |
| `Wire` | I2C1: SDA=PTE0, SCL=PTE1 (D14/D15) — датчики Wi-Go |
| `Wire1` | I2C0: SDA=PTE25, SCL=PTE24 — встроенный MMA8451 |
| `SPI` | SPI0 на D10–D13 (CS=D10, MOSI=D11, MISO=D12, SCK=D13) |
| `SPI_1` | SPI1 для SPI-флеш Wi-Go (S25FL216K): CS=`WIGO_FLASH_CS` (PTE4), SCK=PTB11, MOSI=PTD6, MISO=PTD7 |
| `SPI_WIFI` | SPI0 с выводом SCK на PTC5 (как разведён модуль Wi-Fi на щите) |
| SPI Flash | W25Q16/S25FL216K: JEDEC `EF 40 15` / `01 40 15` |
| I2C-датчики Wi-Go | MAG3110 (`0x0E`), MPL3115A2 (`0x60`), MMA8451 (`0x1D`) — проверено `test_sensors` |

Известные детали:

- Тактирование: внутренний FEI ~20,97 МГц (`F_CPU=20971520L`).
- Прошивка OpenSDA (K20) должна быть **DAPLink v0257** (CMSIS-DAP); загрузка
  идёт через SWD/pyOCD. Если интерфейс в старом MSD/P&E режиме, сначала
  восстанавливается DAPLink (материалы `openSDA_firmware` в рабочей папке
  проекта).
- **Wi-Fi модуль на щите не поддерживается.** Модуль относится к классу Marvell
  88W8686: ему нужна загружаемая с хоста прошивка (~190 КБ) и полный стек
  libertas, что не помещается в 128 КБ Flash / 16 КБ RAM KL25Z. Библиотека
  `WicedSpi` в релиз не входит. Для Wi-Fi используйте внешний модуль (ESP-01 /
  ESP-12F) на свободных пинах UART2: `PTE22` (TX, J10.05) / `PTE23` (RX, J10.07).

## Установка у пользователей (Boards Manager)

1. Arduino IDE → **File → Preferences → Additional boards manager URLs**:
   добавьте
   ```
   https://raw.githubusercontent.com/<USER>/<REPO>/main/package_kl25z_index.json
   ```
   (в `arduino-cli`: `--additional-urls` с тем же URL).
2. Откройте **Boards Manager**, найдите **KL25Z** и установите
   `KL25Z Boards (FRDM-KL25Z + Avnet Wi-Go)`.
   Вместе с платформой автоматически ставится тулчейн `arduino:arm-none-eabi-gcc`
   версии `7-2017q4` из официального индекса Arduino.
3. Выберите плату **FRDM-KL25Z (Wi-Go)** и порт (USB CDC OpenSDA).
4. Для загрузки скетча нужен Python 3 с пакетом **pyocd**:
   ```
   python -m pip install pyocd
   ```
   Скрипт `tools/pyocd_upload.ps1` сам находит Python с установленным `pyocd`
   (PATH или `%LOCALAPPDATA%\Programs\Python\Python3xx\python.exe`).

Установленная платформа располагается в:

```
%LOCALAPPDATA%\Arduino15\packages\kl25z\hardware\kl25z\<version>\
```

> **Важно:** если раньше ядро копировалось вручную в
> `Documents\Arduino\hardware\kl25z\kl25z`, удалите или переименуйте эту папку.
> Локальная копия в sketchbook имеет приоритет над пакетом из Boards Manager и
> будет перекрывать установленную версию.

## Публикация на GitHub

В репозитории лежат:

```
package_kl25z_index.json   индекс Boards Manager (генерируется скриптом)
build_release.ps1          сборка архива платформы и индекса
README.md
src/                       исходники платформы (то, что попадает в архив)
dist/kl25z-<version>.zip   готовый архив релиза (генерируется скриптом)
```

Порядок публикации:

```powershell
# 1. Подставьте свои данные: URL репозитория используется в ссылке на архив,
#    maintainer/email попадут в индекс.
.\build_release.ps1 -Version 1.0.0 `
    -RepoUrl  'https://github.com/<USER>/<REPO>' `
    -Maintainer 'Ваше Имя' `
    -Email    'you@example.com'

# 2. Загрузите файлы в репозиторий GitHub (ветка main).
git init
git add package_kl25z_index.json README.md build_release.ps1 src dist
git commit -m "KL25Z Arduino platform 1.0.0"
git branch -M main
git remote add origin https://github.com/<USER>/<REPO>.git
git push -u origin main

# 3. Создайте GitHub Release с тегом v1.0.0 и прикрепите архив.
gh release create v1.0.0 dist/kl25z-1.0.0.zip --title "KL25Z 1.0.0" --notes "First release"
```

Скрипт `build_release.ps1`:

- копирует содержимое `src/` в `dist/kl25z/` и убирает из `platform.txt`
  машинно-зависимый путь компилятора (заменяет на
  `{runtime.tools.arm-none-eabi-gcc.path}/bin/`), флаг `-std=gnu++17` (на
  `gnu++11`, понятный GCC 7.2.1) и обратные слэши в путях;
- упаковывает `dist/kl25z/` в `dist/kl25z-<version>.zip`
  (внутри архива один корневой каталог `kl25z/` — именно так Boards Manager
  распаковывает архивы платформ);
- считает SHA-256 и размер ZIP, записывает их в `package_kl25z_index.json`
  вместе с URL
  `https://github.com/<USER>/<REPO>/releases/download/v<version>/kl25z-<version>.zip`;
- проверяет, что индекс — валидный JSON.

После публикации можно проверить установку из командной строки:

```powershell
arduino-cli core update-index --additional-urls https://raw.githubusercontent.com/<USER>/<REPO>/main/package_kl25z_index.json
arduino-cli core install kl25z:kl25z --additional-urls https://raw.githubusercontent.com/<USER>/<REPO>/main/package_kl25z_index.json
arduino-cli compile --fqbn kl25z:kl25z:frdm_kl25z test_sensors
```

### Выпуск новой версии

1. Внесите изменения в `src/` (или синхронизируйте из рабочей копии ядра).
2. Запустите `build_release.ps1` с новым `-Version`, например `1.0.1`.
3. Закоммитьте обновлённый `package_kl25z_index.json` и `dist/kl25z-1.0.1.zip`.
4. Создайте релиз с тегом `v1.0.1` и прикрепите к нему `dist/kl25z-1.0.1.zip`.

Если исходники ядра лежат в другом месте, укажите их явно:
`.\build_release.ps1 -Version 1.0.1 -Source 'C:\path\to\platform'`.

## Загрузка скетчей

`boards.txt` использует инструмент `pyocd_upload`, который вызывает
`tools/pyocd_upload.ps1` и выполняет:

```
python -m pyocd flash -t kl25z -M under-reset -e chip --base-address 0 <image.bin>
```

Требования и особенности:

- Плата подключена, OpenSDA работает в режиме DAPLink (CMSIS-DAP).
- Python 3 с `pyocd` (`python -m pip install pyocd`); при необходимости
  поправьте список кандидатов в начале `tools/pyocd_upload.ps1`.
- Закройте Serial Monitor перед прошивкой, если порт занят другим процессом.
- `tools/msd_upload.ps1` оставлен как резервный вариант для плат с прошивкой
  OpenSDA в режиме накопителя (mbed/P&E MSD), но в `boards.txt` он не подключён.

## Проверка на реальной плате

Скетч `test_sensors` из рабочей папки проекта:

- сканирует `Wire` (I2C1) и `Wire1` (I2C0);
- читает `WHO_AM_I` у MAG3110, MPL3115A2, MMA8451;
- читает JEDEC ID SPI-флеш через `SPI_1`;
- мигает синим светодиодом (`LED_BUILTIN`).

Ожидаемый вывод в Serial (115200): адреса `0x0E`, `0x60` в `Wire`, `0x1D` в
`Wire1`, `WHO_AM_I` `0xC4`/`0xC4`/`0x1A`, JEDEC `0xEF 0x40 0x15` (W25Q16) или
`0x01 0x40 0x15` (S25FL216K).

## Структура `src/`

```
boards.txt, platform.txt
cores/kl25z/       Arduino core: Print/Stream, HardwareSerial, Wire (Wire, Wire1),
                   SPI (SPI, SPI_1, SPI_WIFI), wiring_*, WInterrupts,
                   startup_kl25z.c, kl25z.ld, CMSIS и заголовки MKL25Z4
system/            CMSIS + device headers (подключаются через -I)
variants/frdm_kl25z/pins_arduino.h
tools/             pyocd_upload.ps1 (+ резервный msd_upload.ps1)
```

## Лицензии и благодарности

- CMSIS (`core_cm0plus.h`, `cmsis_gcc.h` и др.) — © Arm Limited, Apache-2.0.
- Заголовки и стартовый код MKL25Z4 — © NXP Semiconductors, BSD-3-Clause.
- Остальной код ядра и скрипты — проект FRDM_KL25Z.
