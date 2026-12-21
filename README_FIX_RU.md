# Исправление v0.3.2 — порядок подключения QPM

## Что изменено
- `project()` и `add_library()` теперь выполняются до подключения `extern.cmake`.
- Убран `cmake_language(DEFER ...)` из `cmake/qpm.cmake`.
- QPM dependency settings применяются после создания цели `beatsaber-party-tracker`.

Это адресует ошибку из Actions, где CMake пытался использовать `PRIVATE` как имя цели:
`Cannot specify include directories for target "PRIVATE"`.

## Как применить
Заменить в репозитории:
- `CMakeLists.txt`
- `cmake/qpm.cmake`

Остальные файлы не менять.

Убедиться, что workflow по-прежнему выполняет `qpm restore` до `cmake -S . -B build`.

## Важное ограничение
Это исправление порядка CMake-конфигурации. Оно не подтверждает, что ARM64-компиляция пройдёт, и не создаёт готовый QMOD. Следующий запуск Actions покажет, нет ли следующих ошибок в зависимостях или исходниках.
