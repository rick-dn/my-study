# A1 — PID: the equation, then the effects

Three parts. **Part 1** is the controller as mathematics — scalars only, nothing
physical. **Part 2** is what the gains do to a response. **Part 3** puts it on an
airframe.

**Part 1 — Theory**

- [A1.1 The loop and the error](#a11--the-loop-and-the-error)
- [A1.2 The P term](#a12--the-p-term)
- [A1.3 The I term](#a13--the-i-term)
- [A1.4 The D term](#a14--the-d-term)
- [A1.5 The sum, and the discrete form](#a15--the-sum-and-the-discrete-form)

**Part 2 — Effects**

- [A1.6 What each gain does](#a16--what-each-gain-does)
- [A1.7 The three fixes](#a17--the-three-fixes)
- [A1.8 Feedforward](#a18--feedforward)

**Part 3 — On an airframe**

- [A1.9 The same loop, flown](#a19--the-same-loop-flown)

---

# Part 1 — Theory

## A1.1 — The loop and the error

**Goal:** given a setpoint and a measurement, output a scalar command that drives
the measurement toward the setpoint.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $r(t)$ | $\mathbb{R}$ | setpoint |
| $y(t)$ | $\mathbb{R}$ | measured output |
| $e(t)$ | $\mathbb{R}$ | error |
| $u(t)$ | $\mathbb{R}$ | control signal |
| $d(t)$ | $\mathbb{R}$ | disturbance entering the plant |
| $P$ | operator | the plant, mapping $u \mapsto y$ |

### Transform

$$e(t) = r(t) - y(t)$$

Convention, fixed once: **setpoint minus measurement**. A positive error therefore
calls for a positive $u$. Reverse it and every gain below changes sign.

The loop is closed because $u$ acts on $P$, which changes $y$, which changes $e$:

```
  r ──→(+)──→ e ──→ [ C ] ──→ u ──→ [ P ] ──→ y ──┐
        ↑ −                           ↑           │
        │                             d           │
        └─────────────────────────────────────────┘
```

### What to do with it

The controller $C$ is a map $e \mapsto u$. There are three independent linear
operations available on a scalar signal — scale it, integrate it, differentiate it.
PID applies all three and sums the results. Nothing else is added.

---

## A1.2 — The P term

**Goal:** given the error at the present instant, output a term proportional to it.

$$u_P(t) = K_p\, e(t)$$

| Symbol | Type | Meaning |
|---|---|---|
| $K_p$ | $\mathbb{R}^+$ | proportional gain |

The term is instantaneous and memoryless: it depends on $e(t)$ and on nothing else.

### The limitation that forces the next term

$u_P$ is zero whenever $e$ is zero. So if the plant requires a non-zero $u$ to
hold $y$ at $r$ — which is the general case, since $P$ has its own standing load —
then $e = 0$ cannot be an equilibrium. The loop instead settles where $K_p e$ equals
the required output:

$$e_{ss} = \frac{u_{req}}{K_p}$$

a permanent **steady-state error**. Raising $K_p$ shrinks $e_{ss}$ hyperbolically but
never reaches zero, and A1.6 gives the cost of raising it.

Removing $e_{ss}$ requires a term that is non-zero at zero error. A memoryless
function of $e$ cannot be that, so the term must carry state.

---

## A1.3 — The I term

**Goal:** given the error's history, output a term that keeps changing while any
error persists.

$$u_I(t) = K_i \int_0^t e(\tau)\, d\tau$$

| Symbol | Type | Meaning |
|---|---|---|
| $K_i$ | $\mathbb{R}^+$ | integral gain |
| $\int e\,d\tau$ | $\mathbb{R}$ | accumulated error — the controller's state |

This is the term A1.2 demanded. The integral grows whenever $e \neq 0$, so the only
possible equilibrium is $e = 0$; and at that point the integral **stops growing but
retains its value**, holding a non-zero output indefinitely. The standing load
$u_{req}$ is supplied by $u_I$, and $u_P$ is left to act on deviations alone.

Stated generally: the integrator absorbs any constant the controller's model of the
plant did not account for.

### The limitation that forces the next term

The integral ceases growing only once $e$ has reached zero, so it is still at its
maximum rate of accumulation at the moment of arrival. The response overshoots, and
the accumulated value must then be unwound by error of the opposite sign. Integral
action is therefore intrinsically slower and more oscillatory — a property of the
operator, not of the tuning.

Suppressing the overshoot requires a term that responds *before* $e$ reaches zero —
that is, a term responding to the error's trend rather than its value or its history.

---

## A1.4 — The D term

**Goal:** given the error's rate of change, output a term opposing fast approach.

$$u_D(t) = K_d\, \frac{de(t)}{dt}$$

| Symbol | Type | Meaning |
|---|---|---|
| $K_d$ | $\mathbb{R}^+$ | derivative gain |
| $de/dt$, written $\dot{e}$ | $\mathbb{R}$ | error rate |
| $\dot{y}$ | $\mathbb{R}$ | rate of change of the measured output |

An overdot denotes the time derivative throughout.

While $e$ is shrinking, $de/dt < 0$, so $u_D < 0$ — the term subtracts from the
command while the error is still positive. It opposes motion rather than
displacement, which is the definition of damping.

With $r$ constant, $\dot{e} = -\dot{y}$: the term is proportional to the negative
rate of change of the output. D feeds back the output's velocity.

### The limitation that forces A1.7

Differentiation has unbounded gain with frequency. Any broadband noise on $y$ is
amplified in proportion to its frequency, so the highest-frequency content of the
measurement — ordinarily the smallest part of the signal — dominates $u_D$. A
realisable D term is therefore never the bare derivative; it is always
band-limited.

---

## A1.5 — The sum, and the discrete form

**Goal:** given a sampled error sequence, output a command at each sample.

The three terms, summed:

$$u(t) = K_p\,e(t) + K_i \int_0^t e(\tau)\,d\tau + K_d\,\frac{de(t)}{dt}$$

Sampled at fixed period, with the integral replaced by a running sum and the
derivative by a backward difference:

| Symbol | Type | Meaning |
|---|---|---|
| $k$ | $\mathbb{N}$ | sample index |
| $\Delta t$ | $\mathbb{R}^+$ | sampling period |
| $I_k$ | $\mathbb{R}$ | integrator state, carried across samples |

```math
\begin{aligned}
e_k &= r_k - y_k \\
I_k &= I_{k-1} + e_k\,\Delta t \\
D_k &= \frac{e_k - e_{k-1}}{\Delta t} \\
u_k &= K_p e_k + K_i I_k + K_d D_k
\end{aligned}
```

Four lines, and they are the whole controller.

Three structural consequences, each of which A1.7 returns to:

- $I_k$ and $e_{k-1}$ are **state**. They persist across samples, and therefore across any event that does not explicitly clear them.
- $\Delta t$ enters the I and D lines, so a varying sample period varies the effective $K_i$ and $K_d$.
- A step in $r_k$ enters $D_k$ divided by $\Delta t$, producing an impulse of magnitude $\Delta r/\Delta t$.

---

# Part 2 — Effects

## A1.6 — What each gain does

| Raise this | Rise time | Overshoot | Settling time | Steady-state error | Stability margin | Noise in $u$ |
|---|---|---|---|---|---|---|
| $K_p$ | faster | **worse** | small change | smaller, never zero | **worse** | worse |
| $K_i$ | slightly faster | **worse** | **longer** | **eliminated** | **worse** | small |
| $K_d$ | slightly slower | better | shorter | no effect | better, then worse | **much worse** |

Three facts to state cold:

1. **Only I removes steady-state error.** P reduces it; D does not affect it.
2. **Only D adds damping.** P and I both consume phase margin; D returns some — until its noise amplification forces you to stop.
3. **No gain is free.** All three degrade stability at sufficient magnitude.

### Why not simply a large $K_p$?

Because the loop contains delay — sensing, filtering, actuator response, plant
inertia. A correction computed from $e(t)$ arrives at the plant later, by which
time $e$ may have changed sign, so the correction reinforces the error instead of
reducing it. At the frequency where the loop's total delay equals half a period,
feedback becomes positive, and sufficient $K_p$ makes that frequency unstable. A2
quantifies this as phase margin.

---

## A1.7 — The three fixes

Each patches a specific line of A1.5.

### 1. Integral windup — patches the $I_k$ line

$u$ is bounded in any real actuator. While $u$ is saturated, $y$ no longer responds
to it, so $e$ stays large and $I_k$ continues to accumulate against a constraint it
cannot affect. On leaving saturation the integrator holds a large value that only
opposite-sign error can unwind, producing a long overshoot.

| Fix | Rule | Cost |
|---|---|---|
| Clamping | bound $I_k$ to $[-I_{max}, I_{max}]$ | $I_{max}$ is arbitrary |
| Conditional integration | skip the $I_k$ update while $u$ is saturated | simple; most common |
| Back-calculation | $I_k \mathrel{+}= \frac{1}{T_t}(u_{sat} - u)\,\Delta t$ | smooth; one extra constant |

### 2. Derivative kick — patches the $D_k$ line

From A1.5, a step in $r$ produces an impulse $\Delta r / \Delta t$ in $D_k$, though
no error has in fact developed. Since $\dot{e} = -\dot{y}$ for constant $r$,
differentiating the measurement instead loses nothing and removes the impulse:

$$D_k = -\frac{y_k - y_{k-1}}{\Delta t}$$

### 3. Noise amplification — also patches the $D_k$ line

From A1.4, the difference operator scales noise by $1/\Delta t$. Band-limit it with
a first-order low-pass:

```math
\begin{aligned}
\alpha &= \frac{\Delta t}{\Delta t + \tau}, \qquad \tau = \frac{1}{2\pi f_c} \\
D_k^{filt} &= D_{k-1}^{filt} + \alpha\,\bigl(D_k - D_{k-1}^{filt}\bigr)
\end{aligned}
```

| Symbol | Meaning |
|---|---|
| $f_c$ | cutoff frequency |
| $\tau$ | filter time constant |
| $\alpha$ | per-sample smoothing factor |

The trade is direct: **lowering $f_c$ removes noise and adds phase lag**, and phase
lag is precisely what A1.6 identified as destabilising. Noise rejection is bought
with stability margin.

---

## A1.8 — Feedforward

**Goal:** given the setpoint alone, output most of the command before any error exists.

$$u = \underbrace{K_{ff}\,r}_{\text{feedforward}} + \underbrace{K_p e + K_i I + K_d \dot{e}}_{\text{feedback}}$$

All three PID terms are functions of $e$, so all three require an error before
acting — PID is reactive by construction. Where the command's required output is
known in advance, supplying it directly means the feedback path sees only the
residual.

> **Feedforward handles what is predictable. Feedback handles what is not.**

Smaller residual errors permit smaller gains, which costs less stability margin and
injects less noise.

---

# Part 3 — On an airframe

## A1.9 — The same loop, flown

Altitude hold, 1.5 kg quadrotor, 400 Hz loop. The scalars of Part 1 become physical
quantities; nothing about the mathematics changes.

| Part 1 | Here | Units |
|---|---|---|
| $r$ | commanded height above takeoff | m |
| $y$ | estimated height | m |
| $\dot{y}$ | climb rate | m/s |
| $e$ | height shortfall | m |
| $u$ | collective thrust demand | N |
| $d$ | gust, payload, battery sag | N |
| $K_p$ | thrust per unit height error | N/m |
| $K_i$ | thrust per unit accumulated error | N/(m·s) |
| $K_d$ | thrust per unit climb rate | N·s/m |
| $\dot{e} = -\dot{y}$ | negative climb rate | m/s |

Units are forced by the equation: $u$ in N over $e$ in m makes $K_p$ N/m and nothing
else. If you cannot state a gain's units you do not know what it is.

In the diagram below, a hat denotes an estimate: $\hat{y}$ is the EKF's height
estimate, which is the $y$ the controller actually sees — the true height $z$ is
never available to it.

**A1.2 made concrete.** Hovering requires $mg \approx 14.7$ N. With $K_p$ alone at
20 N/m, equilibrium needs $K_p e = 14.7$, so $e_{ss} = 0.74$ m — it holds station
permanently 0.74 m low. **A1.3 made concrete:** the integrator accumulates until
$u_I$ supplies that 14.7 N by itself, after which $e \to 0$ and the integrator holds
weight compensation indefinitely. **A1.4 made concrete:** $\dot{e} = -\dot{y}$ is
minus the climb rate, so D on an altitude loop is vertical-velocity feedback — which
is why a loop with a velocity estimate already available needs little D.

```
 ┌──────────────────┐
 │ PILOT / MISSION  │   r = 10.0 m
 └────────┬─────────┘
          │ r [m]
          ▼
       ( + )◄───────────────────────────────────────────────┐
          │                                                 │
          │ e = r − y = 0.8 m                                │ y [m]
          ▼                                                 │
 ┌───────────────────────────────────────────────┐          │
 │ PID CONTROLLER              Δt = 2.5 ms        │          │
 │                                                │          │
 │  P : Kp·e      Kp = 20 N/m                     │          │
 │      20 × 0.8   = +16.0 N   acts on error now  │          │
 │                                                │          │
 │  I : Ki·I      Ki = 4 N/(m·s)                  │          │
 │      holds      = +14.7 N   = mg, learned      │          │
 │                                                │          │
 │  D : Kd·(−ẏ)   Kd = 6 N·s/m,  f_c = 30 Hz      │          │
 │      ẏ = +1.2 m/s                              │          │
 │      6 × (−1.2) =  −7.2 N   damps the approach │          │
 │                                                │          │
 │  FF: m·g        = 14.7 N                       │          │
 └────────────────────┬──────────────────────────┘          │
                      │ u = 23.5 N                           │
                      ▼                                      │
 ┌───────────────────────────────────────────────┐           │
 │ MIXER / ALLOCATION                             │           │
 │ u clamped to [0, 29.4 N]   (2:1 thrust ratio)  │           │
 │ → 4 × PWM, 1000–2000 µs                        │           │
 │ SATURATED? → freeze I       (A1.7 fix 1)       │           │
 └────────────────────┬──────────────────────────┘           │
                      │ PWM [µs]                              │
                      ▼                                       │
 ┌───────────────────────────────────────────────┐            │
 │ PLANT                                          │            │
 │ ESC + motor + prop    τ ≈ 30 ms spin-up        │            │
 │ airframe              m = 1.5 kg               │            │
 │ m·z̈ = u − mg + d                               │            │
 │ d = gust / payload / sag    [N]                │            │
 └────────────────────┬──────────────────────────┘            │
                      │ true height z [m]                      │
                      ▼                                        │
 ┌───────────────────────────────────────────────┐             │
 │ SENSING + ESTIMATOR                            │             │
 │ baro ±1 cm, 50 Hz                              │             │
 │ EKF fuses baro + IMU + GPS → ŷ, ẏ              │             │
 │ lag ≈ 20 ms   ← the phase A1.6 charges you for │             │
 └────────────────────┬──────────────────────────┘             │
                      │ y = 9.2 m,  ẏ = 1.2 m/s                 │
                      └─────────────────────────────────────────┘
```

Three readings worth having ready:

- **The I box holds 14.7 N at zero error.** That is A1.2's limitation and A1.3's fix, in one number.
- **The 20 ms estimator lag sets the ceiling on $K_p$.** This is the bridge from A1 to A2.
- **The saturation arrow runs backwards into the I box.** The actuator's limit determines what the integrator is permitted to learn, so control and estimation are not separable.

> Gains here are illustrative, chosen so the arithmetic is checkable. They are not a
> real tune, and ArduPilot normalises thrust to 0–1 rather than newtons — the
> conversion lands in A4.
