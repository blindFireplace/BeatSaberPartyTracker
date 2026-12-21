# Исправление CI: отсутствует extern.cmake

## Причина

Текущий CMake-проект использует QPM legacy `qpm.json`. Файл `extern.cmake`
создаётся при восстановлении зависимостей QPM. В ошибочном workflow CMake
запускался напрямую, до `qpm restore`, поэтому `cmake/qpm.cmake` не мог
подключить `extern.cmake`.

Предупреждения о deprecated compatibility в Android NDK не являются причиной
остановки сборки.

## Что заменить

Добавьте `.github/workflows/quest-build.yml` из этого архива.

Если у вас уже есть отдельный workflow, который запускает ту же ARM64-сборку,
не оставляйте оба активными: либо отключите старый workflow, либо перенесите
в него шаг `Restore QPM dependencies` перед `cmake -S . -B build`.

## Почему выбран этот action

Конфигурация проекта пока использует legacy `qpm.json`, поэтому workflow
использует QPM action с legacy CLI (`version@^1.0.0`). Он выполняет restore
до CMake и разрешает NDK, указанный в qpm.json.

Не заменяйте `qpm.json` на `qpm2.json` в рамках этого исправления: это отдельная
миграция формата, требующая пересмотра CMake-интеграции.

## Ожидаемый результат

На следующем запуске перед CMake должен пройти шаг `Restore QPM dependencies`.
После него в корне workspace должен присутствовать `extern.cmake`, и ошибка
`include could not find requested file: extern.cmake` должна исчезнуть.

Это исправление устраняет именно текущую ошибку порядка шагов. Оно не
подтверждает, что весь мод уже собирается или что QMOD готов к установке.
