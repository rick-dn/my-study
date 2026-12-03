# Plan — Navigation

Staff-level interview prep on state estimation: INS, sensor fusion, filtering, VIO.
Scope is **estimation**, not learned perception.

How this plan is used:

- **Ordered**, not a coverage list. Each block depends only on the blocks above it.
- **Formulas and what to do with them.** No derivations unless the structure *is* the answer.
- ROS and practical ties are handled per block as we build, not planned here.
- Trimmed to the absolute must. What was dropped is listed at the bottom, so nothing
  is lost silently — it can be pulled back in if time allows.

**34 blocks.**

---

## N1 — Foundations

| # | Topic | was |
|---|---|---|
| N1.1 | Frames and notation: body / IMU / camera / NED, the `T_ab` convention | M9.5 |
| N1.2 | Gaussian conditioning and marginalisation — the two result formulas | M1.2 |
| N1.3 | Bayes filter recursion: predict/update in two lines | M1.1 |
| N1.4 | Covariance form vs information form: `Λ = P⁻¹`, `η = Λμ` | M1.5 |

## N2 — Linear Kalman filter

| # | Topic | was |
|---|---|---|
| N2.1 | The five KF equations; Joseph form | M2.2 |
| N2.2 | `Q` and `R`: what tuning each one actually does | M2.3 |
| N2.3 | Observability matrix, rank, unobservable states | M2.5 |

## N3 — Manifold toolkit

Must come before any nonlinear filter.

| # | Topic | was |
|---|---|---|
| N3.1 | SO(3)/SE(3): hat, exp, log, right perturbation, `J_r`, Adjoint | M3.5 |
| N3.2 | Quaternions: Hamilton convention, 3-DOF error on a 4-vector | M3.6 |

## N4 — Nonlinear filtering

| # | Topic | was |
|---|---|---|
| N4.1 | EKF: Jacobians, and where linearisation bites | M3.1 |
| N4.2 | Error-state EKF: the structure, and why estimate the error | M3.2 |

## N5 — IMU and INS

| # | Topic | was |
|---|---|---|
| N5.1 | IMU error model; datasheet noise density → `Q` | M4.1, M4.2 |
| N5.2 | Strapdown propagation of attitude, velocity, position | M4.3 |
| N5.3 | Dead-reckoning error growth: accel bias `~½bt²`, gyro bias `~⅙gεt³` | M4.5 |
| N5.4 | Initialisation by static levelling | M4.6 |

## N6 — Aiding sensors

| # | Topic | was |
|---|---|---|
| N6.1 | GNSS: position/velocity fix, DOP, latency | M5.1 |
| N6.2 | Barometer: ISA model, height above takeoff | M5.2 |
| N6.3 | Magnetometer: hard/soft iron, why it lies on a powered airframe | M5.3 |
| N6.4 | Delayed, out-of-sequence and multi-rate measurements | M6.4 |
| N6.5 | Loose vs tight coupling, and what loose coupling throws away | M6.1 |

## N7 — Consistency and integrity

The staff-level differentiator. Not optional.

| # | Topic | was |
|---|---|---|
| N7.1 | Innovation gating, Mahalanobis test, threshold trade-off | M8.6 |
| N7.2 | NEES, chi-square bounds, honest vs over-confident covariance | M8.3, M8.4 |
| N7.3 | First-estimates Jacobians; spurious information along unobservable directions | M8.5 |
| N7.4 | Degraded modes, sensor dropout, divergence detection and recovery | M8.9 |

## N8 — VIO and smoothing, minimum viable

| # | Topic | was |
|---|---|---|
| N8.1 | Filter vs smoother; fixed-lag as the middle ground | M6.2 |
| N8.2 | IMU preintegration: what it gives you (result, not derivation) | M6.7 |
| N8.3 | MSCKF: sliding window, nullspace projection — concept level | M6.5 |
| N8.4 | Factor graphs and their relation to bundle adjustment | M7.1 |
| N8.5 | Pose graph; what loop closure does to the covariance | M7.4, M7.8 |
| N8.6 | VIO observability: mono vs stereo, the unobservable directions in each | M8.1 |

## N9 — Cheap high-yield answers

One short block each.

| # | Topic | was |
|---|---|---|
| N9.1 | Camera–IMU extrinsics and time offset: what motion makes them observable | M9.1 |
| N9.2 | VIO initialisation and scale recovery | M6.8 |
| N9.3 | UKF vs EKF: when it is worth the cost | M3.3 |
| N9.4 | ATE/RPE and the benchmark datasets | M9.8 |

---

## The five questions behind most deep probes

Whichever topic an interviewer opens with, staff-level follow-ups usually reduce to
one of these. Worth being able to answer each for every block above.

1. **What's observable here, and what isn't?**
2. **What's the degenerate case, and how would you detect it?**
3. **Is your covariance honest?**
4. **Where does the time go** — latency, compute, and what you'd cut?
5. **What do you do when a sensor lies?**

---

## Deliberately dropped

Kept here so the cut is visible, not forgotten.

| Area | Dropped |
|---|---|
| Foundations | least squares and normal equations; MAP vs MMSE vs ML; Fisher information and the Cramér–Rao bound |
| Kalman filter | gain derivation; steady-state gain; steady-state and information-filter variants |
| Nonlinear | particle filters; invariant EKF (group-affine, log-linear dynamics) |
| INS | gravity model, Earth-rate and Coriolis terms; gyrocompassing and in-motion alignment; ZUPT |
| Aiding | RTK and carrier phase; lidar and radar scan matching, ICP/NDT; optical flow; range sensors, wheel odometry, air data; turning a spec sheet into an honest `R` |
| Fusion | cascaded estimators; centralised vs federated fusion; optimisation-based VIO internals (VINS-Mono/OKVIS marginalisation priors) |
| SLAM | variable elimination and ordering, sparse Cholesky; incremental smoothing (iSAM); loop-closure detection and place recognition; relocalisation and map reuse; map representations (occupancy, TSDF, submaps) |
| Integrity | gauge freedom; GNSS spoofing and jamming; protection levels and integrity monitoring |
| Systems | online vs offline calibration; hardware sync and clock drift; rolling shutter; compute budgets and determinism; log, replay and regression testing |
