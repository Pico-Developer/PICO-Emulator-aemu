# PICO Emulator AEMU

This repository contains AEMU, the shared utility and host-support libraries
derived from the Android Emulator and used by PICO Emulator. It provides C++
infrastructure for file and process operations, threading, streams and logging,
along with common host-side components such as guest-to-host pipes and media
support. QEMU and Gfxstream use these components as part of the emulator's host
implementation.

The repository is checked out at `hardware/google/aemu` in the complete PICO
Emulator source tree. Use the
[PICO Emulator manifest](https://github.com/Pico-Developer/PICO-Emulator-manifest)
as the entry point for obtaining all source repositories and dependencies,
platform-specific build instructions, and emulator setup and usage
documentation. Build PICO Emulator from that complete source checkout.

File-level licenses and third-party notices are indexed in [LICENSES](LICENSES/README.md).

See the original [LICENSE](LICENSE) and individual source-file notices for the
applicable license terms.
