# Potreby — интеграция аудио v1

## Runtime состав

- 22 оригинальные длинные OST-композиции WAV (PCM16LE, mono, 22 050 Hz), созданные внутренним C++20-генератором.
- 15 голосовых клипов для канонического ростера: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max, Shcherbaty.
- 23 общих боевых/UI SFX WAV и 11 ambience/arena WAV.
- 3 дополнительных impact-варианта из Potreby Audio: classic arcade, neo digital, heavyweight cinematic.

Пользовательские MP3-референсы остаются в Library в статусе reference/hold до документирования прав. 16 старых sfx_power_* не сопоставляются текущему ростеру, чтобы не переносить имена и звуковые профили выведенных из употребления персонажей.

## Маршрутизация событий

PotrebyAudioSystem работает только в Qt host/presentation layer:

- fighter select: ui_move, ui_select, ui_confirm, menu OST;
- match start: следующий трек из battle playlist и sfx_round_start;
- ACTIVE, HITSTUN, BLOCKSTUN, KO: голос текущего бойца;
- подтверждённый HITSTUN: hit SFX/impact по Light, Heavy или Special;
- BLOCKSTUN: guard SFX;
- низкое здоровье и новый combo count: sfx_low_hp, sfx_combo_confirm;
- завершение матча: victory/defeat SFX и соответствующий OST;
- pause/resume: отдельные SFX; F2 включает/выключает аудио.

Музыка переключается двумя парами QMediaPlayer/QAudioOutput с crossfade 900 ms. Короткие SFX и голоса — QSoundEffect. PCM16LE-банки декодируются в WAV в пользовательский CacheLocation.

Аудиосистема не вызывается из potreby_match_step, не изменяет состояние PotrebyMatch, RNG, hash/digest или replay. Номер следующего OST — локальный счётчик presentation слоя.

## Установка библиотечных файлов

Скачайте Potreby_Audio_Runtime_v1.zip и скопируйте его assets/audio/ в projects/potreby/assets/audio/. Сохраняйте имена каталогов. Код обнаруживает build/install пути автоматически; для нестандартного расположения задайте POTREBY_AUDIO_DIR.

## Проверка

tests/potreby_audio_assets_test.py проверяет наличие 22 OST, SHA-256, WAV PCM формат, 15 голосов/ростер и дополнительные SFX. Структурный smoke-test не заменяет финальное прослушивание уровней громкости, частотной маскировки и переходов на целевом устройстве.
