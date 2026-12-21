# BeatSaberPartyTracker — исправление v0.4.2

Патч исправляет две ошибки из GitHub Actions run 50803274573:

1. `src/main.cpp`: подключает `scotland2/shared/modloader.h`, где объявлен `MOD_EXPORT_FUNC`.
2. `src/gameplay_hooks.cpp`: копирует `UnityW<BeatmapCharacteristicSO>` в локальную переменную вместо недопустимого `const_cast` к обычному указателю. Вызов getter остаётся прежним.

## Применение

Открой файл `fix.patch` и внеси две замены в соответствующие файлы репозитория:

- в `src/main.cpp` добавь include после `scotland2/shared/loader.hpp`;
- в `src/gameplay_hooks.cpp` замени две строки с `const_cast` на две строки из патча.

После этого загрузи изменения в GitHub и запусти `Quest ARM64 build`.

Патч устраняет только ошибки, показанные в логе этого запуска. Он не доказывает, что следующие этапы компиляции или runtime-хуки уже исправны.
