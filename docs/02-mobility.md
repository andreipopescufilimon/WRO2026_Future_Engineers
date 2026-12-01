# 02 | Mobility and mechanical design

| Chapter | Topic |
|---|---|
| [01 · Overview](01-overview.md) | Team, robot, challenges, evidence and results |
| [02 · Mobility](02-mobility.md) | Chassis, drivetrain, steering, tires and geometry |
| [03 · Power and sensors](03-power-sensors.md) | Electrical system, PCB, camera, IMU and validation |
| [04 · Software](04-software.md) | Control, perception, state machines and challenge strategy |
| [05 · Systems](05-systems.md) | Engineering trade-offs, iterations, performance and risk |
| [06 · Reproducibility](06-reproducibility.md) | Assembly, firmware, costs and test procedures |

---

V4.1 is a compact four-wheel, front-steered and rear-driven autonomous vehicle. Our mechanical priorities are precise steering, sufficient low-speed torque for parking, traction through the corners and easy access to the electronics. The structural base is also the main PCB, reducing the number of separate chassis layers and keeping the drivetrain low.

<p align="center"><img src="docs-media/v41-cad-chassis-isometric.png" width="720" alt="V4.1 assembly CAD isometric view"></p>
<p align="center"><sub>Figure 2.1. V4.1 assembly showing the front camera, parallel steering linkage, PCB chassis and rear drivetrain.</sub></p>

## 1. Mechanical architecture and design objectives

| Requirement | Mechanical response | Engineering reason |
|---|---|---|
| Car-like steering | Servo-driven **parallel** front-wheel steering | A single controlled steering axis gives consistent heading response without wheel-speed steering |
| Traction during corners | Rear drive with a differential | Rear wheels travel different distances through a corner |
| Accurate low-speed movements | 50:1 geared drive motor and wheel encoder | More available torque and repeatable distance primitives for parking |
| Low, compact chassis | Main PCB doubles as the structural deck | Fewer structural parts and low placement of the motor and battery |
| Grip and compliance | Silicone tires on custom steel rims | Tire material supplies grip; rim mass and geometry also change rotational inertia and loading |
| Reproducible construction | STEP parts and dimensioned technical drawings | Wheel hubs, steering parts and mounting points can be inspected and manufactured |

The V4.1 axle configuration is **not Ackermann steering**. The left and right front wheels are commanded to the same mechanical steering angle. This choice simplifies the linkage and the calibration, but the front tires must accommodate some scrub while turning. Any steering graphic and radius formula below uses this parallel-steering model.

### 1.1 Mechanical configuration

The front axle is at the camera end of the vehicle, with the driven axle at the opposite end. The independent front steering hubs are connected through the steering bar and actuated by a single MG90S-type servo. One Pololu 50:1 HPCB geared motor supplies the rear drivetrain through the gear train and differential.

<p align="center"><img src="docs-media/v41-cad-chassis-top-neutral.png" width="560" alt="Real V4.1 robot top CAD view, steering centered"></p>
<p align="center"><sub>Figure 2.2. Top view of the actual V4.1 assembly, straight steering position.</sub></p>

## 2. Dimensions, wheel geometry and packaging

We describe longitudinal dimensions along the vehicle's $x$ axis and lateral dimensions along its $y$ axis. For the drawing convention, the front axle has coordinate $x_f=22.55$ mm and the rear axle has coordinate $x_r=103.55$ mm. Increasing $x$ therefore points toward the rear of the vehicle.

<p align="center"><img src="docs-media/v41-cad-top-dimensions.png" width="780" alt="Real CAD top view with wheelbase, track and body dimensions"></p>
<p align="center"><sub>Figure 2.3. Dimensions overlaid on V4.1 geometry. CAD dimensional reference for the V4.1 assembly.</sub></p>

| Geometric quantity | Symbol | CAD value | Physical check |
|---|---|---:|---|
| Overall assembled length | $L_{\mathrm{body}}$ | **147.32 mm** | **147.24 mm** |
| Overall assembled width | $W_{\mathrm{body}}$ | **82.79 mm** | **84.32 mm** |
| Overall assembled height | $H_{\mathrm{body}}$ | **52.71 mm** | **52.12 mm** |
| Wheelbase | $L$ | **81.00 mm** | **79.68 mm** |
| Track width, wheel-center to wheel-center | $T$ | **69.47 mm** | **69.19 mm** |
| Wheel outside diameter | $D$ | **29.0 mm** | **29.11 mm** |
| Tire axial width | $w_t$ | **13.3 mm** | **13.66 mm** |
| Front overhang | $a_f$ | **50.26 mm** | **50.19 mm** |
| Rear overhang | $a_r$ | **16.06 mm** | **15.97 mm** |
| Approximate underbody clearance | $h_c$ | **5.8 mm** | **6.1 mm** |
| Ready-to-run mass | $m$ | **226 g** | **226 g**|

