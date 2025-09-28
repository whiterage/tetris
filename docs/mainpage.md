# BrickGame: Tetris

![C](https://img.shields.io/badge/C-11-blue) ![ncurses](https://img.shields.io/badge/ncurses-UI-green) ![tests](https://img.shields.io/badge/tests-check-brightgreen)

Мини-игра «Тетрис»: библиотека с игровой логикой (libtetris) и терминальный интерфейс на ncurses. Проект организован по принципам структурного программирования, логика вынесена в отдельную библиотеку и управляется конечным автоматом.

## ✨ Возможности

- Поле 10×20, 7 фигур, вращение и перемещение
- Очки за линии: 1/2/3/4 → 100/300/700/1500
- Уровни: +1 за каждые 600 очков (макс. 10), скорость растёт
- «Hard drop» (опустить до упора), превью следующей фигуры
- Пауза, конец игры при блокировке на спауне
- Таблица рекордов (TSV в `$HOME/.tetris_scores.tsv`), ввод имени пользователя
- Цветной CLI с «крупными пикселями» и тенью фигуры

## 🧱 Структура

brick_game/tetris/
include/ # публичные заголовки библиотеки
api.h # публичный API (КА + экспорт поля)
tetris_backend.h # внутренняя логика (core)
tetris_types.h # типы и константы
scoreboard.h # таблица рекордов
backend.c # core-реализация
shapes_back.c # битовые маски фигур
api.c # конечный автомат и API-обёртки

gui/cli/
include/
tetris_frontend.h # отрисовка, HUD, модальные экраны
input.h # маппинг getch() → signals
frontend.c
main.c
input.c

tests/ # unit-тесты (check)
Makefile # сборка, тесты, gcov_report, dvi

## ⌨️ Управление

| Клавиша | Действие         |
| ------- | ---------------- |
| ← →     | Движение фигуры  |
| Space   | Поворот          |
| ↓       | Hard drop        |
| P       | Пауза / Возврат  |
| H       | Таблица рекордов |
| Enter   | Старт / Рестарт  |
| Esc     | Выход            |

## 🔧 Сборка и запуск

```bash
make            # собрать
build/bin/tetris
```

## Установка / удаление

make install PREFIX=/usr/local
make uninstall PREFIX=/usr/local

## Тесты и покрытие

make test
make gcov_report

# отчёт: build/gcov/index.html (gcovr)

## Документация

make dvi

# открыть build/docs/html/index.html

## Конечный автомат

Состояния: START → SPAWN → FALL → (PAUSE) → GAMEOVER → START/EXIT_STATE.
Переходы обрабатываются в api.c через tetris_input().

### 📊 Диаграмма FSM

Подробная диаграмма конечного автомата доступна в файлах:
- [fsm_diagram.md](fsm_diagram.md) - Описание состояний и переходов
- [fsm_detailed_diagram.txt](fsm_detailed_diagram.txt) - Детальная ASCII диаграмма
- [fsm_mermaid.md](fsm_mermaid.md) - Интерактивная диаграмма Mermaid
- [fsm_plantuml.puml](fsm_plantuml.puml) - Диаграмма PlantUML

**Основные состояния:**
- **START** - Ожидание начала игры
- **SPAWN** - Создание новой фигуры
- **FALL** - Основное игровое состояние
- **PAUSE** - Приостановка игры
- **GAMEOVER** - Конец игры
- **EXIT_STATE** - Выход из программы
