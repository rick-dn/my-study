# VIO — visual-inertial odometry

Practical reference for a senior robotics interview. Equations and explanations,
no derivations. Every symbol used here is defined in this file.

- [The 60-second answer](#the-60-second-answer)
- [Symbols](#symbols)
- [1. What each sensor fixes for the other](#1-what-each-sensor-fixes-for-the-other)
- [2. The two measurement models](#2-the-two-measurement-models)
- [3. Where scale comes from](#3-where-scale-comes-from)
- [4. Feature tracking](#4-feature-tracking)
- [5. What you cannot observe](#5-what-you-cannot-observe)
- [6. Why filters go over-confident, and FEJ](#6-why-filters-go-over-confident-and-fej)
- [7. OpenVINS, concretely](#7-openvins-concretely)
- [8. Failure modes on a real drone](#8-failure-modes-on-a-real-drone)
- [9. Quick-fire answers](#9-quick-fire-answers)
- [10. The pipeline](#10-the-pipeline)

---

## The 60-second answer

> VIO fuses a camera and an IMU because their failure modes are opposite. The
> IMU is metric, fast and never loses track, but double-integrating it drifts
> within seconds. The camera is drift-free over a window but, monocular, has no
> scale and no absolute attitude. Put together, the accelerometer supplies the
> metric scale and gravity supplies roll and pitch, while the camera bounds the
> IMU's drift and observes its biases. What the pair *cannot* recover is where
> it started and which way it was facing: global position and global yaw stay
> unobservable forever — four degrees of freedom. Roll and pitch are observable
> only because gravity is a measurable direction. Everything else in a VIO
> system — sliding windows, nullspace projection, first-estimates Jacobians — is
> machinery for keeping that estimate consistent at an achievable compute cost.

---

## Symbols

**Frames.** $I$ = IMU body frame, $C$ = camera optical frame, $G$ = global
(gravity-aligned) frame. A subscript pair reads right to left: $R_{GI}$ rotates
a vector from IMU coordinates to global coordinates.

| Symbol | Type | Meaning |
|---|---|---|
| $R_{GI}$ | $3\times3$ rotation | attitude: IMU frame expressed in the global frame |
| $p_{GI}$ | $\mathbb{R}^3$ | position of the IMU in the global frame |
| $v_{GI}$ | $\mathbb{R}^3$ | velocity of the IMU in the global frame |
| $b_g,\; b_a$ | $\mathbb{R}^3$ | gyroscope bias, accelerometer bias |
| $\omega$ | $\mathbb{R}^3$ | true angular rate, in IMU frame |
| $a$ | $\mathbb{R}^3$ | true acceleration of the IMU, in the global frame |
| $g$ | $\mathbb{R}^3$ | gravity vector in the global frame, $\approx [0,0,-9.81]^\top$ |
| $\omega_m,\; a_m$ | $\mathbb{R}^3$ | what the gyro and accelerometer actually output |
| $n_g,\; n_a$ | $\mathbb{R}^3$ | white noise on gyro and accelerometer |
| $p_f$ | $\mathbb{R}^3$ | position of one tracked landmark ("feature") in the global frame |
| $z$ | $\mathbb{R}^2$ | one feature's pixel coordinates in one image |
| $\pi(\cdot)$ | — | camera projection: 3-D point in camera frame $\to$ pixels |
| $R_{CI},\; p_{CI}$ | — | **camera–IMU extrinsics**: fixed mounting rotation and lever arm |
| $t_d$ | scalar | **time offset** between the camera clock and the IMU clock |
| $s$ | scalar | **scale** — metres per unit of a monocular reconstruction |
| $\Delta t$ | scalar | time between two images, seconds |
| $N$ | integer | number of past camera poses kept in the sliding window |
| $H_x$ | matrix | Jacobian of a feature's residual w.r.t. the state |
| $H_f$ | $2\times3$ per observation | Jacobian of the same residual w.r.t. the landmark position $p_f$ |
| $r$ | vector | residual: measured pixels minus predicted pixels |
| $\mathcal{N}^\top$ | matrix | left nullspace of $H_f$, i.e. any matrix with $\mathcal{N}^\top H_f = 0$ |

---

## 1. What each sensor fixes for the other

| | IMU alone | Camera alone (monocular) |
|---|---|---|
| Rate | 200–1000 Hz | 20–30 Hz |
| Metric? | yes, metres and rad/s | **no — up to an unknown scale** |
| Drift | position error grows as $t^2$ from accel bias, $t^3$ from gyro bias | no drift within a window; slow drift over long trajectories |
| Absolute attitude | roll and pitch, from gravity | none |
| Fails when | never — always outputs | low texture, motion blur, darkness, sudden exposure change |
| Fast motion | handles it | blurs, loses tracks |

**IMU → camera.** Supplies metric scale. Supplies gravity, so roll and pitch
become absolute rather than drifting. Predicts where each feature will land in
the next image, which turns tracking from a search into a refinement. Carries
the state through visual dropout — a blank wall, a flash of sun — so the system
degrades instead of dying. Gives a rotation prior that lets outlier rejection
use a 2-point RANSAC instead of 5-point.

**Camera → IMU.** Bounds drift: the state stops growing as $t^2$ and becomes
roughly constant-error within the window. Observes both biases — a gyro bias
tilts the attitude, which bends the predicted feature motion, which shows up as
a systematic reprojection residual. Observes the extrinsics $R_{CI}$, $p_{CI}$
and the time offset $t_d$, if the motion is rich enough.

The one-liner: **the IMU makes the camera metric and upright; the camera makes
the IMU stop drifting.**

---

## 2. The two measurement models

**IMU** — what the chip reports, versus what is true:

$$\omega_m = \omega + b_g + n_g$$

$$a_m = R_{GI}^\top\,(a - g) + b_a + n_a$$

Two practical consequences. First, the accelerometer measures **specific force**,
not acceleration: at rest it reads $+9.81$ m/s² upward, not zero. Second, since
gravity enters through $R_{GI}^\top$, any attitude error leaks straight into the
acceleration estimate — **a 1° tilt error looks like 0.17 m/s² of acceleration**,
which integrates to roughly 0.85 m of position error in 10 s. That number is
worth memorising; it is why attitude accuracy dominates VIO position accuracy.

**Camera** — what one feature looks like from one pose:

$$z = \pi\!\left(R_{CI}\,R_{GI}^\top\,(p_f - p_{GI}) + p_{CI}\right) + n$$

Read it right to left: take the landmark relative to the IMU in global
coordinates, rotate into the IMU frame, apply the fixed camera mounting, project
to pixels. The residual the filter actually consumes is

$$r = z_{\text{measured}} - z_{\text{predicted}}$$

A single feature observed from a single pose gives 2 numbers against 3 unknowns
of landmark position plus 6 of pose — which is why VIO needs *many features
across many poses*, not many features in one frame.

---

## 3. Where scale comes from

**Stereo:** from the baseline. Known extrinsics between two cameras give metric
depth directly by triangulation. Scale is always observable, including at rest.
This is the boring, reliable answer and the reason production drones use stereo.

**Monocular:** from the accelerometer, and only under acceleration. The camera
gives displacement up to scale; the IMU gives it in metres; the ratio is $s$:

$$s = \frac{\lVert \text{displacement from double-integrating } a_m \rVert}{\lVert \text{displacement from the camera, unit-scale} \rVert}$$

This is the whole idea, and it immediately tells you when it fails: if the
numerator is zero there is nothing to take a ratio of.

### The degenerate motions — know these cold

| Motion | What goes unobservable | Why |
|---|---|---|
| Constant velocity (incl. hover, cruise) | **scale** | accelerometer reads only gravity; nothing metric to compare against |
| Pure rotation, no translation | **all landmark depths**, hence scale | no parallax; every depth explains the images equally |
| Constant acceleration | **scale and $b_a$ together** | a constant true acceleration and a constant bias are indistinguishable |
| No rotation at all | **camera–IMU extrinsics** | the lever arm $p_{CI}$ only shows up when the body rotates |

The pattern is one sentence: **you must accelerate to get scale, and rotate to
get extrinsics.** Both are why calibration routines ask you to wave the device
around in a figure-of-eight, and why a drone taking off in a straight vertical
line at constant speed has a scale estimate that quietly drifts.

### Practical consequence on a drone

A monocular VIO that initialises during a smooth hover will converge to a
confident but *wrong* scale, and you will see it as a trajectory of the right
shape and the wrong size — typically 10–30 % off. The standard fix is to require
an excitation manoeuvre before trusting scale, or to use stereo and stop
worrying about it.

---

## 4. Feature tracking

The front end. It produces the $z$ values that section 2 consumes, and it is
where most real-world VIO failures happen.

**Detect.** FAST or Shi-Tomasi corners, extracted on a **grid** over the image
so features cannot all clump on one textured object. Typical budget: 100–200
features per frame, 1–2 per grid cell.

**Track.** Two options, and the choice is an interview question:

| | KLT optical flow | Descriptor matching (ORB/BRIEF) |
|---|---|---|
| How | gradient search for the same patch in the next frame | compute a descriptor, match by Hamming distance |
| Cost | cheap | more expensive |
| Needs | small motion between frames, stable brightness | nothing — matches across wide baselines |
| Breaks on | fast motion, exposure change, rolling shutter | repetitive texture |
| Used by | OpenVINS (default), VINS-Mono | ORB-SLAM |

KLT wins on a drone because the IMU already predicts where the patch moved, so
the search starts close to the answer.

**Reject outliers.** RANSAC on the two-view geometry. With an IMU you know the
rotation between frames, which collapses the problem from 5 unknowns to 2 —
hence **2-point RANSAC**, far fewer iterations than the classic 5-point.

**Retire tracks.** A feature's observations are used when the track ends — it
leaves the image, or hits a maximum length. In a filter architecture, that is
precisely the moment the landmark gets marginalised.

**Numbers worth knowing:** under 20–30 tracked features, accuracy visibly
degrades; under about 10, most implementations declare failure. Track lifetime
of 5–15 frames is normal; a median lifetime of 2–3 frames means your front end
is broken, not your filter.

---

## 5. What you cannot observe

**Four degrees of freedom, always:**

| Unobservable | Size |
|---|---|
| global position $p_{GI}$ | 3 |
| global yaw — rotation about the gravity vector | 1 |

And that is the complete list. The number to say in an interview is **four**.

**Why not six.** A free-floating rigid body would have 6 unobservable DOF — 3
position and 3 rotation. Gravity rescues 2 of them: the accelerometer measures
a vector whose direction is known in the global frame, which pins roll and
pitch absolutely. Rotation about gravity leaves that measurement unchanged, so
yaw survives as unobservable.

**What this does and does not mean.**

- It does *not* mean yaw is unknown. Relative yaw is perfectly estimated; it is the absolute heading that has no reference. Your VIO yaw is "degrees from wherever I started".
- It does *not* mean the system is broken. This is **gauge freedom** — the choice of origin. Every odometry system has it.
- It *does* mean you must never expect $P$ to converge in those 4 directions, and must not add process noise to force it.
- It *does* mean fusing GNSS or a magnetometer is what makes position and yaw absolute. That is the actual reason a drone carries both.

**Stereo does not help here.** Stereo fixes scale, not gauge. The 4 directions
are the same for monocular and stereo VIO.

---

## 6. Why filters go over-confident, and FEJ

This is the question that separates senior from mid-level, so it is worth the
three lines.

The system has 4 unobservable directions. An EKF computes its Jacobians at the
*current estimate*, and that estimate changes every step — so the Jacobian for
one time step and the Jacobian for the next are linearised about different
points. The consequence: the filter's effective observability matrix gains rank.
It behaves as though **yaw were observable when it is not**, and quietly
accumulates information about a direction it cannot actually measure.

The symptom: yaw covariance converges to a small, confident value, and the
estimate is wrong. An over-confident filter then under-weights every new
measurement, so the error grows while the reported uncertainty shrinks. Nothing
in the output screams; you only catch it with a NEES test against ground truth.

**First-Estimates Jacobians (FEJ)** is the standard fix: for any state that
appears in multiple Jacobians, evaluate those Jacobians always at the *first*
estimate of that state, not the latest. Accuracy cost is negligible; consistency
improvement is large. OpenVINS implements this and it is on by default.

---

## 7. OpenVINS, concretely

A filter-based VIO — an MSCKF, not an optimiser. Know these five things:

**1. What is in the state.** The IMU state plus a sliding window of past camera
poses:

```math
x = \left[\; \underbrace{R_{GI},\; p_{GI},\; v_{GI},\; b_g,\; b_a}_{\text{IMU, 15 dof}},\;
\underbrace{R_{GC_1}, p_{GC_1}, \ldots, R_{GC_N}, p_{GC_N}}_{N \text{ cloned poses, 6 dof each}},\;
\underbrace{R_{CI}, p_{CI}, t_d, \text{intrinsics}}_{\text{calibration}} \;\right]
```

Typical $N$ is 8–12. Landmarks are **not** in the state by default — that is the
defining MSCKF choice.

**2. Stochastic cloning.** When an image arrives, the current IMU pose is copied
into the state as a new clone, with its full correlation to everything else.
The window slides; the oldest clone is marginalised.

**3. Nullspace projection.** A feature's residual depends on both the poses and
the landmark:

$$r \approx H_x\,\tilde{x} + H_f\,\tilde{p}_f$$

Rather than estimate $p_f$, project the residual onto the left nullspace of
$H_f$ — multiply through by $\mathcal{N}^\top$ where $\mathcal{N}^\top H_f = 0$:

$$\mathcal{N}^\top r \approx \mathcal{N}^\top H_x\,\tilde{x}$$

The landmark is gone, and what remains is a constraint purely between camera
poses. This is the trick that keeps the state small and bounded — **cost does
not grow with the number of landmarks.**

**4. QR compression.** After nullspace projection the stacked measurement can
still be tall — hundreds of rows. A QR decomposition compresses it to at most
the state dimension without losing information. Pure speed optimisation.

**5. Online calibration.** $R_{CI}$, $p_{CI}$, $t_d$ and camera intrinsics are
in the state and estimated live. This is OpenVINS's main practical selling
point, and $t_d$ in particular matters: a 5 ms unmodelled camera–IMU time offset
at 1 m/s is a 5 mm position error per frame, and it does not average out.

**Also in the box:** a zero-velocity update module for when the drone is
stationary, static and dynamic initialisation routines, and optional SLAM
features — landmarks that *are* kept in the state when they are long-lived and
worth the cost.

**Filter vs optimiser, if asked.** OpenVINS (MSCKF) is a filter: constant time
per frame, single linearisation pass, lower accuracy. VINS-Mono and OKVIS
optimise a window: re-linearise repeatedly, 10–30 % better accuracy, more
compute and more variable latency. On a compute-limited drone the filter's
*predictable* cost is often worth more than the accuracy.

---

## 8. Failure modes on a real drone

What a senior engineer is actually being asked about.

| Situation | What breaks | What you do |
|---|---|---|
| Takeoff straight up at constant speed | scale drifts, mono only | require an excitation manoeuvre, or use stereo |
| Hover | no parallax for new landmarks; scale weakly observable | ZUPT when truly static; hold scale, don't re-estimate it |
| Fast yaw on the spot | no translation → no depth; tracks shear | rely on IMU through the turn; don't initialise landmarks |
| White wall, snow, water, night | feature count collapses | detect on feature count, declare degraded, fall back to IMU + baro |
| Direct sun / auto-exposure step | KLT loses every track at once | fix exposure, or use descriptors; alarm on a global track loss |
| Prop vibration | IMU noise aliases into band; gyro can saturate | soft-mount the IMU, check for clipping in the raw log first |
| Rolling shutter + fast motion | features from one image come from different poses | model it, or use a global-shutter camera |
| Dropped camera frame | filter runs on IMU alone; error grows fast | expect it, keep the covariance honest, gate on re-acquire |

**The diagnostic order**, when someone says "VIO is drifting": raw IMU log for
clipping and vibration → feature count and track lifetime → innovation
magnitudes and sign → covariance for the four unobservable directions → only
then the filter parameters. Most "filter bugs" are front-end or mounting
problems.

---

## 9. Quick-fire answers

**Why not just a camera?** No scale, no gravity, dies on blur and low texture.

**Why not just an IMU?** Position error grows as $t^2$ from accel bias and $t^3$
from gyro bias. Tens of metres in a minute.

**Where does scale come from?** Accelerometer, under acceleration — or the
stereo baseline.

**What is unobservable?** Global position and global yaw. Four DOF. Roll and
pitch are observable because gravity is a measurable direction.

**Does stereo fix that?** No. Stereo fixes scale. Gauge freedom is unchanged.

**Why is your filter over-confident?** Linearising the unobservable directions at
changing estimates gives the filter information it has not earned. Fix with FEJ.

**Why MSCKF over a smoother?** Constant, predictable compute. Cost independent
of landmark count via nullspace projection.

**What is the first thing you check?** Feature count and track lifetime, then
raw IMU for vibration. Not the filter.

**What single parameter matters most?** The camera–IMU time offset $t_d$. Then
accel bias random walk.

---

## 10. The pipeline

```
    ┌────────────────┐    ┌─────────────────────────────────┐
    │      IMU       │    │  PROPAGATE                      │
    │                │    │                                 │
    │  angular rate  ├───►│  in    previous state estimate  │
    │  specific      │    │          and IMU samples        │
    │    force       │    │                                 │
    └────────────────┘    │  does  integrate forward        │
                          │        using the IMU model      │
             ┌───────────►│                                 │
             │            │  out   ONE Gaussian             │
             │            │          mean  predicted pose,  │
             │            │                velocity, biases │
             │            │          cov   grown            │
             │            └────────────────┬────────────────┘
             │                             │
             │                    predicted state
             │                             │
             │                             ▼
             │            ┌─────────────────────────────────┐
             │            │  CLONE                          │
             │            │                                 │
             │            │  in    predicted state,         │
             │            │          image timestamp + t_d  │
             │            │  does  copy current pose into   │
             │            │        the sliding window       │
             │            │  out   state with N+1 poses     │
             │            └────────────────┬────────────────┘
             │                             │
    ┌────────────────┐                     │
    │     CAMERA     │                     │
    │                │                     │
    │  image         │                     │
    └───────┬────────┘                     │
            │                              │
            ▼                              │
    ┌────────────────────────┐             │
    │  FEATURE TRACKER       │             │
    │                        │             │
    │  in    image, and      │             │
    │          predicted     │◄────────────┤
    │          feature       │             │
    │          locations     │             │
    │                        │             │
    │  does  detect corners  │             │
    │        KLT track       │             │
    │        2-point RANSAC  │             │
    │                        │             │
    │  out   pixel tracks z  │             │
    │          across poses  │             │
    └───────────┬────────────┘             │
                │                          │
         tracks that ended                 │
                │                          │
                ▼                          ▼
    ┌─────────────────────────────────────────────────────┐
    │  MSCKF UPDATE                                       │
    │                                                     │
    │  in    state with N poses, and pixel tracks         │
    │                                                     │
    │  does  triangulate each landmark                    │
    │        build residual  r = H_x x~ + H_f p_f~        │
    │        project onto nullspace of H_f                │
    │          → constraint between poses only            │
    │        QR compress                                  │
    │        Kalman update, Jacobians at first estimates  │
    │                                                     │
    │  out   ONE Gaussian                                 │
    │          mean  corrected poses, velocity, biases,   │
    │                extrinsics, t_d                      │
    │          cov   shrunk — except in the 4             │
    │                unobservable directions              │
    └───────────────────────┬─────────────────────────────┘
                            │
                            ├──────────────────────────────┐
                            │   becomes the state          │
                            │   for the next IMU sample    │
                            │                              │
                            ▼                              │
            ┌─────────────────────────────────┐            │
            │  MARGINALISE                    │            │
            │                                 │            │
            │  in    state with N+1 poses     │◄───────────┘
            │  does  drop the oldest clone,   │
            │        keep its information     │
            │  out   state with N poses       │
            └────────────────┬────────────────┘
                             │
                             ▼
            ┌─────────────────────────────────┐
            │  CONTROLLER / GUIDANCE          │
            │                                 │
            │  in    position, velocity,      │
            │        attitude                 │
            │          — relative to the      │
            │            start, not the world │
            └─────────────────────────────────┘


   ─── not in the loop: the gauge ───

        ┌──────────────────────────────────────────────────┐
        │  THE FOUR UNOBSERVABLE DIRECTIONS                │
        │                                                  │
        │  global position  (3)                            │
        │  global yaw       (1)                            │
        │                                                  │
        │  no update ever shrinks these.                   │
        │  GNSS or a magnetometer is what makes them        │
        │  absolute — nothing inside VIO can.              │
        └──────────────────────────────────────────────────┘
```

Two things to read off it. **The feature tracker is inside the loop, not before
it** — it consumes the predicted state to know where to look, which is the
tightest coupling in the system and the reason VIO degrades gracefully instead
of failing hard. And **landmarks never enter the state**: they are triangulated,
used, and projected away inside the update box, which is the single design
decision that makes an MSCKF's cost independent of how much the camera sees.
