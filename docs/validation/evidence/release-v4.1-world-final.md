# V4.1 World Final source release record

Our pinned source reference for the revised V4.1 configuration is [`65bc65c088d026fb86aa900b05ca7b5926010199`](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/commit/65bc65c088d026fb86aa900b05ca7b5926010199).

| Item | Record |
|---|---|
| Hardware | V4.1 |
| Controller | Arduino Nano ESP32 |
| Camera | OpenMV RT1062 |
| Board core | `arduino:esp32@2.0.18-arduino.5` |
| Board FQBN | `arduino:esp32:nano_nora` |
| Camera height-ratio boundaries | 1.20 and 2.485 |
| Camera exposure | 40,000 µs |
| Competition source Wi-Fi flag | `HLR_ENABLE_WIFI_TELEMETRY 0` |
| Successful compilation | [Build #9](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/actions/runs/46700964214), 1 December 2026 |
| Job / workflow duration | 45 s / 49 s |
| Source checksums | [Source manifest](../v41_release_manifest.csv) |
| CI artifact | `world-final-build-evidence-65bc65c088d026fb86aa900b05ca7b5926010199` |
| Published artifact SHA-256 | `a9350e1c8cf551bad61486a404cd688cfea52e20a105f50e81838e893b7ef3ec` |

The successful workflow includes the camera syntax check, source-function regression test and Arduino compilation. The artifact digest identifies the build-evidence archive, not a flashed binary. The local source checksums identify our supplied revised snapshot. We distinguish this pinned source reference from device deployment: the installed RT1062 runtime firmware version and exact flashed controller revision are not recorded in the available deployment evidence.

[Compilation history](ci-build-summary.md) · [Firmware sources](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/tree/65bc65c088d026fb86aa900b05ca7b5926010199/src) · [Camera bench procedure](../../../tools/RT1062_PHYSICAL_TRIAL.md) · [Driving demonstrations](../../../video/video.md)

## Source verification and reproduction

All nine source-file SHA-256 values in our manifest match the documented source snapshot. This check does not substitute for comparing the downloaded CI artifact or establishing the exact device deployment. [Release entry point](../../../RELEASE.md) · [Reproduction guide](../../06-reproducibility.md#quick-start-reproduction) · [Physical measurements](../physical/MEASUREMENTS.md) · [Manufacturing record](manufacturing-record.md).
