# Plan — Geometric Perception

Study plan for perception topics 1–10. Formula-focused coverage, derivations named only where they earn it, each paired with something runnable.

---

## 1. Camera models & intrinsics · ~13h

**Cover:** pinhole projection, homogeneous coordinates, `K` and what each entry controls, normalised coordinates, radial-tangential vs equidistant/fisheye distortion, the projection Jacobian w.r.t. a point, why undistort is iterative but distort is closed form.
**Skip:** nothing — this is the shortest formula set in the plan and all of it gets used.
**Build:** `project`/`unproject`, `distort`/`undistort` with Newton iteration, both models behind one interface, Jacobian checked against numerical diff, distortion-field plot.
**ROS:** `sensor_msgs/CameraInfo` field by field (`K`, `D`, `R`, `P`), `image_geometry::PinholeCameraModel`, `image_proc` for rectification. Pull real `CameraInfo` off the SITL camera.
**Done:** project→unproject round-trips sub-pixel across the whole image, corners included.

## 2. Frames & rigid-body transforms · ~2h

**Cover:** `R_AB` subscript convention, SE(3) composition and inverse, frame conventions (REP-103/105, ENU vs NED), the camera optical frame rotation.
**Skip:** all Lie machinery — `exp`/`log`/`J_r` aren't needed until topic 6. This is matrix algebra only.
**Build:** nothing standalone; it's notation you apply immediately in topic 1.
**ROS:** `tf2` as a tree of SE(3), `TransformStamped`, `lookup_transform` and which direction it returns, `tf2_echo` / `view_frames` on the SITL drone's live tree.
**Done:** you can predict a `lookup_transform` result's direction before running it, and explain the `camera_link → camera_optical_frame` rotation.

## 3. Calibration · ~7h

**Cover:** planar-target homographies → constraints on `ω = K⁻ᵀK⁻¹`, two constraints per view and the minimum count, Cholesky recovery of `K`, nonlinear refinement on reprojection error, degenerate target poses.
**Skip:** the constraint algebra in full, and implementing Zhang end to end. Know the shape and the failure modes.
**Build:** nothing — theory plus tool fluency.
**ROS:** `camera_calibration` on a real target; read the residual *pattern*, not just the single reprojection number; inspect the `CameraInfo` it emits. `kalibr` for the stereo/fisheye cases.
**Done:** you can explain why a 0.2 px reprojection error can still be a bad calibration, and how many views in what poses.

## 4. Two-view geometry · ~20h

**Cover:** E vs F and the role of `K`, the epipolar constraint, epipoles and epipolar lines, normalised 8-point, rank-2 constraint, E decomposition into four `R/t`, cheirality, scale unobservability, homography and the plane-induced form, degeneracies (pure rotation kills E, planar scenes make F ambiguous).
**Keep one derivation:** why four solutions fall out of E. The "why" *is* the interview answer.
**Skip:** the 5-point algorithm's internals — know it exists and why it beats 8-point.
**Build:** normalised 8-point, E decomposition, cheirality check, plus degeneracy demos for pure rotation and planar scenes.
**ROS/tools:** OpenCV `findEssentialMat`, `recoverPose`, `findHomography` as ground truth to check yourself against; two-view pose from the SITL camera vs logged `tf`.
**Done:** known relative pose recovered up to scale, and both degeneracies reproduced as plots.

## 5. Triangulation & depth · ~13h

**Cover:** DLT triangulation and why it isn't optimal, reprojection-error refinement, inverse-depth parameterisation and why filters prefer it, uncertainty ellipsoid elongation along the ray, small-baseline and at-infinity degeneracy.
**Skip:** derivations; the formulas are short and the behaviour is the point.
**Build:** DLT, Gauss-Newton refinement, inverse-depth variant, baseline-sweep plot of DLT vs refined error. This is what the VIO update later imports.
**ROS:** triangulate real tracked features from the SITL camera against logged `tf`; cross-check against `cv2.triangulatePoints`.
**Done:** refined beats DLT measurably, and the small-baseline collapse is plotted rather than asserted.

## 6. Pose estimation · ~21h + Lie prerequisite

**This is where Lie theory becomes unavoidable** — the first topic that *optimises over* a rotation rather than producing one from SVD. Do blocks b–k of the Lie module immediately before this.

