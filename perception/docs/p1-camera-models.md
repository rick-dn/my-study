# P1 — Camera models and intrinsics

Six blocks. Everything later in the plan projects through one of these.

- [P1.1 Camera-frame point to pixel](#p11--camera-frame-point-to-pixel)
- [P1.2 Pixel to ray](#p12--pixel-to-ray)
- [P1.3 Radial-tangential distortion](#p13--radial-tangential-distortion)
- [P1.4 Undistortion](#p14--undistortion)
- [P1.5 Equidistant projection](#p15--equidistant-projection)
- [P1.6 Fisheye distortion](#p16--fisheye-distortion)

---

## P1.1 — Camera-frame point to pixel

**Goal:** given a point whose coordinates are known in the camera frame, output
the pixel it lands on.

How the point got into the camera frame is P2's job, not this block's. Here it
is given.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $c$ | frame | camera optical frame: origin at the optical centre, $x$ right, $y$ down, $z$ forward along the optical axis |
| $p^c = (X, Y, Z)^\top$ | $\mathbb{R}^3$ | the point, in metres, in frame $c$ |
| $(x, y)$ | $\mathbb{R}^2$ | **normalised coordinates**: the point divided through by its own depth, i.e. where its ray crosses the plane $Z = 1$. Unitless |
| $f_x, f_y$ | scalar | focal length **in pixels**: $f_x = f_\text{metres} / \text{pixel width}$. Two, because pixels need not be square |
| $c_x, c_y$ | scalar | **principal point** in pixels: where the optical axis pierces the image. Near the image centre, never exactly it |
| $s$ | scalar | skew. Zero on every real sensor |
| $K$ | $3\times3$ | **intrinsic matrix**, packaging those five |
| $(u, v)$ | $\mathbb{R}^2$ | pixel coordinates, $u$ across, $v$ down, from the top-left corner |
| $\lambda$ | scalar | the free scale of a homogeneous vector |

### Transform

Divide by depth, then scale into pixels:

$$x = \frac{X}{Z}, \qquad y = \frac{Y}{Z}$$

$$u = f_x\,x + c_x, \qquad v = f_y\,y + c_y$$

Those two steps packaged as one matrix:

```math
K = \begin{bmatrix} f_x & s & c_x \\ 0 & f_y & c_y \\ 0 & 0 & 1 \end{bmatrix}
```

```math
\lambda \begin{bmatrix} u \\ v \\ 1 \end{bmatrix} = K\,p^c, \qquad \lambda = Z
```

$K$ applied to $p^c$ returns a 3-vector whose third element is $Z$. Divide
through by it and the first two elements are $u$ and $v$. The perspective
division is not a separate factor in that equation — it *is* $\lambda$.

### What to do with it

- The division by $Z$ is the entire camera. Everything perspective does — distant things smaller, parallel lines converging — is that one operation.
- $Z$ is destroyed by it. Scaling $X, Y, Z$ together gives the same pixel, so a pixel is a ray and not a point. That is why P5 (triangulation) and P7 (stereo) exist.
- $K$ computes nothing new. It is bookkeeping that composes with other matrices, and that composability is its only purpose.

### Practical issues

- $Z = 0$ divides by zero, and $Z < 0$ is behind the camera yet still returns a plausible-looking pixel. Both need explicit guarding; the second is why P4 needs a cheirality check.
- The ROS optical frame is $z$-forward, while the ROS body frame is $x$-forward. `camera_link` $\to$ `camera_optical_frame` is a fixed rotation between them, and ignoring it breaks every first projection attempt.
- In `sensor_msgs/CameraInfo`, `K` is this matrix row-major in 9 doubles: $f_x$ = `K[0]`, $c_x$ = `K[2]`, $f_y$ = `K[4]`, $c_y$ = `K[5]`.
- `CameraInfo.P` is **not** `K` — after rectification `P` carries a different focal length and principal point, and mixing them up shifts every reprojection by a few pixels.

---

## P1.2 — Pixel to ray

**Goal:** given a pixel, output the 3D direction in the camera frame that
produced it.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $d$ | $\mathbb{R}^3$ | ray direction in frame $c$. A direction, not a point |

### Transform

```math
d = K^{-1} \begin{bmatrix} u \\ v \\ 1 \end{bmatrix}
```

$$p^c = Z\,d \quad \text{for any } Z > 0$$

The second line is the ray: a one-parameter family, not a point. $d$ defines
the ray; sliding $Z$ traverses it.

### What to do with it

- $d$ comes back with third element $1$, so $d = (x, y, 1)$ — the normalised coordinates of P1.1. Pixel $\to$ ray and ray $\to$ pixel are exact inverses, which is the round-trip test for the model.
- $Z$ is unrecoverable from one pixel. Pinning it down is the entire job of a second view or a second sensor.
- $K$ is upper triangular with $1$ in the corner, so it inverts in closed form whenever $f_x, f_y \neq 0$. No solve is needed.

### Practical issues

- $d$ and $2d$ are the same ray, so $d$'s length carries no information. Normalise it to unit length for angle computations, but **not** before using it as $(x, y, 1)$.
- $Z < 0$ gives the mirrored ray behind the camera. It satisfies the algebra and is geometrically wrong.

---

## P1.3 — Radial-tangential distortion

**Goal:** given ideal normalised coordinates, output where the real lens
actually puts them.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $r$ | scalar | radial distance of the input from the optical axis, **in normalised units**: $r^2 = x^2 + y^2$. An intermediate, not a parameter |
| $k_1, k_2, k_3$ | scalar | **radial** coefficients: the lens bends rays more at the edge than the centre |
| $p_1, p_2$ | scalar | **tangential** coefficients: the lens is not perfectly parallel to the sensor |
| $D$ | — | the five of them together, $(k_1, k_2, p_1, p_2, k_3)$ |
| $(x_d, y_d)$ | $\mathbb{R}^2$ | distorted normalised coordinates — still unitless, still on the $Z=1$ plane |

($p_1, p_2$ are scalars and unrelated to the point $p^c$. The clash is standard
and unavoidable; the superscript is the tell.)

### Transform

$$r^2 = x^2 + y^2$$

$$x_d = x\,(1 + k_1 r^2 + k_2 r^4 + k_3 r^6) \;+\; 2 p_1 x y + p_2 (r^2 + 2x^2)$$

$$y_d = y\,(1 + k_1 r^2 + k_2 r^4 + k_3 r^6) \;+\; p_1 (r^2 + 2y^2) + 2 p_2 x y$$

The bracket is the radial part — a pure scaling depending only on how far out
you are. The rest is tangential.

### What to do with it

- Distortion acts on **normalised coordinates, before $K$**. The full order is $p^c \to (x,y) \to (x_d,y_d) \to K \to$ pixel. Applying $K$ first and distorting afterwards is a silent, common error.
- $k_1$ alone usually does most of the work: $k_1 < 0$ is barrel (wide-angle, edges pulled in), $k_1 > 0$ is pincushion.
- This direction is closed form. The reverse is not, which is P1.4.

### Practical issues

- Fitting more coefficients on too few views makes calibration worse, not better. Extra terms soak up noise and then misbehave outside the calibrated region.
- In `CameraInfo` with `distortion_model: plumb_bob`, `D` is ordered $[k_1, k_2, p_1, p_2, k_3]$ — the tangential pair sits **between** the radial terms, which is a frequent transcription bug.
- The polynomial is only valid where it was fitted. Evaluated outside the calibrated field of view it diverges rather than degrading.

---

## P1.4 — Undistortion

**Goal:** given the distorted coordinates the lens produced, output the ideal
pinhole ones.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $L(r)$ | scalar | the **radial factor**, naming P1.3's bracket: $L(r) = 1 + k_1 r^2 + k_2 r^4 + k_3 r^6$ |
| $t_x, t_y$ | scalar | the **tangential terms** of P1.3: $t_x = 2p_1xy + p_2(r^2+2x^2)$, $t_y = p_1(r^2+2y^2) + 2p_2xy$ |
| $n$ | index | iteration counter; $(x_n, y_n)$ is the estimate after $n$ iterations |

### Transform

P1.3 rearranged to put the unknown on the left:

$$x = \frac{x_d - t_x}{L(r)}, \qquad y = \frac{y_d - t_y}{L(r)}$$

Both $t$ and $L$ depend on the unknown, so solve it as a fixed point — start at
the input and iterate:

```
  x_0 = x_d ,  y_0 = y_d

  repeat:
      r_n^2  = x_n^2 + y_n^2
      x_n+1  = ( x_d - t_x(x_n, y_n) ) / L(r_n)
      y_n+1  = ( y_d - t_y(x_n, y_n) ) / L(r_n)
  until the step falls below tolerance        ->  (x, y)
```

### What to do with it

- There is no closed form. The forward map is degree 6 in two variables, so every library iterates.
- 3–5 iterations suffice near the centre, more at the edges where $r$ is large and $L(r)$ is furthest from 1. Convergence is worst exactly where wide-FOV accuracy matters.
- Distort then undistort, round-tripping to well under a pixel across the whole image including corners, is the acceptance test for the entire model.

### Practical issues

- It can diverge for strong distortion or points outside the calibrated FOV. Cap the iteration count and treat non-convergence as a failed pixel rather than returning the last estimate.
- For a whole image nobody iterates per pixel at run time. Precompute a pixel-to-pixel map once and resample — `initUndistortRectifyMap` then `remap`. That is what `image_proc`'s rectify node does, which is why `/image_rect` is nearly free while a one-off `undistortPoints` is not.

---

## P1.5 — Equidistant projection

**Goal:** given a camera-frame point, output image coordinates for a lens whose
field of view exceeds what the pinhole model can represent.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $\rho$ | scalar | radial distance off the optical axis **in metres**: $\rho = \sqrt{X^2 + Y^2}$. A different quantity from P1.3's $r$, which was in normalised units |
| $\theta$ | scalar | angle between the ray and the optical axis, in radians |
| $(x_e, y_e)$ | $\mathbb{R}^2$ | equidistant image coordinates, unitless |

### Transform

$$\rho = \sqrt{X^2 + Y^2}, \qquad \theta = \operatorname{atan2}(\rho,\, Z)$$

$$x_e = \theta\,\frac{X}{\rho}, \qquad y_e = \theta\,\frac{Y}{\rho}$$

$X/\rho$ and $Y/\rho$ are just the direction within the image plane, unchanged
from the pinhole case. Only the **radius** differs:

| Model | Radius |
|---|---|
| pinhole | $\tan\theta$ |
| equidistant | $\theta$ |

### What to do with it

- That substitution is the whole model. $\tan\theta \to \infty$ as $\theta \to 90°$, so a pinhole camera cannot represent a ray at or past the horizon however many coefficients you add. $\theta$ stays finite and linear, so a 180°+ lens is representable.
- The crossover is around 120° FOV. Below it, radial-tangential fits fine; above it, the polynomial needs ever more terms and still diverges at the edge. This is the usual cause of a calibration that will not converge on a wide-FOV rig.
- Equidistant means equal angles map to equal radii — twice as far off-axis lands twice as far from the image centre. Hence the name.

### Practical issues

- $\rho = 0$ is the point on the optical axis, where $X/\rho$ is $0/0$. Special-case it to $x_e = y_e = 0$.
- `CameraInfo.distortion_model: equidistant` selects this family. OpenCV puts it in a separate `cv::fisheye` namespace rather than as extra coefficients, precisely because it is a different projection and not a correction to the pinhole one.
- Wide-FOV is the norm on VIO rigs, not an exotic case — the RealSense T265 is fisheye, as are most drone VIO cameras.

---

## P1.6 — Fisheye distortion

**Goal:** given the angle off the optical axis, output the distorted angle that
the real fisheye lens produces, before the radius is formed.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $\theta_d$ | scalar | the distorted angle |
| $k_1 \ldots k_4$ | scalar | the four fisheye coefficients. **A different set** from P1.3's radial $k$'s — same letter, different model, and the two are never used together |
| $(x_f, y_f)$ | $\mathbb{R}^2$ | distorted fisheye image coordinates |

### Transform

$$\theta_d = \theta\,(1 + k_1\theta^2 + k_2\theta^4 + k_3\theta^6 + k_4\theta^8)$$

$$x_f = \theta_d\,\frac{X}{\rho}, \qquad y_f = \theta_d\,\frac{Y}{\rho}$$

### What to do with it

- The polynomial is in **$\theta$**, not in $r$. That is the structural difference from P1.3: the correction is applied to the angle while it is still bounded, rather than to a radius that has already blown up.
- Four coefficients, no tangential terms. The model assumes rotational symmetry and does not represent sensor tilt.
- Then $K$ as usual, so the full chain is $p^c \to \theta \to \theta_d \to (x_f, y_f) \to K \to$ pixel.

### Practical issues

- Inverting it has the same problem as P1.4 and the same fix — iterate, or precompute a remap table.
- Do not mix the two models. A `CameraInfo` with `plumb_bob` and five coefficients means P1.3; one with `equidistant` and four means P1.5 plus P1.6. Feeding one model's coefficients to the other produces a plausible image that is wrong by tens of pixels at the edges.

---

## The whole pipeline

```
  p^c  ->  normalise (/Z)  ->  distort (D)  ->  K  ->  pixel        pinhole
  p^c  ->  theta           ->  distort (k)  ->  K  ->  pixel        fisheye
```

Deliberately **not** in this file: the projection Jacobian $\partial\pi/\partial p^c$.
It only means anything chained with something else, and the first time that
happens is P5's triangulation refinement — so it is introduced there, at the
point of need.

---

*Next: P2 — frames and rigid-body transforms, which supplies the $p^c$ this
file assumed was given.*
