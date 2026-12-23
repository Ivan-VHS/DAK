# Duck / Duck Anthem — загрузка, проверка и безопасный запуск

## Что делает эта версия

- Работает как загрузчик релизных пакетов Duck и Duck Anthem на Windows, macOS, Linux и Android/Termux при наличии Python 3.10+.
- Скачивает только HTTPS-манифест и выбранные по `platform` + `arch` артефакты.
- Проверяет размер и SHA-256 потоково, сохраняет файлы атомарно и формирует `launch_report.json`.
- Поддерживает offline-проверку уже загруженного набора и нулевой по записи `dry_run` по allowlist.
- Имеет .rpr flow-спецификацию, C11 host probe, POSIX и PowerShell входные точки.

## Чего эта версия не делает

Это загрузчик пакетов, а не универсальный прошивальщик. Он не разблокирует загрузчики, не выполняет `fastboot flash`, не пишет в boot/system/vendor, NVRAM, modem, SEP или калибровочные области, не меняет слот и не извлекает загруженные архивы. Режим `staged_dev` намеренно отклоняется с `E_LOCKED_CHAIN`, пока не будет реализован и независимо проверен backend точной модели/ревизии устройства.

Скачать файл на устройство и загрузить на нём другую ОС — разные задачи. На iPhone данный инструмент годится только для загрузки обычных файлов через поддерживаемый браузер/приложение; выполнение произвольного установщика или замена iOS не поддерживается этим проектом. Для Android возможная установка зависит от конкретного OEM, модели, SoC, состояния загрузчика и recovery-пути; матрица по умолчанию не объявляет ни одну модель телефона поддерживаемой.

## Требования

- Python 3.10 или новее; сторонние Python-пакеты не нужны.
- Для загрузки — HTTPS-доступ к адресу манифеста и URL артефактов.
- Для offline-проверки — локальная копия манифеста и файлов.
- Для Android — среда Termux с Python; если это недоступно, использовать браузерную загрузку файлов, не пытаться запускать этот скрипт внутри iOS.

## Быстрый старт

1. Подставьте реальные URL релизных манифестов в `config/sources.example.json` или укажите адрес напрямую.
2. Скачайте Duck:

```sh
python3 scripts/duck_loader.py download \
  --product Duck \
  --manifest-url https://YOUR_RELEASE_HOST/Duck/launch_bundle.json \
  --output ./downloads \
  --allow-unsigned-dev
```

3. Скачайте Duck Anthem отдельной командой:

```sh
python3 scripts/duck_loader.py download \
  --product Duck_Anthem \
  --manifest-url https://YOUR_RELEASE_HOST/Duck-ANTHEM/launch_bundle.json \
  --output ./downloads \
  --allow-unsigned-dev
```

`--allow-unsigned-dev` нужен только для `UNSIGNED_DEV_ONLY` пакетов. Не используйте его для релизов, которым требуется аутентификация издателя. Проверка SHA-256 доказывает соответствие файла манифесту, но сама по себе не доказывает подлинность издателя или манифеста.

## Офлайн-проверка

```sh
python3 scripts/validate_launch_bundle.py \
  --manifest ./downloads/Duck/VERSION/launch_bundle.json \
  --root ./downloads/Duck/VERSION \
  --allow-unsigned-dev
```

Валидатор проверяет размер, отсутствие path traversal, уникальность имен/путей, SHA-256 и встроенный SBOM-контракт `Duck-SBOM-v1` (полное покрытие пакетов, build origin, tool version, license/dev-only classification). Манифесты читаются в UTF-8 с поддержкой BOM; дублирующиеся JSON-ключи запрещены.

## Dry-run по target matrix

```sh
python3 scripts/duck_loader.py plan \
  --manifest ./downloads/Duck/VERSION/launch_bundle.json \
  --root ./downloads/Duck/VERSION \
  --matrix config/target_matrix.example.json \
  --target-id download-only-host \
  --mode dry_run \
  --report ./downloads/Duck/VERSION/launch_report.json
```