The CAD model includes the camera and external components. Silicone compression and printing tolerances explain differences between the CAD and physical dimensional checks.

The wheelbase and track are calculated from the wheel-center coordinates:

$$
L = x_r-x_f=103.55-22.55=81.00\ \mathrm{mm}
$$

$$
T=y_L-y_R=70.8837-1.4163=69.4674\ \mathrm{mm}
$$

The compactness ratio is:

$$
\frac{L_{\mathrm{body}}}{W_{\mathrm{body}}}=\frac{147.32}{82.79}=1.78
$$

Both overall length and width are well below the WRO dimensional limits. More importantly, a small envelope reduces swept area during close obstacle passes and parking.

### 2.1 Overhang and turning clearance

Overhang is measured between an axle centerline and the corresponding vehicle extremity. The larger front overhang accommodates the camera and sensor structure; it also means that the front of the robot sweeps a wider path than the axle itself during tight turns.

For an approximately rigid car body with reference turning radius $R$ at the rear axle midpoint, the farthest point on the front outside corner follows a radius approximately equal to:

$$
R_{\mathrm{front,out}}\approx\sqrt{(R+W_{\mathrm{body}}/2)^2+(L+a_f)^2}
$$

For $R=222.55$ mm (a 20° illustrative steering angle):

$$
R_{\mathrm{front,out}}\approx\sqrt{(222.55+41.40)^2+(81.00+50.26)^2}
\approx294.8\ \mathrm{mm}
$$

The clearance envelope considers body edges as well as the axle centerline.

## 3. The driven axle and differential

The 50:1 motor powers the rear axle through the compact drivetrain. A differential lets the rear wheels turn at different speeds while remaining driven. Without this, a rigid rear axle would force one wheel to slide during a turn, generating steering resistance and unnecessary tire wear.

The difference in path length for rear wheels separated by track $T$ during an ideal circular turn through angle $\theta$ is:

$$
\Delta s=T\theta
$$

For a 90° corner ($\theta=\pi/2$):

$$
\Delta s=0.06947\cdot\frac{\pi}{2}=0.1091\ \mathrm{m}
$$

The outside rear wheel therefore needs to travel approximately **109 mm farther** than the inside rear wheel during this idealized quarter-circle, even though both wheels complete the same turn in time. This is the primary mechanical reason for using a differential.

### 3.1 Gear ratio, wheel torque and tractive force

Let $i_m=50$ denote the nominal motor gearbox ratio, $i_e$ any external gear reduction, $\eta_m$ and $\eta_e$ the gearbox and external transmission efficiencies, and $\tau_{\mathrm{motor}}$ the torque at the motor shaft before reduction.

$$
\tau_{\mathrm{axle}}\approx\tau_{\mathrm{motor}}\,i_m i_e\eta_m\eta_e
$$

For the effective wheel radius $r_w=0.0145$ m, the theoretical wheel-force ceiling before traction losses is:

$$
F_{\mathrm{drive}}=\frac{\tau_{\mathrm{axle}}}{r_w}
$$

The actual forward force is bounded by the driven axle's normal force:

$$
F_{\mathrm{usable}}\le\min\left(F_{\mathrm{drive}},\mu N_{\mathrm{rear}}\right)
$$

where $\mu$ is the silicone tire's measured coefficient of friction on the WRO mat. The motor's nominal stall torque is **not** a continuous operating torque and must not be used as a sustained drive-force rating.

For the same motor family and identical external gearing, changing the motor gearbox from 30:1 on V4 to 50:1 on V4.1 increases ideal torque multiplication by:

$$
\frac{50}{30}=1.667
$$

That is **66.7% greater ideal gearbox torque multiplication**, offset by an ideal no-load output speed factor of $30/50=0.60$. Actual improvement depends on motor model, battery voltage, gear efficiency and tire grip. V4.1 prioritizes usable torque at corner exits and controllable reverse/parking motion.