**Cover:** DLT PnP, P3P and its four roots, EPnP in outline, reprojection error on SE(3), Gauss-Newton on the manifold using `J_r`, the pose Jacobian, degeneracies (coplanar, near-collinear, narrow FOV).
**Keep one derivation:** the pose Jacobian's *structure* — which blocks are nonzero and the chain-rule path. Not every entry.
**Skip:** P3P's quartic roots, EPnP internals.
**Build:** DLT PnP, GN refinement on SE(3), Jacobian vs numerical diff, RANSAC-ready interface.
**ROS:** `cv2.solvePnPRansac` as the baseline to match; localise against a known target in SITL and publish the result as a `tf`.
**Done:** pose error within tolerance on synthetic and real data, Jacobian verified.

## 7. Stereo & dense depth · ~8h

**Cover:** rectification as a homography pair, the rectified epipolar constraint, `Z = fB/d`, depth uncertainty `σ_Z ∝ Z²/(fB)`, baseline–range trade-off, sub-pixel disparity, active vs passive depth and their failure modes (textureless, specular, sunlight).
**Keep one derivation:** the `σ_Z` error propagation. Two lines, and asked directly.
**Skip:** SGM internals.
**Build:** rectify from calibration, block-matching disparity with sub-pixel fit, left-right consistency check, measured-vs-predicted `σ_Z` plot over range.
**ROS:** `stereo_image_proc`, `stereo_msgs/DisparityImage`, `image_proc`; RealSense via `realsense2_camera` and compare its depth against your own disparity.
**Done:** measured depth error over range matches the `Z²/(fB)` prediction.

## 8. Feature front end · ~30h

**Cover:** structure tensor and its eigenvalues, Harris vs Shi-Tomasi and why trackers prefer `min(λ)`, NMS, bucketing, brightness constancy and the optical-flow constraint, the aperture problem, pyramidal Lucas-Kanade and level choice, forward-backward rejection, track lifetime and re-detection, descriptors (ORB/SIFT) vs tracking, learned features and when they're worth it.
**Skip:** descriptor internals (SIFT's orientation histograms), learned architectures. For learned features, have a *deployment* opinion, not an implementation.
**Build:** Harris/Shi-Tomasi + NMS + bucketing with a measured repeatability score; then pyramidal KLT with forward-backward rejection and a track-length histogram. **This is the biggest implementation gap in the plan — budget generously.**
**ROS:** `cv2.goodFeaturesToTrack` / `calcOpticalFlowPyrLK` as reference; run your tracker on the live SITL stream at frame rate.
**Done:** tracks hold across a real sequence with measured lifetimes and a defensible rejection rate.

## 9. Robust estimation · ~16h

**Cover:** RANSAC, iteration count `N = log(1−p)/log(1−wˢ)` and its sensitivity to `s`, threshold from the noise model, MSAC vs RANSAC scoring, adaptive termination, why minimal solvers go inside; then M-estimators (Huber, Cauchy), influence functions, IRLS and its equivalence to a re-weighted solve.
**Keep one derivation:** the iteration-count formula. One line, and they'll make you put numbers in it.
**Skip:** influence-function algebra.
**Build:** one generic RANSAC wrapper reused across topics 4, 6 and 9's estimators; breakdown curve vs outlier ratio; Huber/Cauchy IRLS dropped into the topic-10 solver.
**ROS:** OpenCV's `*Ransac` variants as the comparison point.
**Done:** holds up at 50% outliers across all three estimators.

## 10. Bundle adjustment & multi-view · ~32h

**Cover:** reprojection-error cost over poses and points, manifold parameterisation and the `⊞` update, Jacobian block structure, Gauss-Newton vs LM and what damping does, gauge freedom and fixing the first camera plus scale, information-matrix sparsity, Schur complement and the reduced camera system, variable ordering and fill-in; then SfM pipeline structure, incremental vs global.
**Keep two derivations:** the Jacobian *block structure*, and the Schur complement *structure* — why eliminating points is cheap. Not the full algebra.
**Skip:** sparse Cholesky internals, and implementing the scaled sparse solver.
**Build:** two-view manifold GN/LM with verified Jacobians, gauge fixing, robust kernels from topic 9, convergence plot from a perturbed init. Then sparsity-pattern visualisation and a dense-vs-reduced cost measurement.
**ROS/tools:** `g2o` or GTSAM as the reference to match; `ceres` for comparison. Refine a two-view SITL reconstruction.
**Done:** converges from a deliberately perturbed initialisation with verified Jacobians; you can draw the sparsity pattern and quote the cost scaling.

---

**Rough total ~162h**, excluding the ~10h Lie block that slots in before topic 6.

Two structural notes. **Order is 1 → 2 → 3 → 4 → 5 → [Lie] → 6 → 7 → 8 → 9 → 10**, except topic 7 (stereo) is independent and can move earlier if you want a quick win. And topics 5 and 8 are the two that the navigation VIO work imports directly, so they need to be correct rather than merely understood.
