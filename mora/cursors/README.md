# DAK Cursor System v1

Единый профиль указателя для **Mora** и **DAK Settings Center**. Обе панели используют одинаковые идентификаторы тем и параметры; C11-контракт проверяет границы профиля перед передачей системному адаптеру.

## Входит в слой
- 20 тем в `themes.v1.json` и общий набор из 16 семантических ролей.
- Версионированная JSON-схема профиля и описание IPC операций.
- C11 API в `foundation/dak_cursor_profile.h` для defaults / validation / normalization.
- Mora Control: тема, размер, масштаб, скорость анимации, контрастность, обводка, reduced motion и след; профиль сохраняется в настройках Mora.
- Native Settings Center: те же 20 theme IDs и значения размеров/доступности. Исторические `input.pointerSize` и `input.pointerTheme` остаются совместимыми ключами.

## Единые правила
- Default: `mono-signal`, 32 logical px, system scaling.
- Theme ID — стабильный ключ, а не локализованная подпись.
- Размер: 16–96 px; animation speed: 25–200%.
- `reducedMotion` отключает анимацию и след независимо от темы.
- High contrast и outline требуют поддержки renderer; след выключен по умолчанию.
- Курсор и его анимация относятся к user-space/session/compositor, а не к ядру.

## Текущий статус
Настройки Mora и native Settings Center подготовлены как общий профиль/каталог; C11-контракт и тесты подключаются через CMake. **Реальное системное переключение пока не заявляется:** compositor cursor backend и endpoint `dak-cursor-service` ещё не реализованы. До их появления изменение параметров сохраняется как preference и отражается в UI preview.

Следующий этап: compositor adapter, атомарное применение profile revision, проверка ресурсов, Xcursor backend и Windows CUR/ANI adapter там, где поддерживаются.
