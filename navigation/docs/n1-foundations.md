# N1 — Foundations

Four blocks. Everything later in the plan is built from these.

- [N1.1 Frames and notation](#n11--frames-and-notation)
- [N1.2 Gaussian conditioning and marginalisation](#n12--gaussian-conditioning-and-marginalisation)
- [N1.3 Bayes filter recursion](#n13--bayes-filter-recursion)
- [N1.4 Covariance form vs information form](#n14--covariance-form-vs-information-form)

---

## N1.1 — Frames and notation

**Goal:** given a point whose coordinates are known in frame $b$, output the
coordinates of **the same physical point** in frame $a$.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $w$ | frame | world / navigation frame, fixed to the earth (NED) |
| $b$ | frame | body frame, fixed to the airframe (IMU) |
| $c$ | frame | camera optical frame |
| $p^b$ | $\mathbb{R}^3$ | coordinates of a point, expressed in frame $b$ |
| $R_{ab}$ | $SO(3)$ | rotation matrix mapping $b$-coordinates to $a$-coordinates |
| $t_{ab}$ | $\mathbb{R}^3$ | origin of frame $b$, expressed in frame $a$ |
| $T_{ab}$ | $SE(3)$ | the pair $(R_{ab}, t_{ab})$ as one $4\times4$ matrix |

Read the subscript **right to left**: $T_{ab}$ takes something in $b$ and gives
it in $a$. The inner indices cancel when you compose.

### Transform

$$p^a = R_{ab}\,p^b + t_{ab}$$

Same thing in homogeneous coordinates, which is why $SE(3)$ is useful:

```math
\begin{bmatrix} p^a \\ 1 \end{bmatrix}
=
\underbrace{\begin{bmatrix} R_{ab} & t_{ab} \\ 0^\top & 1 \end{bmatrix}}_{T_{ab}}
\begin{bmatrix} p^b \\ 1 \end{bmatrix}
```

**Compose** (chain two hops, inner index cancels):

$$T_{ac} = T_{ab}\,T_{bc}$$

**Invert** (swap the indices):

$$R_{ba} = R_{ab}^\top, \qquad t_{ba} = -R_{ab}^\top t_{ab}$$

Note $t_{ba} \neq -t_{ab}$. The translation has to be rotated before negating.

### The two conventions you must fix once

```
   NED (world)            body                 camera optical
     x → North            x → forward            x → right
     y → East             y → right              y → down
     z → Down             z → down               z → forward
```

So $R_{bc}$ — body from camera — is a fixed permutation plus the mounting
rotation, and it is *not* identity even for a perfectly-aligned camera.

### Practical issues

- ENU vs NED silently flips the sign of $z$ and of yaw; a baro or GPS altitude dropped into the wrong one looks like a diverging filter, not a bug.
- $R^{-1} = R^\top$ holds **only** while $R$ is orthonormal — after many numerical updates it drifts, so re-orthonormalise.
- Half of all sign errors are a reversed subscript order; write the frame pair on every rotation, never a bare `R`.

---

## N1.2 — Gaussian conditioning and marginalisation

**Goal:** given one joint Gaussian over two stacked blocks of variables, output
the Gaussian over the first block alone — either by **throwing the second away**
(marginalise) or by **observing its value** (condition).

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $x$ | $\mathbb{R}^n$ | the block we want to keep |
| $y$ | $\mathbb{R}^m$ | the block we discard or observe |
| $\mu_x, \mu_y$ | $\mathbb{R}^n, \mathbb{R}^m$ | means of the two blocks |
| $\Sigma_{xx}, \Sigma_{yy}$ | $n\times n$, $m\times m$ | the two self-covariances |
| $\Sigma_{xy}$ | $n\times m$ | cross-covariance, $\Sigma_{yx} = \Sigma_{xy}^\top$ |
| $y^\ast$ | $\mathbb{R}^m$ | the actual observed value of $y$ |

Starting point, the joint:

```math
\begin{bmatrix} x \\ y \end{bmatrix}
\sim
\mathcal{N}\!\left(
\begin{bmatrix} \mu_x \\ \mu_y \end{bmatrix},
\begin{bmatrix} \Sigma_{xx} & \Sigma_{xy} \\ \Sigma_{yx} & \Sigma_{yy} \end{bmatrix}
\right)
```

### Transform 1 — marginalise (discard $y$)

$$p(x) = \mathcal{N}(\mu_x,\ \Sigma_{xx})$$

Read the block straight off. Nothing is computed.

### Transform 2 — condition (observe $y = y^\ast$)

$$p(x \mid y^\ast) = \mathcal{N}(\mu_{x|y},\ \Sigma_{x|y})$$

$$\mu_{x|y} = \mu_x + \Sigma_{xy}\Sigma_{yy}^{-1}\,(y^\ast - \mu_y)$$

$$\Sigma_{x|y} = \Sigma_{xx} - \Sigma_{xy}\Sigma_{yy}^{-1}\Sigma_{yx}$$

### What to do with it

This **is** the Kalman update, already. Rename three things in N2.1:

| here | there |
|---|---|
| $\Sigma_{xy}\Sigma_{yy}^{-1}$ | the gain $K$ |
| $y^\ast - \mu_y$ | the innovation |
| $\Sigma_{yy}$ | the innovation covariance $S$ |

Two facts to carry forward:

- The conditional covariance **does not depend on $y^\ast$**. How much a measurement helps you is fixed before you take it — that is the whole of observability analysis.
- The update only shrinks $\Sigma_{xx}$ where $\Sigma_{xy} \neq 0$. A state with no cross-covariance to the measurement is untouched by it.

### Practical issues

- $\Sigma_{yy}$ must be invertible; a duplicated or perfectly-correlated measurement row makes it singular, which is the usual cause of a filter blowing up on a new sensor.
- $\Sigma_{x|y} = \Sigma_{xx} - (\cdot)$ is a subtraction, so finite precision can push it indefinite — this is exactly why N2.1 uses Joseph form.
- Marginalising is free here and costly in information form; conditioning is the reverse. That trade is N1.4.

---

## N1.3 — Bayes filter recursion

**Goal:** given the belief over the state after the previous step, plus one new
control input and one new measurement, output the belief over the state now.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $x_k$ | $\mathbb{R}^n$ | state at step $k$ |
| $u_k$ | $\mathbb{R}^p$ | control / input applied over step $k$ |
| $z_k$ | $\mathbb{R}^m$ | measurement at step $k$ |
| $z_{1:k}$ | — | all measurements up to and including $k$ |
| $p(x_k \mid x_{k-1}, u_k)$ | — | **motion model**: where the input takes you |
| $p(z_k \mid x_k)$ | — | **measurement model**: what the sensor would read |
| $\bar{p}(x_k)$ | — | belief after predict, before update |
| $\eta$ | scalar | normaliser that makes the result integrate to 1 |

### Transform

**Predict** — push the old belief through the motion model:

$$\bar{p}(x_k) = \int p(x_k \mid x_{k-1}, u_k)\; p(x_{k-1} \mid z_{1:k-1})\; dx_{k-1}$$

**Update** — reweight by how well each state explains the measurement:

$$p(x_k \mid z_{1:k}) = \eta\; p(z_k \mid x_k)\; \bar{p}(x_k)$$

```mermaid
flowchart LR
  B["belief at k-1"] --> P["predict<br/>motion model, u_k"]
  P --> Bbar["pbar(x_k)<br/>wider"]
  Bbar --> U["update<br/>measurement model, z_k"]
  U --> B2["belief at k<br/>narrower"]
  B2 -.->|"k := k+1"| B
```

Predict always spreads the belief. Update always concentrates it. A filter is
those two fighting each other forever.

### What to do with it

Every estimator in this plan is this recursion with a different choice of *how
to represent the belief*:

| Representation | Models | Gives you |
|---|---|---|
| Gaussian, linear models | exact | linear KF (N2) |
| Gaussian, models linearised | approximate | EKF (N4.1) |
| Gaussian on a manifold | approximate | error-state EKF (N4.2) |
| Weighted samples | arbitrary | particle filter *(cut)* |

So you never memorise a filter. You pick the representation and the two
integrals collapse into algebra.

### The two assumptions

1. **Markov state** — $x_k$ summarises the whole past: $p(x_k \mid x_{k-1}, u_k)$ needs nothing older.
2. **Conditional independence** — given $x_k$, the measurement $z_k$ depends on nothing else.

### Practical issues

- Both assumptions fail for a slowly-drifting IMU bias: today's error is correlated with yesterday's, so the filter double-counts and becomes over-confident.
- The fix is always the same move — **put the offending quantity in the state** so the Markov property is restored. That is why N5.1's state carries biases.
- A measurement that was already used to form $u_k$ cannot be used again as $z_k$; reusing it breaks assumption 2 and shrinks the covariance for free.

---

## N1.4 — Covariance form vs information form

**Goal:** given a Gaussian written as mean and covariance, output the same
Gaussian written as information vector and information matrix — and know which
operations are cheap in which form.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $\mu$ | $\mathbb{R}^n$ | mean (covariance form) |
| $\Sigma$ | $n \times n$ | covariance (covariance form) |
| $\Lambda$ | $n \times n$ | **information matrix** |
| $\eta$ | $\mathbb{R}^n$ | **information vector** |

(Note: $\eta$ here is not the normaliser of N1.3. Different block, different
meaning — this is the one clash in standard notation, and it is worth writing
"info vector" beside it the first few times.)

### Transform

Forward and back:

$$\Lambda = \Sigma^{-1}, \qquad \eta = \Lambda\mu$$

$$\Sigma = \Lambda^{-1}, \qquad \mu = \Lambda^{-1}\eta$$

**Fusing two independent estimates of the same $x$** — the reason the form exists:

$$\Lambda = \Lambda_1 + \Lambda_2, \qquad \eta = \eta_1 + \eta_2$$

Addition. Compare the same fusion in covariance form, which needs the full
conditioning formula from N1.2.

**Marginalising out a block $y$** — the cost moves here instead
($a$ = keep, $b$ = remove):

$$\Lambda_{\text{marg}} = \Lambda_{aa} - \Lambda_{ab}\Lambda_{bb}^{-1}\Lambda_{ba}$$

The same Schur complement that appeared as the *conditional* covariance in
N1.2, now doing the *opposite* job. The two forms swap which operation is free:

| Operation | Covariance form | Information form |
|---|---|---|
| marginalise (drop a state) | read off a block — free | Schur complement — costly |
| condition (add a measurement) | gain formula — costly | add — free |
| recover the mean | already have it | solve $\Lambda\mu = \eta$ |

### What to do with it

- **"No information" is representable.** $\Lambda = 0$ is a legal starting state for a quantity you know nothing about; $\Sigma = \infty$ is not. This is how a smoother initialises a new landmark or a new keyframe.
- **$\Lambda$ is sparse, $\Sigma$ is dense.** $\Lambda_{ij} \neq 0$ only when states $i$ and $j$ appear in a shared measurement. That sparsity pattern, drawn as a graph, *is* the factor graph of N8.4 — so this block is the bridge between filtering and smoothing.
- **Marginalisation destroys sparsity.** Removing $y$ fills in edges between everything $y$ touched. That fill-in is the cost of a fixed-lag window (N8.1) and the reason a filter is a smoother that has thrown information away.

### Practical issues

- $\Lambda$ stays symmetric PSD in theory; enforce the symmetry explicitly, because $\tfrac12(\Lambda + \Lambda^\top)$ costs nothing and prevents slow divergence.
- Never form $\Lambda^{-1}$ to get the mean — Cholesky-solve $\Lambda\mu = \eta$ instead; it is faster and far better conditioned.
- A near-singular $\Lambda$ is not a numerical nuisance, it is the filter telling you a direction is unobservable (N2.3). Read it, don't regularise it away.

---

## N1 on a drone — where every symbol above actually sits

The **state** is the smallest set of physical quantities you must know *now* to
predict where the drone goes next: position, velocity, attitude, gyro bias and
accel bias. It is not a snapshot of sensor readings — readings come and go, the
state persists. The IMU is an **input** that pushes the state forward; GPS, baro
and camera are **measurements** that pull it back. That tug-of-war, with the
uncertainty growing on every push and shrinking on every pull, is the whole of
navigation, and every symbol in N1.2 and N1.3 is a label on one arrow of it.

```
                        ┌────────────────────────────────────────┐
                        │                                        │
                        ▼                                        │
            ┌─────────────────────────────┐                      │
            │  STATE ESTIMATE       μ_x   │                      │
            │                             │                      │
            │    position                 │                      │
            │    velocity                 │                      │
            │    attitude                 │                      │
            │    gyro bias                │                      │
            │    accel bias               │                      │
            │                             │                      │
            │  UNCERTAINTY        Σ_xx    │                      │
            │    variance of each         │                      │
            │    + their correlations     │                      │
            └──────────────┬──────────────┘                      │
                           │                                     │
   ┌──────────────┐        │                                     │
   │     IMU      │  u_k   │                                     │
   │ angular rate ├───────►│                                     │
   │ specific     │        │                                     │
   │   force      │        ▼                                     │
   └──────────────┘ ┌─────────────────────────────┐              │
                    │  PREDICT                    │              │
                    │                             │              │
                    │  in    μ_x, Σ_xx, u_k       │              │
                    │  does  motion model         │              │
                    │          p(x_k | x_k-1,u_k) │              │
                    │  out   p̄(x_k)               │              │
                    │          μ_x moved          │              │
                    │          Σ_xx inflated      │              │
                    └──────────────┬──────────────┘              │
                                   │                             │
   ┌──────────────┐                │                             │
   │     GPS      │                │                             │
   │ position fix │                │                             │
   │              │                │                             │
   │     BARO     │       z_k      │                             │
   │ pressure     ├───────────────►│                             │
   │   altitude   │                │                             │
   │              │                │                             │
   │    CAMERA    │                │                             │
   │ feature      │                ▼                             │
   │   bearings   │  ┌──────────────────────────────┐            │
   └──────────────┘  │  UPDATE                      │            │
                     │                              │            │
                     │  predicted reading    μ_y    │            │
                     │    from p(z_k | x_k)         │            │
                     │                              │            │
                     │  innovation      z_k − μ_y   │            │
                     │  innov. cov        S = Σ_yy  │            │
                     │  cross-cov           Σ_xy    │            │
                     │                              │            │
                     │  gain        K = Σ_xy S⁻¹    │            │
                     │                              │            │
                     │  out   μ_x + K(z_k − μ_y)    │            │
                     │        Σ_xx − K Σ_yx         │            │
                     └──────────────┬───────────────┘            │
                                    │                            │
                                    ├────────────────────────────┘
                                    │
                                    ▼
                      ┌─────────────────────────────┐
                      │  CONTROLLER / GUIDANCE      │
                      │                             │
                      │  in    μ_x                  │
                      │          position           │
                      │          velocity           │
                      │          attitude           │
                      └─────────────────────────────┘
```

Three things the diagram makes visible that the formulas do not:

- **$K$ is a ratio, not a tuning knob.** $\Sigma_{xy}S^{-1}$ is *how much the state co-varies with the reading*, divided by *how uncertain the reading is*. Large $K$ means trust the sensor; small $K$ means trust the prediction.
- **$\Sigma_{xy}$ is the gatekeeper.** A state with zero cross-covariance to $z_k$ gets zero correction. Gyro bias is correctable at all only because integrating it tilts attitude, which moves predicted position, which puts a non-zero entry in $\Sigma_{xy}$ against a GPS fix.
- **The `out` row is exactly N1.2's conditioning formula**, once PREDICT has set up $\mu_x$ and $\Sigma_{xx}$.

Notation carried forward: $\Sigma_{xx}$ here is what N2 onward calls $P$ — same
object, Kalman convention. The IMU appears as $u_k$ and never as $z_k$.

**N1.4 does not appear on this diagram.** Nothing in the live loop uses the
information form; it is the fork to the smoother. It is kept in N1 for now but
belongs beside the factor graph in N8.

---

*Next: [N2 — Linear Kalman filter](n2-kalman.md). N2.1 is N1.2's conditioning
formula with the KF names attached, so it should follow with no new ideas.*
