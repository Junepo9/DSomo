# Audio backend

The Android audio path streams 48 kHz stereo PCM16 from the 16-channel SPU:

- `audio_ring.{h,cpp}`: lock-free single-producer/single-consumer ring holding
  at most 2048 stereo frames (~43 ms). The emulation thread writes the 800
  frames generated per 60 Hz video frame; the real-time callback consumes
  small bursts and receives silence on underrun.
- `audio_output_aaudio.cpp`: AAudio first tries an exclusive, low-latency
  output stream (`AAUDIO_PERFORMANCE_MODE_LOW_LATENCY`) with a 48 kHz stereo
  I16 format, usage `GAME`, and a buffer sized to two bursts after open. If
  exclusive is rejected it retries in shared low-latency mode. The callback
  only drains the ring (AAudio callback thread).
- `audio_output_opensl.cpp`: OpenSL ES fallback using a 2-buffer
  `SLAndroidSimpleBufferQueue` (256 frames per buffer, 48 kHz stereo PCM16).
- `audio_output.cpp`: backend selection (`AAudio exclusive` -> `AAudio shared`
  -> `OpenSL ES`) and shutdown.

`jni_state.cpp` starts the backend during `nativeInit`, mixes 800 frames per
frame via `nds_audio_mix_48k()` on the emulation thread, and pushes them into
the ring. If neither AAudio nor OpenSL ES can open, the emulator continues
silently rather than failing startup.

The target is end-to-end low-latency playback under 30 ms on mid-range
hardware; the ring caps buffered look-ahead at ~43 ms worst case while normal
steady-state occupancy is roughly one video frame (~16.7 ms) plus the device
burst buffer. On-device latency and underrun measurement remains pending until
a device is available.

## Host-side queue test

`tests/android_queues_test.cpp` exercises the C++ ring and input queue without
Android headers. It is built by CMake as `dsomo_queue_test` (registered with
CTest) and can be compiled directly on hosts with a C++17 compiler.
