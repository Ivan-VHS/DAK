# VentuSample — UI/UX Profile — Stage 0.5

**Stage convention:** [Product Stage Naming Standard](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/STAGE_NAMING_STANDARD.md).  
**Shared standard:** [Duck UI/UX Foundation — Stage 0.1](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/UI_UX_STAGE_0_1.md).


### VentuSample — локальная реализация

- Основной путь остаётся: выбрать звуковую задачу → настроить параметры → выбрать источник/папку → создать pack → проверить WAV и manifest.
- Все поля, слайдеры, вкладки и кнопки получают доступные имена; часто используемые кнопки и поля сохраняют удобную область попадания и видимый focus state.
- В интерфейсе есть честное состояние генерации: indeterminate progress не выдаёт фиктивный процент, а завершение подтверждается только по результату worker.
- Список файлов и журнал ограничены/виртуализируются; двойной запуск генерации предотвращён; результаты доступны без потери контекста настроек.
- Qt timers/animations не запускаются в DSP callbacks, audio buffers или генераторном worker; только UI thread получает визуальную обратную связь.

