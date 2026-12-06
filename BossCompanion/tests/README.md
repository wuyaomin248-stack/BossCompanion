# BossCompanion offline regressions

Run from the repository root on Windows with Python 3.11+ and MinGW-w64 GCC available on PATH:

```powershell
python BossCompanion/tests/run.py
```

The runner stages a copy of `BossCompanion/plugin.c` under `BossCompanion/out/tests/`, compiles each fixture with `-Wall -Wextra -Werror` and the bundled public SDK, and verifies the production source SHA-256 is unchanged. Generated files are ignored by Git. The process exits nonzero if a fixture fails; the full result is written to `BossCompanion/out/tests/result.json`.

There are 12 fixture executions (10 C fixtures, with three lifecycle modes). They cover public ABI and service contracts, inherited field lookup, IL2CPP argument marshalling, summon ownership and removal, signed entity IDs, combat re-entry and rate limiting, native graph activation, asynchronous tasks, startup recovery, immediate scan-error publication, growth-level selection, local control, batch dispatch, attack scaling, and aggro restoration.

The health-before-combat fixture runs the real `track()` path for five cases: zero and negative HP while out of battle, a living-to-dead transition, failed HP reads, and zero HP before native initialization. It verifies removal read-back before a slot becomes reusable.

These are offline integration-contract fixtures. They create no game entity and do not verify actual damage, complete boss phase skills, sustained multi-companion combat, dungeon progression, or reward settlement.
