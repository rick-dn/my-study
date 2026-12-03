# Plan — Navigation

Broad coverage map for a staff-level interview on state estimation: VIO/VINS, SLAM, sensor fusion and filtering. Scope is **estimation**, not learned perception — no object detection or segmentation.

This is a *coverage* list, deliberately without hours or ordering. It answers "what must I be able to discuss", not "what do I build next".

---

## M1 — Estimation foundations

| # | Topic |
|---|---|
| M1.1 | Bayes filter as the general recursion; where everything else is a special case |
| M1.2 | Gaussians: conditioning, marginalisation, the two forms of the product |
| M1.3 | Least squares, weighted and nonlinear; normal equations |
| M1.4 | MAP vs MMSE vs ML, and when they coincide |
| M1.5 | Covariance form vs information form, and why the latter is the bridge to factor graphs |
| M1.6 | Fisher information and the Cramér-Rao bound as a floor on achievable accuracy |

## M2 — Linear Kalman filter

| # | Topic |
|---|---|
| M2.1 | Gain derivation, and the two routes to it (minimise posterior covariance; product of Gaussians) |
| M2.2 | Predict/update cycle; Joseph form and numerical symmetry |
| M2.3 | Process vs measurement noise, and what tuning each one actually does |
| M2.4 | Steady-state behaviour and the analytic gain |
| M2.5 | Observability matrix, rank, and unobservable states |
| M2.6 | Steady-state and information-filter variants |

## M3 — Nonlinear & manifold estimation

| # | Topic |
|---|---|
| M3.1 | EKF, linearisation error, and where it bites |
| M3.2 | Error-state / indirect EKF — why estimate the error rather than the state |
| M3.3 | UKF and sigma points; when it's worth the cost |
| M3.4 | Particle filters, and the regimes that justify them |
| M3.5 | SO(3)/SE(3): exp, log, right vs left perturbation, `J_r`, Adjoint |
| M3.6 | Quaternions: Hamilton vs JPL, double cover, 3-DOF error on a 4-vector |
| M3.7 | Invariant EKF: group-affine condition, invariant error, log-linear dynamics |

## M4 — Inertial sensing & INS

| # | Topic |
|---|---|
| M4.1 | IMU error model: white noise plus random-walk bias; scale factor and misalignment |
| M4.2 | Allan variance and reading a datasheet into filter parameters |
| M4.3 | Strapdown propagation of attitude, velocity, position |
| M4.4 | Gravity model, and Earth-rate/Coriolis terms — when they matter and when they don't |
| M4.5 | Dead-reckoning error growth: accel bias `~½bt²`, gyro bias `~⅙gεt³` |
| M4.6 | Initialisation: static levelling, gyrocompassing, in-motion alignment |
| M4.7 | ZUPT and other motion constraints |

## M5 — Aiding sensors

| # | Topic |
|---|---|
| M5.1 | GNSS: pseudoranges, DOP, RTK and carrier phase, multipath, latency |
| M5.2 | Barometer: ISA model, drift with weather, height-above-takeoff vs MSL |
| M5.3 | Magnetometer: hard/soft iron, calibration, and why it's unreliable on a powered airframe |
| M5.4 | Lidar and radar: scan matching, ICP/NDT, Doppler velocity |
| M5.5 | Optical flow and downward-camera velocity; height coupling |
| M5.6 | Range/altimeter sensors, wheel odometry, air data |
| M5.7 | Sensor characterisation: turning a spec sheet into an honest `R` |

## M6 — Fusion architectures & VIO

| # | Topic |
|---|---|
| M6.1 | Loose vs tight coupling, and what loose coupling throws away |
| M6.2 | Filter vs smoother; fixed-lag as the middle ground |
| M6.3 | Cascaded estimators and the correlations they hide |
| M6.4 | Delayed, out-of-sequence and multi-rate measurements |
| M6.5 | MSCKF: sliding-window visual update, nullspace projection, QR compression |
| M6.6 | Optimisation-based VIO (VINS-Mono/OKVIS style): windows, keyframes, marginalisation priors |
| M6.7 | IMU preintegration on the manifold, with bias correction |
| M6.8 | VIO initialisation and scale recovery; monocular vs stereo |
| M6.9 | Centralised vs federated/distributed fusion |

## M7 — Smoothing, factor graphs & SLAM

| # | Topic |
|---|---|
| M7.1 | Factor-graph formulation; relationship to bundle adjustment |
| M7.2 | Variable elimination, ordering, fill-in; sparse Cholesky |
| M7.3 | Incremental smoothing (iSAM-style); fixed-lag vs full batch |
| M7.4 | Pose-graph SLAM and relative-pose constraints |
| M7.5 | Loop-closure detection: bag-of-words, learned place recognition, geometric verification |
| M7.6 | Relocalisation and map reuse |
| M7.7 | Map representation and management: landmarks, occupancy, TSDF, submaps |
| M7.8 | Drift, global consistency, and what loop closure does to the covariance |

## M8 — Observability, consistency & integrity

| # | Topic |
|---|---|
| M8.1 | What's observable: monocular vs stereo VIO, GNSS-aided, the unobservable directions in each |
| M8.2 | Gauge freedom and how it shows up in a filter versus a smoother |
| M8.3 | NEES, chi-square bounds, Monte Carlo consistency testing |
| M8.4 | Over- and under-confidence, and why an honest covariance is the whole product |
| M8.5 | First-estimates Jacobians; spurious information along unobservable directions |
| M8.6 | Innovation gating, Mahalanobis tests, and the threshold trade-off |
| M8.7 | Fault detection and exclusion; GNSS spoofing and jamming |
| M8.8 | Protection levels and integrity monitoring |
| M8.9 | Degraded modes, sensor dropout, divergence detection and recovery |

## M9 — Calibration, timing & systems

| # | Topic |
|---|---|
| M9.1 | Camera–IMU extrinsics and time offset; what each motion profile makes observable |
| M9.2 | Online vs offline calibration; putting calibration parameters in the state |
| M9.3 | Hardware sync vs software timestamps; exposure midpoint; clock drift |
| M9.4 | Rolling-shutter effects and compensation |
| M9.5 | Coordinate frames end to end: body, IMU, camera optical, ENU/NED, map/odom/base_link |
| M9.6 | Compute budgets on embedded hardware; latency vs accuracy; determinism |
| M9.7 | Log, replay and regression testing of an estimator |
| M9.8 | Evaluation: ATE/RPE, and benchmark datasets (EuRoC, TUM-VI, KITTI) |

---

## The five questions behind most deep probes

Whichever topic an interviewer opens with, staff-level follow-ups usually reduce to one of these. Worth being able to answer each for every module above.

1. **What's observable here, and what isn't?**
2. **What's the degenerate case, and how would you detect it?**
3. **Is your covariance honest?**
4. **Where does the time go** — latency, compute, and what you'd cut?
5. **What do you do when a sensor lies?**

---

*Next step: decide which of M1–M9 are essential versus extra, then cost and order them.*
