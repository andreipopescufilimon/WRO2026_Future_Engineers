# V4.1 physical measurements and validation

Our validation records separate direct observations, calculations based on those observations, and source-function checks. This summary connects the available data to its original evidence and avoids counting diagnostic captures or source tests as completed field trials.

## Vehicle and drivetrain

| Measurement | Recorded value | Source |
|---|---:|---|
| Vehicle length | 147.24 mm | [Physical dimensions](mechanical_measurements.csv) |
| Vehicle width | 84.32 mm | [Physical dimensions](mechanical_measurements.csv) |
| Vehicle height | 52.12 mm | [Physical dimensions](mechanical_measurements.csv) |
| Wheelbase | 79.68 mm | [Physical dimensions](mechanical_measurements.csv) |
| Wheel diameter | 29.11 mm | [Physical dimensions](mechanical_measurements.csv) |
| Ready-to-run mass | 226 g | [Physical dimensions](mechanical_measurements.csv) |
| Axle support mass, front / rear | 132 / 94 g | [Balance readings](mechanical_measurements.csv) |
| Observed travel for a 200 mm command | Approximately 185 mm | [Drivetrain observation](mechanical_measurements.csv) |

The displacement corresponds to a calculated 15 mm shortfall, or 7.5% of the command. Our [mobility chapter](../../02-mobility.md) connects the observations to the encoder model and mechanical design.

## Spatial range and heading evidence

The [original ToF frame](../../docs-media/v41-screenshot-tof-8x8-diagnostic.png) and its [64-zone transcription](tof_diagnostic_frame_633.csv) preserve the actual spatial range capture. The [derived statistics](../tof_frame_summary.csv) report 49 valid zones, 15 invalid zones, a selected-region median of 630 mm and a valid range of 71 to 2,323 mm. This is an 8×8 diagnostic frame, separate from the nominal 4×4 / 30 Hz navigation mode. Reference-distance accuracy and frame-to-frame reliability require additional timestamped 4×4 measurements.

Our [heading history capture](../../docs-media/v41-screenshot-telemetry-yaw-history.png) contains a 48.348 s displayed history of target and integrated heading. The plotted traces illustrate the response to heading steps; we do not calculate exact time-series statistics from an image alone. Our [electrical and sensor analysis](../power_sensor_evidence.csv) separates captured observations and calculated power and timing models. The [ToF source tests](../tof_source_function_tests.csv) record 21 successful checks with synthetic sensor inputs.

## Camera classifier

The [sign-height reference observations](sign_height_trials.csv) contain the approximate historical appearance ratios 2.05 (100 mm) and 2.92 (150 mm). Applying our revised 2.485 boundary classifies both references correctly; the earlier boundary classified one of the two correctly. The [camera regression results](../camera_source_contract.csv) contain 64 successful source-function checks, and the [software validation metrics](../software_validation_metrics.csv) preserve the comparison. These are not a measured physical accuracy rate for the revised camera.

## Autonomous demonstrations

The [Open and Obstacle videos](../../../video/video.md) and [demonstration ledger](published_demonstrations.csv) identify our published recordings. The earlier combined recording is associated with source revision `de34faf039a70443361197de540879f212e3de81`. Individual recording timestamps, lap counts, collisions and parking outcomes are associated with a deployed source revision only when documented in the run record. Published recordings alone are not used to infer a success rate.

## Electrical and sensor validation scope

Our calculated power budget, current model, sensor positioning and calibration methods are in [Chapter 03](../../03-power-sensors.md). The existing datasets do not supply a measured current logger trace, reference-distance accuracy series, stationary drift series, steering-angle series or camera FPS series. These quantities are separate from modeled performance and the captured diagnostic frame.

## Source and build verification

[Build #9](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/actions/runs/46700964214) passed for `65bc65c`. Our [source manifest](../v41_release_manifest.csv) records nine matching local file hashes; the [release record](../evidence/release-v4.1-world-final.md) describes the compiled configuration and the separate deployment evidence.

[Full observations](SUMMARY.md) · [Dataset index](../DATASET_INDEX.csv) · [Reproduction guide](../../06-reproducibility.md#quick-start-reproduction)
