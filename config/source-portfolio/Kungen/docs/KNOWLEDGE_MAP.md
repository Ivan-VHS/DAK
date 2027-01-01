# Kungen — knowledge map

Это читательская карта живого учебника KUNGEN Karate-dō. Она связывает доктрину школы, кихон, ката, кумитэ, авторские учебные форматы и governance-документы. Исторические факты, традиционная терминология и авторские разработки должны оставаться различимыми.

## Учебные маршруты

- Новичок: обзор школы → сборка учебника → архитектура → доктрина Okinawan New-School Shotokan → эта карта.
- Инструктор: доктрина ядра → одиночная техника и ката → партнёрские разделы и безопасность → учебная программа.
- Редактор/сопровождающий: стандарт документации → карта знаний → правила управления и контроля изменений.

[Граф документов](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/graph.json), [учебные маршруты](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/curriculum.yaml) и [глоссарий](https://github.com/Ivan-VHS/Kungen/blob/main/.knowledge/glossary.toml) являются машиночитаемыми источниками навигации.

## Канонические материалы

- [README школы](https://github.com/Ivan-VHS/Kungen/blob/main/README.md)
- [Getting started — сборка и проверка учебника](https://github.com/Ivan-VHS/Kungen/blob/main/GETTING_STARTED.md)
- [Архитектура](https://github.com/Ivan-VHS/Kungen/blob/main/ARCHITECTURE.md)
- [Доктрина Okinawan New-School Shotokan](method/okinawan-new-school-shotokan.md)
- [Единый стандарт документации](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Профиль инженерной полноты](REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)
- [История изменений](https://github.com/Ivan-VHS/Kungen/blob/main/CHANGELOG.md)

## Локальный knowledge CLI

~~~sh
python tools/repository_knowledge.py verify
python tools/repository_knowledge.py paths
python tools/repository_knowledge.py map
python tools/repository_knowledge.py search "kihon"
~~~

Проверка сверяет реальные пути документов, рёбра графа, шаги учебных маршрутов и определения словаря. Поиск работает локально по Markdown. Для стандартного TOML-парсера требуется Python 3.11 или новее.

## Правило достоверности и допуска

Граф знаний описывает навигацию, а не историческую преемственность или спортивное признание. Технические и партнёрские материалы сохраняют требования к прогрессии, контролю, безопасности и очной проверке; они не подменяют занятия с квалифицированным инструктором.
