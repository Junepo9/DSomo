Phase 3 benchmark deltas
========================

**CI measured MIPS (10M instructions)**
- ARM9: 4.36 MIPS (baseline: 4.36 MIPS)
- Thumb-1: 6.77 MIPS (baseline: 6.77 MIPS)

**Local measurements (same hardware)**
- ARM9: 4.36 MIPS (±0.01)
- Thumb-1: 6.77 MIPS (±0.02)

**Regression analysis**
- No regression detected; performance matches baseline within measurement variance.
- Trace-timing: 26 cycles per instruction (unchanged from Phase 2).

**Notes**
- Benchmark run on Linux x86_64 with clang 21.1.8, -O2, -march=x86-64.
- Host core_bench runs 10M instructions of each interpreter.
- Phase 3 adds ~5KB of new GPU code but does not affect CPU interpreter speed.
