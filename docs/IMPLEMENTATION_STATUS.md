# Implementation status

| Area | Status |
|---|---|
| Local player model and selection logic | Core implemented; runtime currently creates the initial `Player 1` profile |
| Per-attempt record model | Implemented in portable core |
| Completed / failed / abandoned / interrupted states | Connected to standard solo gameplay start and finish hooks; needs on-device validation |
| Song identity | Captured from `GameplayCoreSceneSetupData` (level ID, characteristic, difficulty) |
| Score / max combo / rank / full combo | Captured from `LevelCompletionResults` |
| Accuracy | Not yet connected; intentionally left null rather than estimated |
| JSONL serialization | Implemented in portable core |
| Persistent Quest storage | Writes and loads `attempts.jsonl` in the mod data directory |
| Crash recovery | Open attempts are persisted at song start and recovered as interrupted on next load |
| Beat Saber 1.40.6 gameplay hooks | Added against bs-cordl v4006.0.0; requires Quest runtime testing |
| BSML player selector | Not implemented |
| `.qmod` packaging | Not implemented |
| BeatLeader coexistence test | Not yet performed |

## Runtime event path

1. `GameplayCoreInstaller::InstallBindings` captures the current beatmap identity.
2. `GameSongController::StartSong` opens and immediately persists an attempt.
3. `StandardLevelScenesTransitionSetupDataSO::Finish` finalizes it as completed, failed, or abandoned and stores the available result fields.
4. On the next mod load, any record left open is marked interrupted.

The first runtime iteration intentionally creates one local profile named `Player 1`. Multi-profile management and the in-menu selector are the next UI task. Accuracy is not calculated until a reliable maximum-score source is connected.
