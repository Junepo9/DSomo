# Phase 2 post-GPU/audio benchmark

Recorded on the same Termux Android/aarch64 host as
[`phase2-baseline.md`](phase2-baseline.md) after the GPU, SPU/audio and Android
integration changes, using the existing `bench/core_bench.c` binary
(10,000,000 instructions per loop, `-std=c11 -O2 -g -Wall -Wextra -Wpedantic
-Werror`).

## Results (five consecutive runs after rebuild)

| Run | ARM9 ARM MIPS | Thumb-1 MIPS |
|---|---:|---:|
| 1 | 4.24 | 6.93 |
| 2 | 4.68 | 7.26 |
| 3 | 4.69 | 7.24 |
| 4 | 4.63 | 7.25 |
| 5 | 4.70 | 7.24 |
| Mean | 4.59 | 7.18 |
| Median | 4.68 | 7.25 |

The first run followed device wake-up/rebuild; excluding it, the four steady
runs average **4.68 ARM / 7.25 Thumb MIPS**. The baseline was a single run at
**4.69 ARM / 7.32 Thumb MIPS**. That is **-0.3% ARM / -1.0% Thumb** on the
steady-state average, within the host's observed thermal/load variance; the
GPU/audio/input/MMU changes add no work to the `core_bench` CPU loop (the
benchmark only resets and steps ARM9/Thumb instructions). The Phase 4 CI
anchor (~19.62 ARM / ~26.93 Thumb MIPS) is recorded by the unchanged
`make bench` CI step. The Phase 2 branch CI run reported **18.78 ARM / 26.95
Thumb MIPS**, within 1.5% of the preceding merged-main CI run (19.03 / 27.33)
and the Thumb guard. Artifact: `host-bench-output` from
[CI run 49983759804](https://github.com/Junepo9/DSomo/actions/runs/49983759804).

## Trace timing

`./build/core_test --trace-timing` is unchanged:

```
trace-timing: total_cycles=26
trace-timing: histogram (cycles:count): 1:26
```

## Reproduction

```sh
make clean && make test
make bench            # repeat 5 times; values are printed per run
./build/core_test --trace-timing
```
