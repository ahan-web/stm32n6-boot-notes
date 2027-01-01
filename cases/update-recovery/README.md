# Which pair survives an interrupted update?

Stop after saving the new weights. The staging area holds **6/empty**, the next boot still selects **5/5**, and the download has already finished. The selector changes only after the **6/6** pair passes the destination check. A separate report tells us what actually ran.

[State transitions and assumptions](spec.md) · [C11 replay](replay.c) · [Tests](tests/test_replay.c) · [Release and recovery checks](release-checklist.md)

## What the host run showed

All **40 interruption cases across 8 paths** ended with the same stored fields as their uninterrupted controls. That includes matching failure flags. Two further simulated boot observations per case left the final state unchanged. On Linux x86-64 with GCC 13.3.0, three runs per build produced identical output across the strict and UBSan builds.

| Synthetic input | Decision | Evidence to retain |
| --- | --- | --- |
| Weights 6 with preprocessing 5, or the reverse | Refuse before staging either part | Incompatible offer |
| Record already 6, destination check fails | Keep 5/5 | Copy failure even though inventory says 6 |
| Selected 6/6, current report says 5/5 or 6/5 | Withhold confirmation and select 5/5 for the next boot | Unexpected pair |
| An old session reports 6/6, then a fresh report arrives but the save fails | Ignore the old report. Confirm the running pair from the fresh report with inventory still at 5. A later fresh report allows repair to 6 | Stale report and missed save, even after repair |

The counts describe deterministic checks with invented group IDs. They give no estimate of failure frequency, update time, memory consumption or model accuracy. No board, flash operation or inference runs here.

## Reproduce

From the repository root, use a POSIX shell with GCC, its UBSan runtime, `mktemp` and `cmp`. The outputs go to a fresh temporary directory.

```sh
(
    set -eu
    cd cases/update-recovery
    out=$(mktemp -d)
    for mode in strict ubsan; do
        set -- -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
        if [ "$mode" = ubsan ]; then
            set -- "$@" -fsanitize=undefined -fno-sanitize-recover=undefined
        fi
        gcc "$@" replay.c -o "$out/replay"
        gcc "$@" tests/test_replay.c -o "$out/test"
        for run in 1 2 3; do
            "$out/replay" > "$out/$mode.$run"
            "$out/test" >> "$out/$mode.$run"
            cmp "$out/strict.1" "$out/$mode.$run"
        done
        cat "$out/$mode.1"
    done
)
```

The script compares all six outputs to the first strict run and prints one copy per build. Each mode should exit zero, with no sanitizer diagnostics. The demo prints separate branches for copy failure, an old pair and a missed save. The last two demo lines show the missed inventory save and its repair.

```text
weights only -> next boot 5/5
copy failed -> record 6, next boot 5/5
old pair reported -> unconfirmed, next boot 5/5
new pair reported -> record stale (5)
new pair reported again -> active, record 6, save failure retained: yes
clean -> 6 cuts passed
old preprocessing -> 3 cuts passed
old weights -> 3 cuts passed
unknown pair -> 3 cuts passed
record ahead -> 5 cuts passed
old pair reported -> 6 cuts passed
mixed report -> 6 cuts passed
repair -> 8 cuts passed
8 paths, 40 cuts, evidence checks passed
```

## How to read the count

For each path the test interrupts once at each possible position in separate runs. A path with five saves gives six positions, including before the first and after the last. Positions shared by different paths count once per path. At each cut the test reconstructs the boot choice twice from the retained fields. If an offer already exists, it redelivers that offer and tries a conflicting one. A separate copy of each snapshot receives a stale report followed by fresh evidence.

The test harness supplies the remaining events after each cut. The replay recovers the boot choice from storage and relies on the harness to resume the update. The uninterrupted control uses the same inputs without the cut.

The [extra evidence checks](tests/test_replay.c) sit outside the count. They challenge a positive copy verdict with mismatched staged data, report the target too early and reuse a previously valid session after success.

[07 · Pair selection](../../07-model-bundle/README.md) supplies the initial counterexample. [08 · Job completion](../../08-psram-completion/README.md) and [14 · Checkpoints](../../14-watchdog-checkpoint/README.md) explain what else a runtime report would need to establish.
