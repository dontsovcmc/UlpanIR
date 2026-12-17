# Коды селфи-пультов Bluetooth: что понимают камеры телефонов

Исследование по открытым источникам, на телефонах не проверено. Что из него взято в прошивку — `docs/ble_protocol.md`.

## Главное

- Штатные камеры iPhone и Android снимают по **Consumer 0x0C / 0xE9 (Volume Increment)**. Отдельные коды «для iPhone» и «для Android» не нужны.
- **0xEA (Volume Decrement)** — тоже затвор; на iPhone удержание пишет видео (QuickTake).
- **Кода «сменить камеру» (фронт/тыл) нет** ни на iPhone, ни на Android. Стабилизаторы делают это через своё приложение или Apple DockKit (MFi), не через HID.
- Зум, фокус, клавиша Camera есть в HID и доходят до Android 14+, но штатные камеры Pixel, Samsung, Xiaomi их не обрабатывают (не подтверждено). iPhone их не принимает.

## iPhone

- В камеру проброшены только клавиши громкости: HID-громкость идёт тем же путём, что физические кнопки ([Apple DTS, форум 764062](https://developer.apple.com/forums/thread/764062)).
- Volume Down — основное действие камеры, Volume Up — дополнительное (если не задано — тоже основное). Удержание Volume Down в режиме фото — видео QuickTake; удержание Volume Up — серия при включённой «Use Volume Up for Burst», иначе тоже видео ([WWDC25, 253](https://developer.apple.com/videos/play/wwdc2025/253/)).
- Camera Control (iPhone 16) по HID не вызвать: «The new buttons don't correspond to any public or documented HID command(s)» (Apple DTS, там же).
- Вне штатной камеры громкость доходит до приложения, только если оно приняло `AVCaptureEventInteraction`; иначе пульт просто меняет громкость.

## Android

- Ядро переводит 0xE9 в `KEY_VOLUMEUP`, `Generic.kl` — в `KEYCODE_VOLUME_UP` на Android 12–16 ([hid-input.c](https://github.com/torvalds/linux/blob/master/drivers/hid/hid-input.c), [Generic.kl](https://android.googlesource.com/platform/frameworks/base/+/refs/heads/main/data/keyboards/Generic.kl)).
- Pixel, Samsung, Xiaomi по умолчанию снимают громкостью; в настройках камеры её можно переназначить на зум — тогда она перестаёт быть затвором.
- Android 14 добавил `ZOOM_IN`, `ZOOM_OUT`, `FOCUS`; на 12–13 эти коды — `KEYCODE_UNKNOWN`.
- **Consumer 0x65 (Snapshot) не использовать:** на Android 15–16 он делает скриншот (`key usage 0x0c0065 SCREENSHOT` в Generic.kl android15).
- AOSP Camera2 (единственная открытая камера) обрабатывает громкость, CAMERA, FOCUS, DPAD; Enter, Space, зум, Record, Play/Pause игнорирует.
- Файл `Vendor_XXXX_Product_YYYY.kl` с совпавшими VID/PID заменяет всю раскладку — VID/PID пульта не должны совпадать с файлами из `frameworks/base/data/keyboards` ([source.android.com](https://source.android.com/docs/core/interaction/input/keyboard-devices)).

## Таблица кодов

| Функция | Страница / usage | iPhone, штатная камера | Android (Pixel / Samsung / Xiaomi) |
|---|---|---|---|
| Затвор | 0x0C / 0xE9 | Снимок; удержание — серия или видео | Снимок (по умолчанию) |
| Затвор 2 / видео | 0x0C / 0xEA | Снимок; удержание — видео QuickTake | Снимок |
| Enter (кнопка «Android» у AB Shutter3, шлёт Enter + 0xE9) | 0x07 / 0x28 | Ничего | Камера не снимает; в мессенджерах отправляет сообщение |
| Клавиша Camera | 0x90 / 0x21 | Ничего | `KEYCODE_CAMERA`; в штатных камерах не подтверждено |
| Snapshot | 0x0C / 0x65 | Ничего | **Скриншот на 15–16** |
| Фокус | 0x90 / 0x20 | Ничего | `FOCUS` на 14+, не подтверждено |
| Зум + / − | 0x0C / 0x22D, 0x22E | Ничего | `ZOOM_IN/OUT` на 14+, не подтверждено |
| Фронт / тыл, галерея | кода нет | — | — |
| Стрелки, Page Up / Down | 0x07 / 0x4F, 0x50, 0x4B, 0x4E | Камера не реагирует | Камера не реагирует |

## Подводные камни

- **Клавиатура в дескрипторе прячет экранную клавиатуру** и на iPhone, и на Android, пока пульт подключён; consumer-коллекция рядом не помогает ([Nordic 110404](https://devzone.nordicsemi.com/f/nordic-q-a/110404/after-connect-ble-hid-devices-to-ios-virtual-keypad-does-not-shown)). Поэтому пульт только с consumer-кодами должен представляться без keyboard-коллекции.
- **Отпускание обязательно:** после нажатия — отчёт из нулей. Держать бит, пока кнопка нажата, — удержание (видео/серия); сразу отпустить — одиночный снимок.
- **iOS 16 строже к дескриптору:** у рукоятки Fjorden массив consumer-usages перестал работать, помогли два однобитовых поля 0xEA и 0xE9 с Report ID 1 ([Nordic 92798](https://devzone.nordicsemi.com/f/nordic-q-a/92798/trigger-ios-shutter-via-ble-on-ios-16)).
- Input Report и CCCD — только на зашифрованном соединении; сопряжение через Настройки, без приложения (там же).

## Проверить на телефонах

Android: `adb shell getevent -lt` показывает, что доходит до системы; реакцию камеры смотреть глазами. iPhone: удержание 0xEA (QuickTake) и 0xE9 (серия) на текущей iOS.