### 3.2 Wheel speed and linear speed

For a driven wheel rotating at $n_w$ rpm:

$$
v=\frac{\pi D n_w}{60}
$$

For $D=0.029$ m, each 100 rpm of wheel speed corresponds to:

$$
v_{100}=\frac{\pi\cdot0.029\cdot100}{60}=0.1518\ \mathrm{m/s}
$$

The theoretical unloaded wheel speed is $n_w=n_{\mathrm{motor}}/(50i_e)$, where $i_e$ is the external transmission ratio.

### 3.3 Encoder resolution and effective rolling diameter

With a nominal 29 mm wheel diameter, the circumference is:

$$
C=\pi D=\pi\cdot29.0=91.106\ \mathrm{mm}
$$

The encoder hardware and firmware must be treated as a complete system. The controller declares `PPR = 12` and `QUAD_EDGES = 48`, but the active counting routine attaches an interrupt to **channel A rising only** and reads channel B for direction. Therefore the physical tick rate per wheel revolution must be measured instead of assuming that the nominal quadrature constant is the actual decoder resolution.

The ideal conversion for $N$ **actual counted ticks per wheel revolution** is:

$$
k_{\mathrm{mm/tick}}=\frac{C}{N}
$$

The current World Final controller uses `MM_PER_TICK = 0.858` mm per counted tick. The gear ratio between the sensed encoder shaft and the wheel is part of the effective conversion.

To calibrate, command several known distances and measure actual displacement. A correction to the currently configured factor can be calculated as:

$$
k_{\mathrm{new}}=k_{\mathrm{old}}\frac{d_{\mathrm{measured}}}{d_{\mathrm{reported}}}
$$

when the goal is to correct the *reported* distance from a known physical travel. If instead a robot is commanded to drive a distance using a fixed tick threshold and physically under-travels, the correction direction reverses:

$$
k_{\mathrm{new}}=k_{\mathrm{old}}\frac{d_{\mathrm{actual}}}{d_{\mathrm{commanded}}}
$$

This relationship assumes the target tick count is calculated as $d_{\mathrm{commanded}}/k$ and helps avoid applying an adjustment with the wrong sign. For final calibration, log raw tick counts alongside physical distance and fit $d=kN+b$.

## 4. Parallel steering mechanism

The two front wheel knuckles are linked by a steering bar so that the wheels rotate together. The servo controls the linkage through a center position and left/right endpoints. A control value sent to the servo is **not** a direct measurement of wheel angle.

<p align="center"><img src="docs-media/v41-cad-parallel-steering-positions.png" width="860" alt="Actual robot CAD geometry with parallel steering at straight, left and right positions"></p>
<p align="center"><sub>Figure 2.4. The V4.1 front wheel geometry at neutral and illustrative ±20° wheel angles. CAD illustration of the wheel geometry.</sub></p>

Parallel steering is defined by:

$$
\delta_L\approx\delta_R=\delta
$$

Unlike an ideal Ackermann linkage, the inner and outer steering angles do not differ. The benefit is a simple, compact actuation chain and repeatable linkage geometry; the cost is some unavoidable tire scrub in a turn.

### 4.1 Bicycle-model turning radius

For low-slip motion, we use a bicycle approximation with rear-axle-center turning radius:

$$
R\approx\frac{L}{\tan\delta}
$$

This is a **kinematic approximation**, not an exact solution for the four individual rolling constraints of a parallel-steered car.

| Equal front-wheel angle $\delta$ | Nominal $R$ at rear-axle midpoint |
|---:|---:|
| 10° | 459.4 mm |
| 15° | 302.3 mm |
| 20° | 222.5 mm |
| 25° | 173.7 mm |
| 30° | 140.3 mm |

<p align="center"><img src="docs-media/v41-cad-parallel-steering-wheel-paths.png" width="840" alt="Actual CAD top view overlaid with parallel-steering turning radius and wheel paths"></p>
<p align="center"><sub>Figure 2.5. Theoretical turn center and wheel paths overlaid on V4.1 geometry. The model uses a 20° steering angle.</sub></p>

<p align="center"><img src="docs-media/v41-calculated-parallel-steering-radius-curve.png" width="740" alt="Computed turning radius as a function of parallel wheel angle for 81 mm wheelbase"></p>
<p align="center"><sub>Figure 2.6. Calculated radius sensitivity for the V4.1 wheelbase.</sub></p>

