# HyperLine Robotics Team - WRO2026 Future Engineers

## 🏆 WRO 2026 World Final | 5th Place Worldwide

We are proud to announce that HyperLine Robotics achieved **5th place worldwide** at the **World Robot Olympiad 2026 World Final in San Juan, Puerto Rico**, representing Romania in the Future Engineers category.

Our autonomous vehicle achieved a **perfect score in all 5 out of 5 competition rounds**, across both the Open Challenge and the Obstacle Challenge, demonstrating the reliability, precision and consistency of our mechanical design, electronics and autonomous navigation algorithms.

<img width="843" height="43" alt="image" src="https://github.com/user-attachments/assets/b8126dad-d7fc-4ad4-9881-5ba98938a4f6" />

| Achievement | Result |
|---|---|
| World Final Ranking | **5th Worldwide** |
| Perfect Score Rounds | **5/5 (100%)** |
| Open Challenge | **Full Score** |
| Obstacle Challenge | **Full Score** |
| Country Represented | 🇷🇴 Romania |
| Robot Version | V4.1 |

This achievement represents the result of the 2026 work of engineering, development, testing and continuous improvements. From designing our custom PCBs and mechanical components to developing our autonomous navigation software, every subsystem contributed to the performance achieved at the World Final.

We would like to thank our partners, supporters and everyone who contributed to this journey.

---

### 🔗 Links

<p align="left">
  <a href="https://hyperlinerobotics.com/" target="_blank">
    <img src="https://img.shields.io/badge/Website-000?style=for-the-badge&logo=google-chrome&logoColor=white" />
  </a>

  <a href="https://www.youtube.com/@HyperLineRobotics_Team" target="_blank">
    <img src="https://img.shields.io/badge/YouTube-FF0000?style=for-the-badge&logo=youtube&logoColor=white" />
  </a>

  <a href="https://www.instagram.com/hyperlinerobotics_team/" target="_blank">
    <img src="https://img.shields.io/badge/Instagram-E4405F?style=for-the-badge&logo=instagram&logoColor=white" />
  </a>

  <a href="https://x.com/HLR_Team" target="_blank">
    <img src="https://img.shields.io/badge/X-000000?style=for-the-badge&logo=x&logoColor=white" />
  </a>

  <a href="https://www.facebook.com/hyperlineroboticsteam" target="_blank">
    <img src="https://img.shields.io/badge/Facebook-1877F2?style=for-the-badge&logo=facebook&logoColor=white" />
  </a>

  <a href="https://github.com/andreipopescufilimon" target="_blank">
    <img src="https://img.shields.io/badge/GitHub-181717?style=for-the-badge&logo=github&logoColor=white" />
  </a>

  <a href="https://oshwlab.com/bicicleta11/works" target="_blank">
    <img src="https://img.shields.io/badge/OSHWLab-0A7DFF?style=for-the-badge&logo=opensourcehardware&logoColor=white" />
  </a>
</p>

Repository of HyperLine Robotics Team competing in the **World Robot Olympiad (WRO) 2026**, Future Engineers category. This repository holds everything behind our fully autonomous robot: the full firmware, electronics, CAD models, the full documentation, and the guide that brings the robot from parts to life.

This engineering journal presents how we designed, built and tested our autonomous vehicle for the World Robot Olympiad 2026 Future Engineers category. The following chapters explain our mechanical design, electronics, software, engineering decisions and the steps needed to reproduce the robot. We apply our technical decisions into our CAD models, circuit designs, code, and test results so another team can inspect our work rather than rely on descriptions alone.

---

## Documentation guide

| WRO documentation area | Chapter | What to find there |
|---|---|---|
| Overview | [01 - Overview](/docs/01-overview.md) | Project Overview | 
| Mobility and mechanical design | [02 - Mobility](/docs/02-mobility.md) | Chassis, rear differential, drivetrain, wheel design, steering geometry, mechanical calculations |
| Power and sensor management | [03 - Power & sensors](/docs/03-power-sensors.md) | Battery, custom PCBs, camera, IMU, ToF sensors, electrical architecture, validation |
| Software and autonomous operation | [04 - Software](/docs/04-software.md) | Software used for vision, navigation, control, communication, open challenge, obstacle challenge, parking |
| Engineering process and testing | [05 - Systems](/docs/05-systems.md) | V1 to V4.1 decisions, subsystem integration, trade-offs, measurements, test results |
| Reproducibility | [06 - Reproducibility](/docs/06-reproducibility.md) | CAD, manufacturing files, wiring, assembly guide, firmware setup, calibration |

