# Pytyliki — початок роботи

Стислий посібник для нових користувачів і учасників розробки.

## 1. Призначення проєкту

Pytyliki — набір інструментів на C11 для діагностики процесора та відтворюваних вимірювань. Він зчитує відомості про процесор і пам’ять, виконує обмежені CPU-, memory- та числові навантаження, а результати зберігає у версіонованому JSON-конверті pytyliki.report.v1. Підтримуваний Workbench використовує нативний CLI та настільний інтерфейс на Python/Tk.

**Важливе обмеження:** перевірка обладнання виконується лише для читання. Pytyliki не змінює частоти й напругу, прив’язку до ядер, планування завдань, прошивку чи стан пристроїв. Звіт про можливості не доводить виконання кожної зазначеної інструкції, а результат тесту не є універсальним рейтингом обладнання.

## 2. Вимоги

- CMake 3.16 або новіший.
- Компілятор C11: GCC, Clang або MSVC.
- Git.
- Python 3.10+ і Tkinter для настільного Workbench.
- Опублікований автономний настільний пакет наразі орієнтований на Windows.

## 3. Збирання нативної частини Workbench

Windows / MSVC:

~~~powershell
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release --target pytyliki-workbench-cli
.\build\Release\pytyliki-workbench-cli.exe --profile --json
~~~

Linux / GCC або Clang:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --target pytyliki-workbench-cli
./build/pytyliki-workbench-cli --profile --json
~~~

## 4. Перший запуск вимірювань

Отримайте профіль системи лише для читання:

~~~sh
pytyliki-workbench-cli --profile --json
~~~

Запустіть обмежений набір вимірювань (кількість повторів — від 1 до 10):

~~~sh
pytyliki-workbench-cli --suite --repeat 3 --json
~~~

У Windows використовуйте виконуваний файл із build/Release/, якщо команда недоступна через PATH. Для порівняння результатів зберігайте відомості про систему, збирання, навантаження та кількість повторів. Набір містить прогрів і контрольні суми.

## 5. Запуск настільного Workbench

Установіть Python 3.10+ із Tkinter і запустіть інтерфейс із дерева вихідного коду:

~~~sh
python desktop/pytyliki_desktop.py
~~~

Автономну версію для Windows можна знайти на сторінці [GitHub Releases](https://github.com/Ivan-VHS/Pytyliki/releases).

## 6. Що читати далі

Перегляньте [першу збірку та інтерпретацію результатів](docs/ONBOARDING.md), [архітектуру](docs/ARCHITECTURE.md), [матрицю функцій](docs/FEATURES.md) і [межі безпеки та довіри](docs/SECURITY_AND_TRUST_BOUNDARIES.md). Перед змінами ознайомтеся з [CONTRIBUTING.md](CONTRIBUTING.md).

## Чекліст першого внеску

1. Створіть окрему гілку.
2. Зберігайте режим читання системних даних і обмеженість навантажень.
3. Додайте або оновіть тест для змінюваної поведінки.
4. Запустіть відповідне збирання та тести.
5. У pull request зазначте ОС, компілятор, команду та відтворюваний результат.
