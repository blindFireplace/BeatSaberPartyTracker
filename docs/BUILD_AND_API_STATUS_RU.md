# Beat Saber Party Tracker — этап 0.4.0

## Добавлено

- Подключены хуки `GameplayCoreInstaller::InstallBindings`, `GameSongController::StartSong` и `StandardLevelScenesTransitionSetupDataSO::Finish` из `bs-cordl v4006.0.0`.
- Идентификатор карты формируется из level ID, characteristic и difficulty.
- При старте песни создаётся и сразу сохраняется открытая попытка.
- При завершении записываются статус, multiplied score, max combo, rank и full combo.
- Реализовано чтение JSONL истории при загрузке.
- Незавершённые записи при следующем запуске помечаются `interrupted`.
- Данные хранятся в persistent data directory мода.

## Ограничения этой версии

- Пока создаётся один профиль `Player 1`; UI управления несколькими игроками ещё не реализован.
- Accuracy остаётся `null`: источник максимального возможного результата ещё не подключён, поэтому процент не вычисляется приблизительно.
- Хуки скомпилированы на CI, но их runtime-поведение необходимо проверить на Quest.
- QMOD упаковка и установка через MBF пока не добавлены.
- Совместная работа с BeatLeader 0.8.71 ещё не проверена на устройстве.

## Подтверждённые объявления bs-cordl v4006.0.0

- `GameplayCoreInstaller::InstallBindings()` доступен и предоставляет `GameplayCoreSceneSetupData`, в котором находятся `beatmapKey` и `beatmapLevel`.
- `GameSongController::StartSong(float)` доступен как точка фактического старта песни.
- `StandardLevelScenesTransitionSetupDataSO::Finish(LevelCompletionResults*)` получает итоговые результаты.
- `LevelCompletionResults` содержит `multipliedScore`, `rank`, `fullCombo`, `maxCombo`, `levelEndStateType` и `levelEndAction`.

Ссылки:
- https://github.com/QuestPackageManager/bs-cordl/tree/v4006.0.0
- https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__GameplayCoreInstaller_def.hpp
- https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__GameplayCoreSceneSetupData_def.hpp
- https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__GameSongController_def.hpp
- https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__StandardLevelScenesTransitionSetupDataSO_def.hpp
- https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__LevelCompletionResults_def.hpp
