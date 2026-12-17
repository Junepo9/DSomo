# Phase 2 benchmark baseline

Recorded at Phase 2 start, before GPU/audio work, on Termux aarch64 with
`-std=c11 -O2 -g` and the host interpreter (`make bench`).

| Run | Time | MIPS |
| --- | --- | --- |
| ARM9 | 2.130309 s / 10,000,000 | 4.69 |
| Thumb-1 | 1.367035 s / 10,000,000 | 7.32 |

CI runners are materially faster; the Phase 1 close-out CI artifact reported
36.17 ARM / 50.10 Thumb MIPS. Phase 4 guard remains ~19.62 ARM / ~26.93 Thumb
CI MIPS; later Phase 2 measurements must be compared against the CI number,
not this device-local baseline.
