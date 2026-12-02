# V4.1 | World Final source and release evidence

We maintain a fixed source reference for the V4.1 autonomous vehicle. The release record connects our camera algorithm, controller source, dependencies, compilation and physical evidence without treating a successful build as proof of device deployment.

| Configuration | Record |
|---|---|
| Hardware design | V4.1 |
| Controller | Arduino Nano ESP32 |
| Camera | OpenMV RT1062 |
| Source reference | [`65bc65c`](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/commit/65bc65c088d026fb86aa900b05ca7b5926010199) |
| Successful build | [World Final build #9](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/actions/runs/46700964214), 1 December 2026 |
| Job / workflow duration | 45 s / 49 s |
| Board core / FQBN | `arduino:esp32@2.0.18-arduino.5` / `arduino:esp32:nano_nora` |
| ToF navigation configuration | 4×4, nominal 30 Hz |
| Camera configuration | QVGA RGB565, 40,000 µs exposure, 24 dB gain, 19,200 baud UART |
| Height classification boundaries | 1.20 and 2.485 |
| Wi-Fi source flag | `HLR_ENABLE_WIFI_TELEMETRY 0` |
| Source checksum verification | Nine files match our source manifest in the recorded snapshot |

The [pinned source tree](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/tree/65bc65c088d026fb86aa900b05ca7b5926010199/src) and [manifest](docs/validation/v41_release_manifest.csv) identify the controller and camera programs. The [CI summary](docs/validation/evidence/ci-build-summary.md) records the public artifact digest. We keep source verification, installed runtime version, actual device deployment and autonomous run observations as distinct records; the [detailed release record](docs/validation/evidence/release-v4.1-world-final.md) states the scope of each.

## Reproduction and validation

[Quick-start reproduction](docs/06-reproducibility.md#quick-start-reproduction) · [Detailed assembly and software guide](docs/06-reproducibility.md#parts-and-manufacturing) · [Recorded physical observations](docs/validation/physical/MEASUREMENTS.md) · [Video demonstrations](video/video.md) · [Engineering evidence](docs/README.md)
