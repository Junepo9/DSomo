# Interpreter Momentum Benchmark Baseline (Phase 1)

Date: 2026-12-17
Tree: Phase 1 (`agent1/phase1-cpu-bus`)

## Workload

`make bench` builds `bench/core_bench.c` into `build/core_bench` and runs two
deterministic 4-instruction loops from main RAM (`0x02000000`):

- ARM9 ARM-mode loop: `ADD`, `EOR`, `LDR`, `B` (1 cycle, 1 cycle, 3 cycles,
  3 cycles per iteration including the taken branch).
- ARM9 Thumb-1 loop: `ADDS`, `EORS`, `LDR`, `B` (same per-instruction path).

Each loop executes 10,000,000 instructions after a 10,000-instruction warm-up.
Timing uses `clock_gettime(CLOCK_MONOTONIC)` around the interpreter loop only.
Default build flags: `-std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror`.

## Host environment

On-device Termux host, Android/aarch64, CPU: ARM Cortex-A53 (MIDR
`0x410fd034`, part `0xd03`, 4 cores, `AArch64 Processor rev 2`), `clang`
21.1.8 (`cc` -> clang). This is a development baseline, not the Android
device target measurement.

Build flags used for this baseline (`make bench`): core and bench compiled
with `-Icore -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror`; linked with
the host `cc` default linker flags; no architecture-specific `-march` or
LTO flags. Rebuild with `make clean && make bench`.

## Results (five consecutive runs)

| Run | ARM9 ARM MIPS | Thumb-1 MIPS |
|---|---:|---:|
| 1 | 5.73 | 9.34 |
| 2 | 5.41 | 9.44 |
| 3 | 5.75 | 9.20 |
| 4 | 5.67 | 9.47 |
| 5 | 5.73 | 9.34 |
| Mean | 5.66 | 9.36 |

`build/core_test --trace-timing` on the small Phase 1 loop reports 26
instructions and `total_cycles=26` with histogram `1:26`.

## Comparison with §6

The master specification §6 targets real-time/playable performance comparable
to DraStic-class emulators; that target relies on the Phase 5/6 dynarec and
GPU/audio pipeline, not the Phase 1 portable interpreter. This baseline
establishes a reproducible starting point: single-threaded ARM9 interpreter
throughput is ~5.7 ARM MIPS and ~9.4 Thumb MIPS on the host. Cycle-accounting
and trace output are correct, and no §6 emulator-level performance claim is
made yet.

## Reproduce

```sh
make bench          # or: ./build/core_bench [steps]
```

CI runs `make bench` on every push/PR so regressions in the interpreter are
visible in job logs.