---

## The vehicle at a glance

Our robot is a compact **front-steered, rear-wheel-driven autonomous vehicle**. Its main structural element is a custom PCB chassis, which also carries the electrical connections for the controller and sensors. A geared drive motor transfers power through a mechanical drivetrain composed of 2 gears, to the rear differential, while a servo moves the front wheels through a parallel steering linkage. Silicone tyres provide traction on the map surface.

The **Arduino Nano ESP32** handles navigation and motion control. The **OpenMV RT1062** processes camera images to identify coloured traffic signs and other visuals, then sends its observations to the main controller. A **custom BMI088 IMU** provides rotation and acceleration measurements, while our **custom TOF distance sensors** supply additional information about walls and parking boundaries. The sensors, code and steering mechanism work together to navigate the track autonomously.

### V4.1 CAD model

![CAD rendering of HyperLine Robotics V4.1 showing the PCB chassis, camera, wheels, drivetrain, battery and sensor mounts](/docs/docs-media/v41-cad-complete-robot-render.png)

*Figure 1. CAD view of the V4.1 vehicle*

### National version compared with the current version

V4 served as our **national competition version**. V4.1 is an engineering refinement based on what we learned from that vehicle. We concentrated on three areas: more responsive distance sensing, stronger propulsion and changes to the wheel design, and faster vision processing. We retained the same PCB outline for chassis, front-steering, rear-drive concept instead of redesigning the entire robot.

| System | V4: national version | V4.1: current version | Engineering motivation / trade-off |
|---|---|---|---|
| Distance sensing | Pololu PWM-signal distance sensor | Four VL53L5CX multi-zone ToF sensors, configured in the included firmware for 4×4 zones at 30 Hz (nominal) | Multi-zone range data supports spatial wall detection; 8×8 is a sensor capability, not the 4×4 mode used by this firmware. 8×8 mode is used for detailed diagnostic inspection |
| Drive motor | Pololu 30:1 HPCB motor | Upgraded to **Pololu 50:1 HPCB** motor | Higher nominal gearbox reduction for low-speed maneuvers |
| Wheel rims | Light 3D printed rims | Changed to heavier custom made 45# Steel rims | Revised wheel rims change mass distribution, traction and rotational inertia |
| General layout | PCB-based chassis, front steering, rear differential | Same overall vehicle geometry, with revised components | Preserves the same robot layout as it showed to be very reliable, only upgrading some subsystems to remove found issues during testing |
| Downforce fan / ESC | Used to generate downforce | **Not installed** | Removing the fan simplifies the drivetrain and electrical system; traction depends on the tires and weight distribution |

### Specifications and where to verify them

| Parameter | V4.1 design | Supporting evidence |
|---|---|---|
| Configuration | Front steering, rear drive with differential | [Mobility](/docs/02-mobility.md), [3D models](/3D-models/) |
| Main structure | Custom PCB chassis and printed mounts | [Electrical schematics](/electrical-schematics/), [3D models](/3D-models/) |
| Main controller | Arduino Nano ESP32 | [Power and sensors](/docs/03-power-sensors.md), [firmware](/src/) |
| Vision processor | OpenMV RT1062 | [Camera software](/src/camera.py), [software](/docs/04-software.md) |
| Inertial sensing | Custom BMI088 IMU | [Power and sensors](/docs/03-power-sensors.md) |
| Distance sensors | Custom VL53L5CXV0GC ToF sensors | [Power and sensors](/docs/03-power-sensors.md), [ToF board files](/electrical-schematics/TOF%20sensors/production-files/) |
| Propulsion | Updated higher-torque geared motor driving rear axle | [Mobility](/docs/02-mobility.md) |
| Steering | Servo-driven parallel front steering | [Mobility](/docs/02-mobility.md), [CAD](/3D-models/) |
| Wheels | Silicone tyres with revised, heavier rims | [Mobility](/docs/02-mobility.md), [wheel CAD](/3D-models/wheel%20with%20silicone.step) |
| Power source | 2S LiHV, 300 mAh | [Power and sensors](/docs/03-power-sensors.md) |
| Fan / fan ESC | Not installed on V4.1 | Current CAD and wiring |

---

## What the robot must do

The **Open Challenge** requires the robot to navigate the course autonomously for 3 laps. The **Obstacle Challenge** adds red and green traffic signs that the vehicle must identify and pass on the correct side, followed by the required exit and park into the parking slot. We designed the vehicle to be reliable, easy to steer, and to have stable electrical power and predictable state transitions.