At $\delta=20^\circ$, $R=222.5$ mm, so the idealized rear-wheel path radii are:

$$
R_{\mathrm{rear,in}}=R-\frac{T}{2}=222.5-34.7=187.8\ \mathrm{mm}
$$

$$
R_{\mathrm{rear,out}}=R+\frac{T}{2}=222.5+34.7=257.3\ \mathrm{mm}
$$

The front wheel path radii additionally include the wheelbase:

$$
R_{\mathrm{front,in/out}}=\sqrt{L^2+\left(R\mp\frac{T}{2}\right)^2}
$$

The ideal no-scrub inner and outer wheel angles for the same target rear-axle radius would be different:

$$
\delta_{\mathrm{ideal,in}}=\tan^{-1}\left(\frac{L}{R-T/2}\right),\qquad
\delta_{\mathrm{ideal,out}}=\tan^{-1}\left(\frac{L}{R+T/2}\right)
$$

For $R=222.5$ mm, these are approximately 23.3° and 17.5°. V4.1 instead applies equal angles, with tire compliance and controlled speed absorbing the geometric mismatch. These **are not the angles mechanically commanded** by our robot.

### 4.2 Servo calibration and steering asymmetry

The current controller maps normalized steering commands to the same range in normal driving and parking. Neutral is 85 and the endpoints are 30 and 140.

| Normalized command | Calculated servo command |
|---:|---:|
| -1 | 30 |
| -0.5 | 57.5 |
| 0 | 85 |
| +0.5 | 112.5 |
| +1 | 140 |

The servo API receives integer commands. To align the mechanism, center the servo before installing its horn, adjust the linkage at neutral, and check clearance at both endpoints. Wheel deflection depends on the linkage geometry, so use an angle gauge when calibrating physical steering angles.

## 5. Tires, rims, contact and rotational inertia

V4.1 uses silicone tires and custom steel rims. Grip results from the interaction of tire compound, surface finish, normal load and temperature. **Adding rim mass does not by itself increase the coefficient of friction**. It changes total mass, wheel moment of inertia and potentially the consistency of tire contact.

For an approximate wheel ring of mass $m_r$ and radius $r$, rotational inertia is:

$$
I_r\approx m_r r^2
$$

A more accurate annular-rim model with inner and outer radii $r_i$ and $r_o$ is:

$$
I_r=\frac{1}{2}m_r(r_i^2+r_o^2)
$$

Rotational kinetic energy is $E_{\mathrm{rot}}=\tfrac12 I_r\omega^2$. This is why heavier rims can make braking and acceleration less responsive even if the additional mass helps distribute weight. Measured run data, not the material alone, should decide whether the trade-off is worthwhile.

The tire-limited lateral acceleration is approximately:

$$
a_y=\frac{v^2}{R}\le\mu g
$$

and the corresponding theoretical corner-speed limit is:

$$
v_{\max}\approx\sqrt{\mu gR}
$$

For illustration only, at $R=0.2225$ m and $\mu=0.8$, $v_{\max}\approx1.32$ m/s. A measured coefficient of friction for the actual WRO mat is required before using this as a competition speed limit.

## 6. Mass, center of gravity and static balance

The fully assembled V4.1 robot has a measured mass of **226 g**, corresponding to:

$$
W=mg=0.226\cdot9.81=2.217\ \mathrm{N}
$$

A uniform-density geometric model gives a CAD centroid at approximately $(x,y,z)=(53.78,36.67,11.77)$ mm. With the CAD ground plane at $z=-5.83$ mm, the resulting geometric centroid height is approximately **17.6 mm**. A mass-weighted model accounts for the differing densities of the battery, PCB, wheels and motors.

<p align="center"><img src="docs-media/v41-cad-dimension-reference.png" width="820" alt="V4.1 top and side geometry reference with key dimensions"></p>
<p align="center"><sub>Figure 2.7. V4.1 geometric reference. Uniform-density CAD centroid estimate.</sub></p>

If the proxy longitudinal COM (center of mass) position were exact, the front-axle and rear-axle static loads would be:

$$
N_f=W\frac{x_r-x_G}{L}=2.217\frac{103.55-53.78}{81.0}=1.362\ \mathrm{N}
$$

