# V4.1 engineering data

The [dataset index](DATASET_INDEX.csv) identifies the active datasets and their evidence categories. Calculated models, physical observations and software records are kept distinct.

The quantitative records use three primary evidence classifications:

| Classification | Scope |
|---|---|
| `PHYSICAL_MEASUREMENT` | Observations recorded in our journal and captured sensor measurements. |
| `ANALYTICAL_VALIDATION` | Calculations, design models, manufacturer specifications used as model inputs and statistics derived from measurements. |
| `SOFTWARE_VALIDATION` | Executed source-function checks, recorded compiler outcomes, source configuration inspection and release hash verification. |

The `provenance` fields preserve the specific origin of each record. Reference-only entries such as the dataset index and published video links use `REFERENCE_RECORD`; these are not numerical measurements or executed tests. Mixed datasets retain separate evidence classifications for observed and predicted values.

| Engineering area | Evidence |
|---|---|
| Mechanical design | [Reported dimensional and balance measurements](physical/mechanical_measurements.csv) · [Geometry, parking and drivetrain calculations](mechanical_calculations.csv) |
| Electrical architecture | [Component ratings](power_component_ratings.csv) · [Model inputs](power_model_assumptions.csv) · [Power and runtime scenarios](power_model_scenarios.csv) · [Reference calculations](power_reference_calculations.csv) · [Motor PWM model](motor_pwm_calculations.csv) |
| Sensor architecture | [Design orientations](physical/sensor_placement.csv) · [Actual ToF matrix](physical/tof_diagnostic_frame_633.csv) · [Derived frame statistics](tof_frame_summary.csv) · [Gyro bias sensitivity](gyro_bias_sensitivity.csv) · [Rail-specific and captured sensor analysis](power_sensor_evidence.csv) · [Executed ToF source checks](tof_source_function_tests.csv) |
| Camera strategy | [Executed source-function checks](camera_source_contract.csv) · [Historical ratio and prediction comparison](physical/sign_height_trials.csv) · [Software validation metrics](software_validation_metrics.csv) |
| Physical demonstrations | [Published videos](physical/published_demonstrations.csv) · [Recorded observations](physical/SUMMARY.md) |
| Reproducibility | [Source configuration](v41_source_configuration_verified.csv) · [Source manifest](v41_release_manifest.csv) · [Recorded compilation](physical/build_verification.csv) · [CI evidence](evidence/ci-build-summary.md) |

Physical measurements are limited to the observations documented in the journal and the captured diagnostic frame. The calculated datasets describe model behavior rather than measured power, sensor accuracy or field performance. Source-function checks exercise isolated logic with synthetic inputs. The published build results and source hashes identify source artifacts, not the firmware installed on a particular physical device.

[Engineering journal](../README.md) · [Media index](../media-index.md)

[World Final pinned source and build #9](evidence/release-v4.1-world-final.md)

[Physical measurement summary](physical/MEASUREMENTS.md) · [Manufacturing record](evidence/manufacturing-record.md) · [Quick-start reproduction](../06-reproducibility.md#quick-start-reproduction)