| Competition task | Our approach | Detailed explanation |
|---|---|---|
| Follow the course and complete laps | Inertial feedback from the IMU and distance sensing with controlled steering | [Software](/docs/04-software.md) |
| Recognise red and green obstacles | OpenMV colour and 50/100/150 mm sign classification over UART | [Software](/docs/04-software.md), [camera code](/src/camera.py) |
| Pass obstacles and recover | Separate approach, avoidance and recovery behaviours | [Software](/docs/04-software.md) |
| Park accurately | Slow manoeuvres with distance feedback | [Software](/docs/04-software.md) |
| Make runs repeatable | Rigid mounts, calibration, controlled tests and logged revisions | [Systems](/docs/05-systems.md), [Reproducibility](/docs/06-reproducibility.md) |

---

## Repository structure

We organise the repository so someone assessing the project can move directly from the documentation to the hardware and software evidence. The tree below reflects the **folder names shown in our current GitHub repository**. Individual production files and tests are stored inside their respective directories.

```text
WRO2026_Future_Engineers/
├── 3D-models/
│   ├── old-3D-models/
│   ├── README.md
│   └── *.step                   # Printable parts and assembly CAD
├── docs/
│   ├── docs-media/
│   ├── technical-drawings/
│   ├── 01-overview.md
│   ├── 02-mobility.md
│   ├── 03-power-sensors.md
│   ├── 04-software.md
│   ├── 05-systems.md
│   ├── 06-reproducibility.md
│   └── README.md
├── electrical-schematics/
│   ├── IMU/production-files/
│   ├── Main PCB/production-files/
│   ├── TOF sensors/production-files/
│   └── README.md
├── other/
├── src/
│   ├── HLR_FE_World_Final/      # Main robot firmware
│   ├── tests/                   # Subsystem test code
│   ├── README.md
│   └── camera.py               # OpenMV firmware
├── t-photos/
├── v-photos/
├── video/
├── LICENSE
└── README.md
```

### Find the evidence

| Resource | Repository location | Use |
|---|---|---|
| Mechanical CAD | [3D-models](/3D-models/) | Examine or manufacture the steering, wheel and mounting components |
| Mechanical drawings | [docs/technical-drawings](/docs/technical-drawings/) | Check geometry and dimensions |
| PCB and manufacturing files | [electrical-schematics](/electrical-schematics/) | Inspect schematics and reproduce boards |
| Robot firmware | [src/HLR_FE_World_Final](/src/HLR_FE_World_Final/) | Study the controller and navigation implementation |
| Camera firmware | [src/camera.py](/src/camera.py) | Inspect colour detection, height classification and UART logic |
| Component tests | [src/tests](/src/tests/) | Verify individual subsystems |
| Vehicle photographs | [v-photos](/v-photos/) | Inspect the physical build |
| Team photograph | [t-photos](/t-photos/) | Identify the team |
| Videos | [video](/video/) | See the robot operating |

---

### Vehicle photographs

| <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/top.png" width="300">         | <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/bottom.png" width="300">            |
|----------------------------------|-------------------------------------|
| <p align="center"><b>Top</b></p> | <p align="center"><b>Bottom</b></p> |

| <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/left.png" width="300">          | <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/right.png" width="300">           |
|-----------------------------------|------------------------------------|
| <p align="center"><b>Left</b></p> | <p align="center"><b>Right</b></p> |

| <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/front.png" width="300">           | <img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/c0aa9d937ee050f10e30b68d9b1d4739ab48c3d5/v-photos/back.png" width="300">          |
|------------------------------------|-----------------------------------|
| <p align="center"><b>Front</b></p> | <p align="center"><b>Back</b></p> |

---

## Team

We are **HyperLine Robotics**, a Romanian robotics team competing in WRO, Fast Line Follower, Sumo and Combat competition, we are combining experience in electronic engineering, mechanic engineering, and embedded programming to bring our projects to life. Our project brings together those skills in a single autonomous vehicle.

<img src="https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/blob/42d6e5a1cd52bcbd6b493d360703382f0b427a0a/media/team-photos/team.jpeg" width="450">