$$
N_r=W\frac{x_G-x_f}{L}=2.217\frac{53.78-22.55}{81.0}=0.855\ \mathrm{N}
$$

For the uniform-density model, the calculated load split is **61.4% front / 38.6% rear**, with approximately 50.7% / 49.3% side-to-side. Four individual corner loads depend on frame compliance and contact height.

### 6.1 How we verify the center of mass

Place the completed robot on two scales with the wheel axles supported at the same height. Measure $N_f$ and $N_r$ and compute:

$$
x_{G,\mathrm{measured}}=x_f+L\frac{N_r}{N_f+N_r}
$$

Repeat with left and right supports to obtain the lateral position. For the vertical COM, raise one axle through a known angle and repeat the reaction-force measurement, or use a controlled balance-tilt method. Record battery type, battery position, camera mount and any covers, because these can shift the result.

| Balance measurement | Value |
|---|---|
| Front axle support mass | 132 g |
| Rear axle support mass | 94 g |
| Left side support mass | 96 g |
| Right side support mass | 130 g |

### 6.2 Roll and pitch stability

The idealized quasi-static lateral tipping threshold is:

$$
\frac{a_{y,\mathrm{tip}}}{g}\approx\frac{T/2}{h_G}
$$

With the *geometric proxy* $h_G=17.6$ mm, the result is approximately 1.97 g. This is a conditional upper-bound geometry check rather than a measured rollover acceleration. In most normal circumstances the tires are likely to slide before this threshold, but that needs a real grip test.

Longitudinal load transfer under acceleration $a_x$ is approximately:

$$
\Delta N=\frac{m a_x h_G}{L}
$$

This matters for a rear-driven car: acceleration transfers load toward the driven rear axle, while deceleration transfers it toward the steering front axle. The sign and magnitude depend on motion direction and the actual COM height.

## 7. Manufacturing, tolerances and assembly serviceability

Most steering, hub and mounting pieces are custom designed and manufactured separately from the PCB. The steering links need low friction and repeatable hole-center positions, while the rear gears need correct center distance and controlled backlash. Neither can be verified merely because the parts fit in CAD.

For a chain of dimensional tolerances $t_k$, worst-case stack-up is:

$$
t_{\mathrm{worst}}=\sum_k |t_k|
$$

For statistically independent centered tolerances, root-sum-square provides a useful process estimate:

$$
t_{\mathrm{RSS}}=\sqrt{\sum_k t_k^2}
$$

We use worst-case reasoning for interference risks and RSS only when variation is demonstrably independent. Printed bore diameter and mating shaft diameter should be checked separately. Bearing fits must be tested on printed or machined samples before final assembly.

### 7.1 Manufacturing drawings

The complete mechanical drawings are available in the [technical-drawings directory](technical-drawings/). The most important manufacturing interfaces are shown here.

<table><tr><td align="center"><img src="technical-drawings/front-wheel_technical-drawing.png" width="300"><br><sub>Front wheel</sub></td><td align="center"><img src="technical-drawings/back-wheel_technical-drawing.png" width="300"><br><sub>Rear wheel</sub></td></tr><tr><td align="center"><img src="technical-drawings/left-steering-hub_technical-drawing.png" width="300"><br><sub>Left steering hub</sub></td><td align="center"><img src="technical-drawings/right-steering-hub_technical-drawing.png" width="300"><br><sub>Right steering hub</sub></td></tr><tr><td align="center"><img src="technical-drawings/steering-bar_technical-drawing.png" width="300"><br><sub>Parallel steering bar</sub></td><td align="center"><img src="technical-drawings/steering-and-camera-mount-hub_technical-drawing.png" width="300"><br><sub>Camera and steering mount</sub></td></tr><tr><td align="center"><img src="technical-drawings/motor-drive-gear_technical-drawing.png" width="300"><br><sub>Motor-drive gear</sub></td><td align="center"><img src="technical-drawings/motor-and-wheel-hub(main-drive-hub)_technical-drawing.png" width="300"><br><sub>Main drive hub</sub></td></tr><tr><td align="center"><img src="technical-drawings/battery-support_technical-drawing.png" width="300"><br><sub>Battery support</sub></td><td align="center"><a href="../3D-models/">Download STEP components</a><br><sub>Editable CAD and physical interfaces</sub></td></tr></table>

