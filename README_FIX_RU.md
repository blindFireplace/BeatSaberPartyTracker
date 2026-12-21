# Исправление v0.3.5 — разделение Quest-сборки и Core tests

## Почему Core tests падали

В последнем логе Core tests выполняли обычный `cmake -S . -B build`, но корневой
`CMakeLists.txt` безусловно подключал Quest/Android toolchain и требовал
`extern.cmake`. В job Core tests QPM restore не запускался, поэтому configure
завершался ошибкой до компиляции и запуска тестов.

## Что изменено

- По умолчанию `BUILD_QUEST_MOD=OFF`: CMake собирает только переносимое ядро
  (`tracker.cpp`, `jsonl_storage.cpp`) и `tracker_tests`.
- Quest toolchain, QPM и `extern.cmake` подключаются только при
  `BUILD_QUEST_MOD=ON`.
- В Quest workflow добавлен флаг `-DBUILD_QUEST_MOD=ON`.
- Сохранено назначение `COMPILE_ID`: имя цели задаётся до подключения
  сгенерированного `extern.cmake`.

## Что загрузить на GitHub

1. Заменить корневой `CMakeLists.txt`.
2. Заменить `.github/workflows/quest-build.yml`.
3. Workflow Core tests оставить без изменений: его обычная команда
   `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` теперь выбирает host-сборку.
4. Запустить оба workflow.

## Важно

Этот патч исправляет конфигурацию двух CI-задач. Успешный Quest ARM64 build
пока подтверждает только сборку нативной библиотеки. Это ещё не готовый QMOD
и не подтверждение работы игрового UI/хуков на Quest.
