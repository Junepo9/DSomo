# Audio backend

Phase 1 has no audio output yet: the AAudio low-latency backend, OpenSL ES fallback,
and the SPSC ring buffer between the SPU mixer and the real-time audio callback
are delivered in Phase 2. The core exposes the 16-channel SPU context in
`core/audio/audio.h`.
