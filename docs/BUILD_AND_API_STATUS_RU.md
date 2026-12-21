# Beat Saber Party Tracker — этап 0.3.0

## Что добавлено

- QPM package metadata для проекта.
- QMOD manifest template для Beat Saber `1.40.6_6407`.
- CMake/Android NDK scaffold с ABI `arm64-v8a`.
- Scotland2 entry points: `setup`, `load`, `late_load`.
- Зависимости закреплены по версиям, совместимым с ранее указанным окружением:
  - beatsaber-hook `6.4.2`
  - bs-cordl `4006.0.0`
  - BSML `0.4.53`
  - custom-types `0.18.3`
  - Scotland2 `0.1.6`

## Чего этот этап НЕ делает

Это пока не готовый игровой мод и не проверенный `.qmod`.

- Нет UI выбора игрока.
- Нет подписки на игровые события.
- Нет подключения tracker core к Beat Saber.
- Нет Quest persistent storage integration.
- Нет подтверждённой ARM64-сборки в CI и установки на гарнитуру.

`setup/load/late_load` — только минимальные точки входа Scotland2. Лог в logcat подтверждает загрузку bootstrap, но не работу трекера.

## Следующая техническая задача

До реализации gameplay hooks нужно:
1. Проверить компиляцию bootstrap на точных версиях зависимостей.
2. Проверить, что QPM формирует корректный QMOD manifest и включает только нужную библиотеку.
3. Добавить тонкий адаптер к `StandardLevelGameplayManager` из bs-cordl `v4006.0.0`.
4. Отдельно проверить жизненный цикл делегатов и безопасное получение экземпляра менеджера.
5. После этого подключать `Tracker` и BSML UI.

## Ссылки на проверенные API

- bs-cordl tag `v4006.0.0`: https://github.com/QuestPackageManager/bs-cordl/tree/v4006.0.0
- `StandardLevelGameplayManager`: https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__StandardLevelGameplayManager_def.hpp
- `LevelCompletionResults`: https://github.com/QuestPackageManager/bs-cordl/blob/v4006.0.0/include/GlobalNamespace/zzzz__LevelCompletionResults_def.hpp
- BSMG Quest modding guide: https://bsmg.wiki/modding/quest/intro.html

## Подтверждённые объявления API 1.40.6

В `StandardLevelGameplayManager` доступны события:
- `levelWillStartIntroEvent`
- `levelDidStartEvent`
- `levelFinishedEvent`
- `levelFailedEvent`

Также доступны `get_levelEndStateType()` и методы add/remove для перечисленных событий.

`LevelCompletionResults` содержит, среди прочего:
- `modifiedScore`
- `multipliedScore`
- `rank`
- `fullCombo`
- `maxCombo`
- `levelEndStateType`
- `levelEndAction`

Тип завершения уровня различает `Cleared`, `Failed`, `Incomplete`; действие завершения включает `None`, `Quit`, `Restart`.

Наличие объявлений в заголовках не доказывает, что runtime-подписка уже реализована или проверена.
