# HyperLine Robotics | WRO 2026 engineering journal

Our V4.1 engineering journal documents the vehicle's design, construction, software and operation.

| Chapter | Subject |
|---|---|
| [01. Project overview](01-overview.md) | Team, vehicle architecture and competition tasks |
| [02. Mobility](02-mobility.md) | Drivetrain, steering, wheel design and mechanical calculations |
| [03. Power and sensor architecture](03-power-sensors.md) | Custom PCBs, electrical power, ToF, IMU and vision |
| [04. Software architecture](04-software.md) | Open and Obstacle strategies, navigation, camera and telemetry |
| [05. Systems engineering](05-systems.md) | Development decisions, revisions and observed operation |
| [06. Reproducibility](06-reproducibility.md) | Manufacturing, parts, assembly, firmware and calibration |

[Project README](../README.md) · [Media index](media-index.md) · [Mechanical CAD](../3D-models/) · [PCB manufacturing](../electrical-schematics/) · [World Final firmware](../src/HLR_FE_World_Final/)

## Engineering evidence | V4.1

The datasets below connect the engineering journal to the vehicle geometry, electrical model, physical observations, source-function checks and release records. The [dataset index](validation/DATASET_INDEX.csv) lists the scope of every active CSV.

| WRO documentation criterion | Engineering chapter | Evidence |
|---|---|---|
| Mobility and mechanical design | [02. Mobility](02-mobility.md) | [Physical dimensions, mass and displacement](validation/physical/mechanical_measurements.csv) · [Mechanical calculations](validation/mechanical_calculations.csv) |
| Power and sensor architecture | [03. Power and sensor architecture](03-power-sensors.md) | [Component ratings](validation/power_component_ratings.csv) · [Power assumptions](validation/power_model_assumptions.csv) · [Battery model](validation/power_model_scenarios.csv) · [Actual ToF matrix](validation/physical/tof_diagnostic_frame_633.csv) · [Gyro bias sensitivity](validation/gyro_bias_sensitivity.csv) · [Rail-specific and captured sensor analysis](validation/power_sensor_evidence.csv) · [Executed ToF source checks](validation/tof_source_function_tests.csv) |
| Software architecture and obstacle strategy | [04. Software architecture](04-software.md) | [Executed camera source-function tests](validation/camera_source_contract.csv) · [Historical ratio and prediction comparison](validation/physical/sign_height_trials.csv) · [Software validation metrics](validation/software_validation_metrics.csv) · [Published demonstrations](validation/physical/published_demonstrations.csv) |
| Systems thinking and engineering decisions | [05. Systems engineering](05-systems.md) | [Mechanical trade-offs](validation/mechanical_calculations.csv) · [Motor PWM model](validation/motor_pwm_calculations.csv) · [Captured subsystem observations](validation/physical/SUMMARY.md) |
| Reproducibility and GitHub quality | [06. Reproducibility](06-reproducibility.md) | [Source and dependency manifest](validation/v41_release_manifest.csv) · [Controller configuration](validation/v41_source_configuration_verified.csv) · [Recorded CI builds](validation/physical/build_verification.csv) |

### Evidence categories

The quantitative records use three primary evidence classifications:

| Classification | Scope |
|---|---|
| `PHYSICAL_MEASUREMENT` | Observations recorded in our journal and captured sensor measurements. |
| `ANALYTICAL_VALIDATION` | Calculations, design models, manufacturer specifications used as model inputs and statistics derived from measurements. |
| `SOFTWARE_VALIDATION` | Executed source-function checks, recorded compiler outcomes, source configuration inspection and release hash verification. |

The `provenance` fields preserve the specific origin of each record. Reference-only entries such as the dataset index and published video links use `REFERENCE_RECORD`; these are not numerical measurements or executed tests. Mixed datasets retain separate evidence classifications for observed and predicted values.

[Validation datasets](validation/README.md) · [Physical observations](validation/physical/README.md) · [Challenge and assembly videos](../video/video.md)

[World Final pinned source and build #9](validation/evidence/release-v4.1-world-final.md)

[Competition source release](../RELEASE.md) · [Quick-start reproduction](06-reproducibility.md#quick-start-reproduction) · [Physical measurements and validation](validation/physical/MEASUREMENTS.md) · [Manufacturing record](validation/evidence/manufacturing-record.md)