The differential assembly, steering bar and rear drive must move freely throughout their ranges with the electronics installed. Cable routing near steering joints is checked at both end stops, not only at neutral.

## 8. V4 to V4.1: mechanical decisions

V4.1 retains the compact PCB-based vehicle architecture but changes the drivetrain and wheel construction where the previous configuration offered limited margin.

| Design aspect | V4 | V4.1 improvement | validation |
|---|---|---|---|
| Drive gearbox | 30:1 | 50:1 gear ratio prioritizes higher theoretical torque multiplication | Measured acceleration and wheel speed |
| Wheel rims | Lightweight printed rims | Custom steel rims offer a more rigid rim construction with revised tire support | Measured total wheel mass, inertia and grip |
| Sensor integration | Earlier distance-sensor mounts | Dedicated mounts for compact ToF boards | Checked FOV, cable clearance and vibration |
| Structural base | PCB-based chassis | Same proven compact concept with revised components | Inspected PCB bending and mounting stresses |

The V4.1 design prioritizes low-speed authority, spatial sensing and repeatable handling.

## 9. Mechanical checks and drivetrain calibration

The mechanical setup uses the following checks before field operation:

| Subsystem | Procedure |
|---|---|
| Envelope | Measure length, width, height and ground clearance with the assembled vehicle. |
| Steering | Center the linkage and check left/right travel and clearance. |
| Differential | Lift the rear axle and check that the gears and wheels rotate freely. |
| Odometry | Compare encoder counts against straight-line travel on the field. |
| Traction | Observe tire slip during left and right turns and braking. |
| Fasteners and wear | Inspect gears, bearings, wheel retention and the PCB mounts after driving. |

### 9.1 Current World Final movement settings

The published sketch uses normal, Final and parking servo endpoints 30 and 140, with neutral 85. The linear mapping gives 30, 57.5, 85, 112.5 and 140 for normalized inputs −1, −0.5, 0, 0.5 and 1 (the servo API receives integer commands). Both encoder scale constants are now **0.858 mm/tick**. Calculated crossing counts for the current setting are:

| Command (mm) | First qualifying tick count | Calculated travel (mm) |
|---:|---:|---:|
| 40 | 47 | 40.326 |
| 70 | 82 | 70.356 |
| 100 | 117 | 100.386 |
| 200 | 234 | 200.772 |
| 350 | 408 | 350.064 |
| 600 | 700 | 600.600 |

The table gives the calculated encoder crossing counts for the configured distance conversion.

### 9.2 Drivetrain tuning observation

During a short-distance development check on **8 November 2026**, a **200 mm command resulted in approximately 185 mm of actual travel**. That observation corresponds to about **7.5% undershoot** relative to the command. The ratio alone does not identify whether the cause was the encoder tick convention, wheel compression, slip, gearing or the distance conversion constant.

This observation informed the drivetrain tuning process: calibrate the effective wheel circumference and interrupt edge definition together. See [the encoder logic](04-software.md#33-wheel-encoder-and-controlled-travel).

The 30:1 to 50:1 change increases ideal reduction by a factor of **50/30**. Load, efficiency, battery condition and traction also influence acceleration.

## 10. Mechanical risks and mitigations

| Failure mode | Effect on driving | Mitigation or diagnostic |
|---|---|---|
| Uncalibrated servo endpoints | Asymmetric cornering or binding | Record true wheel angles; stop before linkage hard limits |
| Backlash at motor gear or differential | Inconsistent reversals and parking | Inspect tooth engagement, shaft alignment and axial play |
| Oversized tire radius in odometry | Systematic distance error | Use measured under-load rolling circumference |
| Tires slip at high corner speed | Path error and possible obstacle contact | Speed limit by turn severity; collect grip data |
| Loose camera/sensor mounts | Perception and parking drift | Mechanical locking, FOV test and vibration inspection |
| Battery shifted after reassembly | Different steering balance | Mark and repeat battery placement |
| Contact between chassis and floor | Sudden deceleration | Physical ground-clearance measurement and field sweep |

## Mechanical evidence records

The [mechanical measurement dataset](validation/physical/mechanical_measurements.csv) consolidates our documented dimensions, mass, static balance and travel observation discussed in this chapter. The [mechanical calculation dataset](validation/mechanical_calculations.csv) records the associated geometry, drivetrain, odometry and parking calculations. Calculated results describe the model and configured encoder scale, rather than additional physical tests.