### **Popescu Filimon Andrei Cosmin** (middle)
**Age:** 18 <br>
**High School:** International Computer High School Bucharest (ICHB) <br>
**View my portofolio**: [https://andreipopescufilimon.com/](https://andreipopescufilimon.com/)

**Description:**
Hi! I’m Andrei from Romania, and this is my sixth WRO season. This is my second season in Future Engineers, as before I competed in the Robomission category. I am passionate about robotics, especially electronics and the latest algorithms and tech. Over the years, I have worked on multiple robotics projects, including line followers, sumo bots, and air quality modules. I am the founder of HyperLine Robotics Team, where I build and develop advanced robotics projects with my team. Apart from robotics, I also enjoy cybersecurity, programming, and cycling.

---

### **Horia Simion** (left)
**Age:** 17 <br>
**High School:** National College "Mihai Viteazul" (CNMV)

**Description:**
Hi! I’m Horia from Romania, and this is my third WRO season competing alongside Andrei. I have participated in RoboMission multiple times, gaining valuable experience in solving various problems that may arise while building a robot. I have a strong interest in technology and robotics and am always eager to learn and experiment with new ideas!

---

### **Eduard Alexandru Vasile** (right)
**Age:** 16 <br>
**High School:** Teoretical High School "Alexandru Ioan Cuza" (LTAIC)

**Description:**
Hi! I’m Eduard from Romania. I’m passionate about robotics, especially building and testing competitive robots. I have worked on sumo robots, and recently I started developing line follower robots as well. I also enjoy driving and flight simulators, where I like exploring realistic control, precision, and performance.

Apart from robotics, I love MTB, video games, and cybersecurity. I’m always interested in learning new technologies, improving my skills, and working on projects that challenge me both technically and creatively.

---

## Video demonstrations

| Demonstration | Link |
|---|---|
| Open Round | [Open Round (Open Challenge)](https://youtu.be/Y7bvKXJp4YY) |
| Final Round | [Final Round (Obstacle Challenge)](https://youtu.be/FrGA4XPdUKI) |
| Earlier combined recording | [Open and Obstacle driving](https://www.youtube.com/watch?v=bg92ulHXomw) |
| Assembly demonstration | [Watch the assembly](https://youtu.be/HSzWATB6nWQ) |

---

### Community Contribution: WRO Future Engineers Randomizer

Beyond developing our autonomous vehicle, we wanted to contribute something useful to the wider WRO Future Engineers community. We created the **[WRO Future Engineers Randomizer](https://wro-fe-randomizer.hyperlinerobotics.com/)**, a publicly available web tool designed to help teams prepare for the unpredictable conditions of the 2026 competition. The platform generates randomized field configurations, including starting positions, red and green traffic sign placements, based on the competition format. We developed it to make testing more diverse and efficient, allowing teams to challenge their navigation algorithms with different layouts instead of repeatedly practicing on the same field configuration. By making this tool available to other competitors, we hope to help more teams improve their robots, identify weaknesses in their algorithms, and prepare for international competitions.

**Try the tool:** https://wro-fe-randomizer.hyperlinerobotics.com/


[Successful World Final build #9](https://github.com/andreipopescufilimon/WRO2026_Future_Engineers/actions/runs/46700964214) · [Build results](docs/validation/evidence/ci-build-summary.md) · [Media and evidence index](docs/media-index.md) · [Recorded observations](docs/validation/physical/SUMMARY.md) · [World Final source and dependency manifest](docs/validation/v41_release_manifest.csv).

## Engineering evidence

| WRO criterion | Technical chapter | Supporting evidence |
|---|---|---|
| Mobility and mechanical design | [02](docs/02-mobility.md) | [Dimensions and physical observations](docs/validation/physical/mechanical_measurements.csv), [mechanical calculations](docs/validation/mechanical_calculations.csv) |
| Power and sensor architecture | [03](docs/03-power-sensors.md) | [Power and sensor validation](docs/validation/power_sensor_evidence.csv), [ToF diagnostic capture](docs/validation/physical/tof_diagnostic_frame_633.csv) |
| Software and obstacle strategy | [04](docs/04-software.md) | [Camera regression checks](docs/validation/camera_source_contract.csv), [software metrics](docs/validation/software_validation_metrics.csv), [demonstrations](video/video.md) |
| Systems thinking and engineering decisions | [05](docs/05-systems.md) | [Development observations](docs/validation/physical/SUMMARY.md), [dataset index](docs/validation/DATASET_INDEX.csv) |
| Reproducibility and GitHub quality | [06](docs/06-reproducibility.md) | [Build history](docs/validation/evidence/ci-build-summary.md), [source manifest](docs/validation/v41_release_manifest.csv), [pinned source record](docs/validation/evidence/release-v4.1-world-final.md) |
