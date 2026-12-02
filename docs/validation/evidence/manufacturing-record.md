# V4.1 manufacturing record

Our manufacturing packages combine the production-ready PCB exports, mechanical CAD, technical drawings and captured printing parameters. The copper layer counts below are determined directly from the copper-layer files in each November 7 Gerber archive.

| Board | Copper layers in production export | Production files |
|---|---:|---|
| Main PCB | 4 (GTL, G1, G2, GBL) | [Gerber](../../../electrical-schematics/Main%20PCB/production-files/Gerber_MainPCB_2026-11-07.zip) · [BOM](../../../electrical-schematics/Main%20PCB/production-files/BOM_MainPCB_2026-11-07.xlsx) · [Placement](../../../electrical-schematics/Main%20PCB/production-files/PickAndPlace_MainPCB_2026_11_07.xlsx) |
| BMI088 IMU | 2 (GTL, GBL) | [Gerber](../../../electrical-schematics/IMU/production-files/Gerber_IMU_2026-11-07.zip) · [BOM](../../../electrical-schematics/IMU/production-files/BOM_IMU_2026-11-07.xlsx) · [Placement](../../../electrical-schematics/IMU/production-files/PickAndPlace_IMU_2026_11_07.xlsx) |
| VL53L5CX ToF | 2 (GTL, GBL) | [Gerber](../../../electrical-schematics/TOF%20sensors/production-files/Gerber_TOF-sensor_2026-11-07.zip) · [BOM](../../../electrical-schematics/TOF%20sensors/production-files/BOM_Fast%20TOF-sensor_2026-11-07.xlsx) · [Placement](../../../electrical-schematics/TOF%20sensors/production-files/PickAndPlace_TOF-sensor_2026_11_07.xlsx) |

The Gerber archives include drill and outline data. They establish the exported copper layer count but do not establish the fabrication order's actual thickness, copper weight, dielectric stack or populated assembly options. Our BOM and placement exports identify the designed components and positions, not which individual components were factory placed or hand soldered. Editable EasyEDA projects, fabrication order details and the exact assembly population map are separate manufacturing records.

## Printing process

| Parameter | Captured setting |
|---|---|
| Layer height / first layer | 0.08 / 0.20 mm |
| Default, outer wall, top surface | 0.42 mm |
| First-layer line width | 0.50 mm |
| Inner wall / sparse infill | 0.45 mm |
| Internal solid infill / supports | 0.42 mm |
| Supports | Tree (auto), Tree Slim, 15° threshold |
| Support placement | Build plate only unchecked; critical regions only unchecked; remove small overhangs checked |

Sources: [quality settings](../../docs-media/v41-screenshot-slicer-quality.png) and [support settings](../../docs-media/v41-screenshot-slicer-support.png). These screenshots establish the recorded settings, not a complete machine-specific slicer export.

## Steel wheel rims

We document the wheel rim material as 45# steel in our [project overview](../../../README.md). The [wheel CAD](../../../3D-models/) and [front](../../technical-drawings/front-wheel_technical-drawing.png) and [rear](../../technical-drawings/back-wheel_technical-drawing.png) drawings provide the manufacturing geometry. The assembled vehicle's measured wheel diameter is 29.11 mm and tyre width is 13.66 mm; the corresponding CAD values are 29.00 and 13.30 mm. These are assembled-wheel dimensions, not certified rim machining tolerances or material test results. Our [mechanical chapter](../../02-mobility.md) explains the tolerance considerations, wheel inertia and traction trade-offs.

[Detailed manufacturing and assembly guide](../../06-reproducibility.md) · [Mechanical measurements](../physical/mechanical_measurements.csv)