`download-only-host` не является профилем телефона. Это демонстрационный профиль только для проверки локального набора. Реальный телефон получает `E_UNLISTED_TARGET`, пока его точный `target_id`, SoC, ревизии платы, карта разделов, политика rollback и путь восстановления не внесены после испытаний.

## Матрица профилей

`schemas/target_matrix.schema.json` задаёт `family`: `android_aosp`, `linux_mobile`, `ios_diag_sim`, `custom_dev`; точные `soc`, `board_revisions`, `launch_modes_allowed`, `partitions`, `min_battery_pct`, `anti_rollback_policy`, `recovery_entry`, `device_install_enabled`.

Поддерживаемые профили должны иметь доказанные карты разделов и проверенный recovery-путь. Экспериментальные профили могут разрешать только `probe_only` и `dry_run`. Неизвестные/заблокированные цели отвергаются до любых операций с устройством.

## Коды отказа

| Код | Что произошло | Действие |
|---|---|---|
| `E_OK` | Размеры, хеши и разрешённый режим проверены | Сохранить audit digest; это не разрешение на прошивку |
| `E_NO_DEVICE` | Нет backend/устройство недоступно | Не повторять попытки бесконечно; использовать только утверждённый backend |
| `E_UNLISTED_TARGET` | Профиль не найден или нет host-артефакта | Добавить проверенный профиль/артефакт либо остановиться |
| `E_LOCKED_CHAIN` | Режим запрещён, unsigned-пакет без флага или нет signature policy | Не обходить secure boot; перейти в `probe_only`/`dry_run` |
| `E_ANTI_ROLLBACK` | Нарушен минимальный rollback index | Нужен одобренный совместимый пакет |
| `E_MANIFEST_INVALID` | Схема, путь, тип или дубликат некорректен | Отклонить манифест |
| `E_HASH_MISMATCH` | SHA-256 отличается | Удалить/карантинировать файл и скачать заново |
| `E_PART_OVERLAP` | Ошибка геометрии разделов | Исправить проверенную карту; запись не выполнять |
| `E_POWER_LOW` | Недостаточное питание | Стабилизировать питание и повторить preflight |
| `E_THERMAL_HOLD` | Перегрев | Охладить устройство и повторить preflight |
| `E_SLOT_AMBIGUOUS` | Состояние A/B слотов неоднозначно | Не менять слот; ручная диагностика |
| `E_STAGE_ABORTED` | Отмена/тайм-аут/ошибка этапа | Сохранить отчет; устройство не изменено |
| `E_NETWORK` | Сетевая ошибка | Проверить HTTPS и повторить ограниченное число раз |
| `E_SOURCE_INVALID` | Небезопасный URL/redirect | Исправить источник на HTTPS без credentials |
| `E_SIZE_MISMATCH` | Нет файла, файл обрезан или размер не совпал | Удалить неполный файл и скачать заново |

## Recovery / DFU / fastboot

- **Android:** используйте только официальную документацию производителя для конкретной модели. Разблокировка bootloader может стереть пользовательские данные. Этот проект не отправляет unlock/flash-команды.
- **iPhone/iPad:** используйте официальные процедуры Apple Recovery/DFU для восстановления подписанной системы. Этот проект не пытается обходить Apple Secure Boot и не является dual-boot installer.
- **Linux/custom dev kit:** добавлять profile только с подтвержденной таблицей разделов, secure-boot policy, rollback floor и документированным recovery-путём.

## Логи и приватность

`launch_report.json` содержит версию инструмента, platform/arch, целевой профиль, этапы проверки, код ошибки и SHA-256 отчёта. Серийные номера, токены, содержимое переменных окружения и абсолютные пути хоста не собираются намеренно. Не добавляйте их в манифест или CI logs.

## Ограничение доверия

В этой версии реализованы HTTPS transport checks и SHA-256 integrity. Политика подписи издателя ещё не подключена: манифест с `SIGNATURE_REQUIRED` будет остановлен. Перед production-публикацией нужно закрепить механизм проверки provenance/attestation (например, отдельный Sigstore/cosign policy), публичный trust root и процедуру ротации ключей. Нельзя считать checksum, полученный с того же недоверенного сервера, полноценной подписью релиза.