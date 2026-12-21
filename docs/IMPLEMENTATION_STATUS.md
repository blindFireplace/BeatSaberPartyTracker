# Implementation status

| Area | Status |
|---|---|
| Local player model and selection logic | Implemented in portable core |
| Per-attempt record model | Implemented in portable core |
| Completed / failed / abandoned / interrupted states | Data model implemented; game event detection not connected |
| JSONL serialization | Implemented in portable core |
| Persistent Quest storage | Not implemented |
| Beat Saber 1.40.6 gameplay hooks | Not implemented |
| BSML menu control | Not implemented |
| Scotland2 loadable mod entry point | Not implemented |
| Android ARM64 build | Not implemented |
| `.qmod` packaging | Not implemented |
| BeatLeader coexistence test | Not implemented |

## Why the game integration is intentionally not stubbed

A native library can compile successfully while still failing to load or doing nothing in-game. A guessed hook signature or guessed BSML API would produce a misleading artifact. The next engineering task is to verify the exact 1.40.6 generated types and the Quest BSML API, then add an adapter and a real Scotland2 entry point before enabling a `.qmod` release workflow.
