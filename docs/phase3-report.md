# Phase 3 Report — 3D GPU (`0.3.0-phase3`, untagged)

Date: 2026-12-18
Branch: `agent3/phase3-3d-gpu` (created from updated `main`, which includes
Phase 2). No `agent1/phase3-3d-gpu` branch exists in the repository, so there
is no Agent 1 Phase 3 WIP to cherry-pick or merge; this commit opens the
Phase 3 line with a report and skeleton only.

## 1. What is present

- `main` already contains Phase 2 (see `docs/phase2-report.md`): full ARM9
  MMU, dual 2D graphics engines, 16-channel SPU, Android AAudio/OpenSL ES
  playback and key/touch input.
- No Phase 3 code, tests, or tags exist yet; no other branches are affected.

## 2. Planned Phase 3 scope

Phase 3 is scoped as "3D GPU" work, per the branch name. Candidate areas
(from the current architecture, not yet decided):

- Basic 3D polygon rendering (projected sprites/polygon lists over the two
  256x192 screens) in `core/gpu/`.
- GPU register/IBus extensions for 3D command buffers.
- Host-side tests under `tests/`.

No code changes are committed in this placeholder commit; the next
Phase 3 commits will extend the GPU core and add matching tests.

## 3. Boundaries

- Only `agent3/phase3-3d-gpu` will receive commits; `main` will not be
  pushed. No tags.
- No contact with other agents; no cross-repo copying from other projects.
- DSomo is public MIT; repository contents contain no credentials.
