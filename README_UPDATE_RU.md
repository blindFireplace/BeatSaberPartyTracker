# Обновление v0.4.0 — первые игровые хуки и локальная история

## Что добавлено

- Отслеживание старта песни и завершения стандартного solo gameplay.
- Запись score, max combo, rank и full combo.
- Сохранение каждой попытки в `attempts.jsonl`.
- Загрузка истории при старте и восстановление открытой попытки как `interrupted`.
- Пока используется профиль `Player 1`.

## Загрузка в GitHub

Заменить файлы из архива в соответствующих путях проекта. Новые файлы:
- `include/gameplay_hooks.hpp`
- `src/gameplay_hooks.cpp`

Изменённые файлы:
- `CMakeLists.txt`
- `qpm.json`
- `include/main.hpp`
- `include/jsonl_storage.hpp`
- `src/main.cpp`
- `src/jsonl_storage.cpp`
- `tests/tracker_tests.cpp`
- `docs/IMPLEMENTATION_STATUS.md`
- `docs/BUILD_AND_API_STATUS_RU.md`

После загрузки дождаться обеих CI-задач и прислать полный лог Quest ARM64 build, если он упадёт.

## Ограничения

Это первая версия runtime-интеграции, а не готовый `.qmod`. CI подтверждает компиляцию, но не подтверждает работу хуков в игре. Перед установкой нужно добавить и проверить QMOD-упаковку. Accuracy и UI выбора игрока ещё не подключены.
