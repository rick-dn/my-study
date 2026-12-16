# N2 — Linear Kalman filter

Three blocks. Nothing here is a new idea: N2.1 is N1.2's conditioning formula
once two models are named, and the other two blocks are what to do with the
knobs those models expose.

- [N2.1 The five equations](#n21--the-five-equations)
- [N2.2 Q and R — what tuning each one does](#n22--q-and-r--what-tuning-each-one-does)
- [N2.3 Observability](#n23--observability)

---

## N2.1 — The five equations

**Goal:** given last step's Gaussian, this step's input, and this step's
measurement, output this step's Gaussian.

### Variables

**Sizes** — fixed once, used throughout:

| Symbol | Meaning |
|---|---|
| $n$ | number of states (length of $x_k$) — 15 on the drone of N1 |
| $m$ | number of numbers in one measurement (length of $z_k$) — 3 for a GPS position fix, 1 for a baro |
| $p$ | number of numbers in the input (length of $u_k$) — 6 for an IMU |
| $\Delta t$ | the time between step $k{-}1$ and step $k$, in seconds |

**What flows through the filter** — three quantities, one per time step:

| Symbol | Type | Meaning |
|---|---|---|
| $x_k$ | $\mathbb{R}^n$ | the true state at step $k$ — position, velocity, attitude, gyro bias, accel bias. Never known, only estimated |
| $u_k$ | $\mathbb{R}^p$ | the input applied over the step — on a drone, the IMU's angular rate and specific force |
| $z_k$ | $\mathbb{R}^m$ | the measurement taken at step $k$ — a GPS position fix, a pressure altitude, a feature bearing |
| $\mathcal{N}(\mu, \Sigma)$ | — | a Gaussian with mean $\mu$ and covariance $\Sigma$ |

**Estimates** — the subscript $k\mid j$ reads "at step $k$, given measurements
through step $j$":

| Symbol | Type | Meaning |
|---|---|---|
| $\hat{x}_{k-1\mid k-1}$ | $\mathbb{R}^n$ | estimate at $k{-}1$, using measurements through $k{-}1$ |
| $\hat{x}_{k\mid k-1}$ | $\mathbb{R}^n$ | **prior** — estimate at $k$, before this step's measurement |
| $\hat{x}_{k\mid k}$ | $\mathbb{R}^n$ | **posterior** — estimate at $k$, after it |
| $P_{k\mid k-1},\; P_{k\mid k}$ | $n\times n$ | the covariances that travel with those two means |

**Models** — the four matrices and two noises that define the filter:

| Symbol | Type | Meaning |
|---|---|---|
| $F_k$ | $n\times n$ | **state transition matrix** — row $i$ says which states contribute to state $i$ one step later, and by how much |
| $B_k$ | $n\times p$ | **input matrix** — row $i$ says how much of each input lands in state $i$ |
| $w_k$ | $\mathbb{R}^n$ | **process noise** — the random part of the motion, one draw per step, unknown and never computed |
| $Q_k$ | $n\times n$ | **process noise covariance** — the covariance of $w_k$; how big that random part is |
| $H_k$ | $m\times n$ | **measurement matrix** — row $j$ says which states combine to produce reading $j$ |
| $v_k$ | $\mathbb{R}^m$ | **measurement noise** — the random error on this reading, one draw per step, unknown and never computed |
| $R_k$ | $m\times m$ | **measurement noise covariance** — the covariance of $v_k$ |
| $I$ | $n\times n$ | identity matrix |

$w_k$ and $v_k$ appear only in the two model statements below, never in the five
equations. You never know their values — that is the point of them. Only their
covariances $Q_k$ and $R_k$ reach the filter.

**Update quantities** — built during the update step, not stored between steps:

| Symbol | Type | Meaning |
|---|---|---|
| $\mu_y$ | $\mathbb{R}^m$ | **predicted reading** — what the sensor should say if the prior estimate were right |
| innovation | $\mathbb{R}^m$ | what the sensor actually said, minus $\mu_y$ — the surprise |
| $S_k$ | $m\times m$ | **innovation covariance** — how surprised you expected to be |
| $K_k$ | $n\times m$ | **Kalman gain** — how much of the innovation to apply to each state |
| $\Sigma_{xy}$ | $n\times m$ | **cross-covariance** between the state and the predicted reading |
| $\Sigma_{yy}$ | $m\times m$ | covariance of the predicted reading; equals $S_k$ |
| $\Sigma_{xx}$ | $n\times n$ | covariance of the state; the same object as $P$. Both names are standard — $\Sigma_{xx}$ when writing a Gaussian, $P$ in filter code |

### What $F_k$ and $B_k$ actually are — a 1-D example

Take the smallest useful state: height and climb rate, with commanded vertical
acceleration as the input. So $n = 2$, $p = 1$:

```math
x_k = \begin{bmatrix} h \\ \dot{h} \end{bmatrix}, \qquad u_k = \ddot{h}
```

In one step of $\Delta t$ seconds, height gains climb-rate times $\Delta t$, and
climb rate is unchanged if nothing is commanded. Written as a matrix, that is
$F_k$. The commanded acceleration adds $\tfrac12 \ddot{h}\Delta t^2$ to height
and $\ddot{h}\Delta t$ to climb rate, which is $B_k$:

```math
F_k = \begin{bmatrix} 1 & \Delta t \\ 0 & 1 \end{bmatrix},
\qquad
B_k = \begin{bmatrix} \tfrac12 \Delta t^{2} \\ \Delta t \end{bmatrix}
```

Read $F_k$ one row at a time, which is how you build one for a real state:
**row 1** says new height = old height + $\Delta t \times$ old climb rate;
**row 2** says new climb rate = old climb rate. The off-diagonal $\Delta t$ in
row 1 is the entire physics in this example — it is what makes velocity feed
position, and in N2.3 it is also the reason a position measurement can correct
velocity at all.

### The two models, stated

These are N1.3's two models with linear-Gaussian bodies:

$$x_k = F_k x_{k-1} + B_k u_k + w_k, \qquad w_k \sim \mathcal{N}(0, Q_k)$$

$$z_k = H_k x_k + v_k, \qquad v_k \sim \mathcal{N}(0, R_k)$$

Read them as sentences. First: *where the state goes* = dynamics + input +
an unknown random kick. Second: *what the sensor reads* = some combination of
states + an unknown random error.

### Transform — the five equations

**Predict** — in: posterior Gaussian at $k{-}1$, and $u_k$. Out: one Gaussian.

$$\hat{x}_{k\mid k-1} = F_k\,\hat{x}_{k-1\mid k-1} + B_k u_k$$

$$P_{k\mid k-1} = F_k\,P_{k-1\mid k-1}\,F_k^\top + Q_k$$

**Update** — in: that Gaussian, and $z_k$. Out: one Gaussian.

$$S_k = H_k\,P_{k\mid k-1}\,H_k^\top + R_k, \qquad K_k = P_{k\mid k-1}\,H_k^\top\,S_k^{-1}$$

$$\hat{x}_{k\mid k} = \hat{x}_{k\mid k-1} + K_k\,(z_k - H_k\,\hat{x}_{k\mid k-1})$$

$$P_{k\mid k} = (I - K_k H_k)\,P_{k\mid k-1}$$

The mean line and the covariance line in each pair are **one belief**, not two
separate results. Neither is usable without the other.

### Why this is not new — the three substitutions

N1.2 gave you the correction rule but assumed the covariance blocks were handed
to you. $H_k$ and $R_k$ are precisely what manufactures them:

| N1.2 block | becomes |
|---|---|
| predicted reading $\mu_y$ | $H_k\,\hat{x}_{k\mid k-1}$ |
| cross-covariance $\Sigma_{xy}$ | $P_{k\mid k-1}\,H_k^\top$ |
| innovation covariance $\Sigma_{yy}$ | $H_k\,P_{k\mid k-1}\,H_k^\top + R_k$ |

Put those three into N1.2's conditioning formula and the two update lines above
come out unchanged. So the only genuinely new content in this block is the
*predict* pair, which reads: move the mean through $F$, squeeze the covariance
through $F$ on both sides, then add what you don't know.

### Joseph form

$P_{k\mid k} = (I - KH)P$ is a subtraction, so rounding can cost $P$ its
symmetry or push it indefinite — and an indefinite $P$ is a dead filter. The
algebraically identical form that cannot do this:

$$P_{k\mid k} = (I - K_k H_k)\,P_{k\mid k-1}\,(I - K_k H_k)^\top + K_k R_k K_k^\top$$

Both terms have the shape $M X M^\top$ — where $M$ and $X$ are just placeholders
for whatever sits in those positions, here $(I - KH)$ with $P$, and $K$ with $R$
— and $M X M^\top$ is symmetric positive semi-definite whenever $X$ is. So the
result stays a legal covariance whatever the arithmetic does. One extra matrix
product. Use it.

### Failure symptom

A filter that runs for minutes and then emits `nan`, or a $P$ with a negative
diagonal entry, is nearly always the short form of equation five meeting a
high-rate sensor. Forcing $\tfrac12(P+P^\top)$ every step hides the symptom;
Joseph form removes the cause.

---

## N2.2 — Q and R — what tuning each one does

**Goal:** given a choice of $Q$ and $R$, output what the filter does
differently. No new symbols.

### The one mechanism

Both knobs reach the filter's behaviour through a single place, the gain:

$$K_k = P_{k\mid k-1}H_k^\top\left(H_k P_{k\mid k-1}H_k^\top + R_k\right)^{-1}$$

$Q$ acts by inflating $P_{k\mid k-1}$ on every predict. $R$ acts directly, in
the denominator. Hence:

| Knob | Direction | Gain | What you see |
|---|---|---|---|
| $Q$ | larger | larger | trusts sensors, tracks fast motion, noisy output |
| $Q$ | smaller | smaller | trusts the model, smooth output, lags real motion |
| $R$ | larger | smaller | ignores that sensor |
| $R$ | smaller | larger | chases that sensor, steps on every reading |

**Only the ratio sets the gain.** Scale $Q$ and $R$ together by ten and the
trajectory is unchanged — but $P$ scales by ten, so the filter's *reported*
confidence becomes a lie. That is why these are two jobs, not one: the ratio
tunes the behaviour, the absolute size makes $P$ honest. N7.2 is where the
second job gets tested.

### What each one actually represents

- $R$ — the sensor's own noise. Read it off the datasheet, or log the sensor at rest and take the variance. Reasonably objective.
- $Q$ — everything the motion model leaves out: unmodelled acceleration, wind, bias drift, linearisation error. Not objective. This is the main tuning surface of a real filter.

Rate dependence. One new symbol: $Q_c$, the **continuous-time process noise
density** ($n\times n$), the rate at which the motion model accumulates
uncertainty *per second*. It is the physical property of the vehicle and does
not depend on how fast you run the filter. $Q_k$ is what the filter actually
uses for one step of $\Delta t$ seconds, and comes from it:

$$Q_k \approx Q_c\,\Delta t$$

So $Q_c$ is the physical quantity and $Q_k$ is derived from it. Change the
filter rate and $Q_k$ must change while $Q_c$ stays put — this is why a filter
retuned from 50 Hz to 200 Hz goes stiff if someone kept $Q_k$ fixed.

### Failure symptom

Log the innovation $z_k - H\hat{x}_{k\mid k-1}$. Sitting on one side of zero for
seconds at a time means the filter is too stiff and $Q$ is too small — it is
refusing to believe a real manoeuvre. Output visibly stepping at each GPS fix
means $R$ is too small for that sensor. Both are read off one plot, which is why
innovation is the first thing you log on any filter.

---

## N2.3 — Observability

**Goal:** given $F$ and $H$, output which directions in the state can never be
corrected by that measurement, however long the filter runs.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $\mathcal{O}$ | $mn\times n$ | **observability matrix** — $H$ stacked with $H$ after one step of dynamics, two steps, and so on |
| $d$ | $\mathbb{R}^n$ | a direction in state space — a combination of states, e.g. "pitch plus a bit of accel bias" |

$F$ is the state transition matrix and $H$ the measurement matrix, both as set
out in N2.1 above; $n$ is the number of states and $m$ the length of one
measurement.

### Transform

Stack the measurement matrix, then the measurement matrix after one step of the
dynamics, and so on $n$ times:

```math
\mathcal{O} =
\begin{bmatrix}
H \\
H F \\
H F^2 \\
\vdots \\
H F^{\,n-1}
\end{bmatrix}
```

$$\text{observable} \iff \operatorname{rank}\mathcal{O} = n$$

### What to do with it

The useful object is not the rank, it is the **null space**. A direction $d$
with $\mathcal{O}d = 0$ is a combination of states the measurement cannot see
now and cannot see at any future step — stacking more rows *is* "wait and look
again", and the stack has run out.

Consequences, most common first:

- The variance along $d$ grows without bound. $P$ never settles, and that is correct behaviour, not a bug.
- The estimate along $d$ stays at whatever you initialised it to, forever.
- Everything else can still be perfectly healthy. Partial observability is the normal condition of a real drone.

This follows straight from N1.2: the update shrinks the covariance only where
$\Sigma_{xy}\neq 0$, and N2.1 just told you $\Sigma_{xy} = PH^\top$. A direction
killed by $H$, and still killed by $HF$, $HF^2$, …, receives exactly zero
correction on every step.

### Three cases on a real drone

| Setup | Unobservable | Why |
|---|---|---|
| Accel + gyro, sitting still | yaw | nothing in a level static state distinguishes heading |
| Baro only | horizontal position | $H$ touches the vertical channel alone |
| Accel + gyro, constant velocity | accel bias vs. pitch | a small tilt and a small bias give an identical specific-force reading |

The third is the one that matters. It is *conditional* unobservability — under
acceleration the two separate again. That is why calibration asks you to move
the vehicle, and the same argument returns in N9.1 for camera–IMU extrinsics.

### Failure symptom

Plot the diagonal of $P$. An entry climbing linearly forever while its
neighbours level off has named its own unobservable direction. The wrong fix is
to add fictitious process noise until the plot flattens: that makes $P$
dishonest without making the state knowable, and N7.2 catches it.

---

## N2 on a drone — where every symbol above actually sits

N1's diagram left two boxes with their contents unexplained. N2 fills them in
and adds nothing outside them: $F$, $B$ and $Q$ live entirely inside PREDICT,
$H$ and $R$ entirely inside UPDATE, and $P$ is the covariance half of the one
Gaussian that circulates. $\mathcal{O}$ is not in the loop at all — it is a
property of $F$ and $H$ that you compute once, off to the side, to find out
which rows of the estimate the loop is quietly failing to maintain.

```
                      ┌─────────────────────────────────┐
                      │  STATE ESTIMATE                 │◄────────┐
                      │                                 │         │
                      │   x̂      position               │         │
                      │          velocity               │         │
                      │          attitude               │         │
                      │          gyro bias              │         │
                      │          accel bias             │         │
                      │                                 │         │
                      │   P      covariance of x̂        │         │
                      └────────────────┬────────────────┘         │
                                       │                          │
                              prior Gaussian                      │
                                       │                          │
                                       ▼                          │
    ┌────────────────┐  ┌─────────────────────────────────┐       │
    │      IMU       │  │  PREDICT                        │       │
    │                │  │                                 │       │
    │  angular rate  │  │  in    prior Gaussian           │       │
    │  specific      ├─►│          and  u_k               │       │
    │    force       │  │                                 │       │
    │                │  │  does  F   move the state       │       │
    │          u_k   │  │        B   inject the input     │       │
    └────────────────┘  │        Q   add what the model   │       │
                        │              leaves out         │       │
                        │                                 │       │
                        │  out   ONE Gaussian             │       │
                        │          mean  F x̂ + B u_k      │       │
                        │          cov   F P Fᵀ + Q       │       │
                        └────────────────┬────────────────┘       │
                                         │                        │
                              predicted Gaussian                  │
                                         │                        │
                                         ▼                        │
    ┌────────────────┐  ┌─────────────────────────────────┐       │
    │  GPS           │  │  UPDATE                         │       │
    │   position fix │  │                                 │       │
    │                │  │  in    predicted Gaussian       │       │
    │  BARO          │  │          and  z_k               │       │
    │   pressure     ├─►│                                 │       │
    │     altitude   │  │  does  H   predict the reading  │       │
    │                │  │        R   this sensor's noise  │       │
    │  CAMERA        │  │        S = H P Hᵀ + R           │       │
    │   feature      │  │        K = P Hᵀ S⁻¹             │       │
    │     bearings   │  │                                 │       │
    │                │  │  out   ONE Gaussian             │       │
    │          z_k   │  │          mean  x̂ + K(z_k − H x̂) │       │
    └────────────────┘  │          cov   Joseph form      │       │
                        └────────────────┬────────────────┘       │
                                         │                        │
                                         ├────────────────────────┘
                                         │   becomes the new
                                         │   STATE ESTIMATE
                                         ▼
                        ┌─────────────────────────────────┐
                        │  CONTROLLER / GUIDANCE          │
                        │                                 │
                        │  in    x̂                        │
                        │          position               │
                        │          velocity               │
                        │          attitude               │
                        └─────────────────────────────────┘


   ─── computed once, off to the side, never inside the loop ───

        ┌──────────────────────────────────────────────────┐
        │  OBSERVABILITY CHECK                             │
        │                                                  │
        │  in    F  from PREDICT                           │
        │        H  from UPDATE                            │
        │                                                  │
        │  does  O = [ H ; H F ; H F² ; … ]                │
        │                                                  │
        │  out   null space of O                           │
        │          → which rows of x̂ are fiction           │
        │          → which entries of P never settle       │
        └──────────────────────────────────────────────────┘
```

Reading it: **$Q$ and $R$ sit on opposite sides of the loop and meet only at
$K$.** $Q$ is the sole way $P$ grows; $R$ is the only thing resisting its
shrinkage. That is all of N2.2 in one sentence, and it is why tuning is a ratio
rather than two independent dials.

One asymmetry worth noticing on the picture: the IMU arrow carries $u_k$ into
PREDICT and is therefore governed by $Q$, while every other sensor carries $z_k$
into UPDATE and is governed by its own $R$. **The IMU has no $R$ in this
architecture.** That is not an oversight — it is an architectural choice, and
N6.5 is where you revisit it.

---

*Next: [N3 — Manifold toolkit](n3-manifolds.md). N2 assumed the state is a
vector that $F$ can multiply. Attitude is not, and N3 fixes exactly that before
any of this runs on a real drone.*
