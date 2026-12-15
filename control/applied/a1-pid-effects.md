# A1 — PID: the equation, then the effects

One controller, built one term at a time. Every equation is anchored to a single
concrete loop — **multirotor altitude hold** — so no symbol stays abstract.

- [A1.1 The loop and the error](#a11--the-loop-and-the-error)
- [A1.2 The P term](#a12--the-p-term)
- [A1.3 The I term](#a13--the-i-term)
- [A1.4 The D term](#a14--the-d-term)
- [A1.5 The three together, and what you actually write per tick](#a15--the-three-together-and-what-you-actually-write-per-tick)
- [A1.6 What each gain does — the effects table](#a16--what-each-gain-does--the-effects-table)
- [A1.7 The three fixes they will ask about](#a17--the-three-fixes-they-will-ask-about)
- [A1.8 Feedforward: the term that is not PID](#a18--feedforward-the-term-that-is-not-pid)
- [The same loop on a real airframe](#the-same-loop-on-a-real-airframe)

---

## A1.1 — The loop and the error

**Goal:** given a commanded value and a measured value, output a single actuator
command that drives the second toward the first.

### Variables introduced

| Symbol | Type | Meaning | Altitude hold | Units |
|---|---|---|---|---|
| $r(t)$ | scalar | setpoint, what you asked for | commanded height | m |
| $y(t)$ | scalar | measurement, what the sensor reports | estimated height | m |
| $e(t)$ | scalar | error | height shortfall | m |
| $u(t)$ | scalar | controller output, the actuator command | collective thrust | N |
| $d(t)$ | scalar | disturbance acting on the plant | wind gust, payload | N |
| $P$ | — | the plant: everything between $u$ and $y$ | motors, props, airframe, sensor | — |

Everything below is one quantity, $e$, pushed through three different operations.
That is the whole of PID.

### Transform

$$e(t) = r(t) - y(t)$$

Sign convention, fixed once and never revisited: **error is setpoint minus
measurement**, so a positive error means *too low, add more*. Flip this and every
gain in the file needs a minus sign.

The loop closes because $u$ changes $y$, which changes $e$, which changes $u$:

```
  r ──→(+)──→ e ──→ [ controller ] ──→ u ──→ [ plant ] ──→ y ──┐
        ↑ −                                      ↑             │
        │                                        d             │
        └────────────────────────────────────────────────────── ┘
                              measurement feeds back
```

For altitude hold, concretely: $r = 10$ m, the baro/EKF says $y = 9.2$ m, so
$e = 0.8$ m, and $u$ is the thrust in newtons the controller asks the mixer for.

### What to do with it

The controller is a function $e \mapsto u$. There are only three useful things you
can do to a scalar signal — scale it, integrate it, differentiate it — and PID does
all three and adds the results.

---

## A1.2 — The P term

**Goal:** given the error *now*, output a command proportional to it.

$$u_P(t) = K_p\, e(t)$$

| Symbol | Meaning | Altitude hold | Units |
|---|---|---|---|
| $K_p$ | proportional gain | newtons of thrust per metre of error | N/m |

Read the units off the equation: $u$ is in N and $e$ is in m, so $K_p$ **must** be
N/m. Every gain's unit is forced this way — if you cannot state it, you do not know
what the gain is.

With $K_p = 20$ N/m and $e = 0.8$ m, P asks for 16 N of extra thrust.

### The limitation that forces the next term

As the drone climbs, $e$ shrinks, so $u_P$ shrinks. At $e = 0$, $u_P = 0$.

But the drone needs $mg$ newtons just to hover. A controller that outputs zero at
zero error cannot hold station — it sinks until the error is large enough that
$K_p e$ equals the thrust it was missing. It settles at a **steady-state error**:

$$e_{ss} = \frac{\text{thrust needed to hold}}{K_p}$$

For a 1.5 kg drone, $mg \approx 14.7$ N, so $e_{ss} = 14.7 / 20 \approx 0.74$ m. It
hovers permanently 0.74 m low.

Raising $K_p$ shrinks that offset but never removes it, and A1.6 shows what raising
it costs. Something has to supply the constant 14.7 N on its own.

> **If asked "what's the difference between P and I?"** — P acts on the error that
> is there now and goes to zero when the error does, so it always leaves a standing
> offset. I accumulates past error, so it keeps growing until the offset is gone,
> and holds a non-zero output at zero error. P gets you close; I closes the gap.

---

## A1.3 — The I term

**Goal:** given the *history* of the error, output a command that keeps rising while
any error persists.

$$u_I(t) = K_i \int_0^t e(\tau)\, d\tau$$

| Symbol | Meaning | Altitude hold | Units |
|---|---|---|---|
| $K_i$ | integral gain | newtons per metre-second of accumulated error | N/(m·s) |
| $\int e\,d\tau$ | accumulated error | metre-seconds flown off-target | m·s |

This fixes A1.2 exactly. Sitting 0.74 m low, the integral grows by 0.74 m·s every
second, so $u_I$ climbs until it supplies the full 14.7 N by itself. At that point
$e \to 0$, the integral **stops growing but does not reset**, and it holds that 14.7 N
forever. P is now free to handle only deviations.

That is the real job of I: it learns the constant your model got wrong — hover
thrust, battery sag, a payload you did not tell it about, steady wind.

### The limitation that forces the next term

The integral only stops growing once $e = 0$, which means it is still pushing
upward at the moment you arrive. The drone overshoots, and the integral then has to
be *unwound* by negative error on the other side. I makes the response slower and
more oscillatory, and that is intrinsic, not a tuning mistake.

To stop the overshoot you need a term that reacts **before** the error reaches zero.

---

## A1.4 — The D term

**Goal:** given the *rate of change* of the error, output a command that opposes
fast approach.

$$u_D(t) = K_d\, \frac{de(t)}{dt}$$

| Symbol | Meaning | Altitude hold | Units |
|---|---|---|---|
| $K_d$ | derivative gain | newtons per (metre per second) | N·s/m |
| $de/dt$ | error rate | closing speed on the setpoint | m/s |

Climbing fast toward the target, $e$ is shrinking, so $de/dt$ is negative, so $u_D$
is negative — it pulls thrust off while the error is still positive. It brakes
early. That is damping.

Note what $de/dt$ physically *is* here. With $r$ constant, $\dot{e} = -\dot{y}$,
which is **minus the climb rate in m/s**. The D term on an altitude loop is a
vertical-velocity feedback with a minus sign. This is not a coincidence — it is why
A2 can treat the cascade's inner loop as doing D's job, and why a loop that already
has a velocity measurement rarely needs much D.

### The limitation that forces A1.7

Differentiation amplifies noise. If $y$ carries $\pm1$ cm of baro noise at 50 Hz,
then $\dot{y}$ carries roughly $0.01 / 0.02 = 0.5$ m/s of noise — fifty times worse
relative to signal. Multiply by $K_d$ and you are injecting that straight into the
motors. Every practical D term needs a filter, and A1.7 handles it.

---

## A1.5 — The three together, and what you actually write per tick

**Goal:** given a stream of measurements at a fixed rate, output a command each tick.

Continuous form, all three summed:

$$u(t) = K_p\,e(t) + K_i \int_0^t e(\tau)\,d\tau + K_d\,\frac{de(t)}{dt}$$

Nothing is derived to get the discrete version — the integral becomes a running sum
and the derivative a backward difference:

| Symbol | Meaning | Typical |
|---|---|---|
| $k$ | tick index | — |
| $\Delta t$ | loop period | 0.0025 s at 400 Hz |
| $I_k$ | integrator state, carried between ticks | — |

```math
\begin{aligned}
e_k &= r_k - y_k \\
I_k &= I_{k-1} + e_k\,\Delta t \\
D_k &= \frac{e_k - e_{k-1}}{\Delta t} \\
u_k &= K_p e_k + K_i I_k + K_d D_k
\end{aligned}
```

Four lines. That is the entire controller, and it is what sits inside ArduPilot's
`AC_PID` and PX4's rate controller.

Three things to notice, because each is an interview question:

- $I_k$ is **state**. It survives between ticks, so it survives arming, mode changes and takeoff unless something explicitly clears it. A1.7 and A5 both come back to this.
- $\Delta t$ appears in both the I and D lines, so a jittery or dropped loop changes the effective $K_i$ and $K_d$. This is why real code measures $\Delta t$ rather than assuming it.
- $e_{k-1}$ is also state, and it is why the very first tick after a setpoint jump produces a huge $D_k$ — the kick that A1.7 fixes.

---

## A1.6 — What each gain does — the effects table

This is the table the practical half of the interview lives in.

| Raise this | Rise time | Overshoot | Settling time | Steady-state error | Stability margin | Noise into motors |
|---|---|---|---|---|---|---|
| $K_p$ | faster | **worse** | small change | smaller, never zero | **worse** | worse |
| $K_i$ | slightly faster | **worse** | **longer** | **eliminated** | **worse** | small |
| $K_d$ | slightly slower | better | shorter | no effect | better, then worse | **much worse** |

The three facts to be able to state cold:

1. **Only I removes steady-state error.** P reduces it, D does nothing to it.
2. **Only D adds damping.** P and I both cost you phase margin; D is the one that buys it back — up to the point where its noise amplification forces you to stop.
3. **P and I both destabilise; D destabilises too, eventually.** There is no gain you can raise for free.

### The follow-up: why not just a huge $K_p$?

Because the loop has delay in it — sensor filtering, estimator lag, motor spin-up,
the airframe's own inertia. By the time a large correction reaches the airframe, the
error has already changed sign, so the correction now pushes the wrong way. Raise
$K_p$ far enough and the loop oscillates at the frequency where that round-trip
delay equals half a period. A2 puts a number on this as phase margin; for this
interview, "the loop has lag, so a big enough P always oscillates" is the answer.

---

## A1.7 — The three fixes they will ask about

Each one patches a specific line of A1.5.

### 1. Integral windup — patches the $I_k$ line

The mixer can only deliver so much thrust. Hold a drone on the ground while it tries
to climb, or command a climb steeper than it can fly, and $e$ stays large while $u$
is already clamped. $I_k$ keeps accumulating against a wall.

When the constraint lifts, the integrator is enormous and takes seconds of
*opposite-sign* error to unwind. The drone shoots past the setpoint and stays past it.

Three fixes, in increasing order of quality:

| Fix | Rule | Cost |
|---|---|---|
| Clamping | hold $I_k$ in $[-I_{max}, I_{max}]$ | crude, $I_{max}$ is a guess |
| Conditional integration | skip the $I_k$ update whenever $u$ is saturated | simple, widely used |
| Back-calculation | $I_k \mathrel{+}= \frac{1}{T_t}(u_{sat} - u)\,\Delta t$ | bleeds down smoothly, one more constant |

**The tell:** windup is why `takeoff` and `land` reset the integrator, and why
arming clears it.

### 2. Derivative kick — patches the $D_k$ line

Move the setpoint in a step and $e$ jumps instantly, so $D_k$ spikes to
$\Delta r / \Delta t$ — effectively infinite. The motors get a violent one-tick
command for a stick movement that was not an error at all.

Fix: differentiate the **measurement**, not the error. With $r$ constant the two are
identical up to sign, so you lose nothing:

$$D_k = -\frac{y_k - y_{k-1}}{\Delta t}$$

Now a setpoint step does not touch D. This is standard in both PX4 and ArduPilot,
and knowing it is the single clearest signal that you have written a real loop.

### 3. Noise amplification — also patches the $D_k$ line

From A1.4, D multiplies sensor noise by $1/\Delta t$. Fix is a first-order low-pass
on the derivative:

```math
\begin{aligned}
\alpha &= \frac{\Delta t}{\Delta t + \tau}, \qquad \tau = \frac{1}{2\pi f_c} \\
D_k^{filt} &= D_{k-1}^{filt} + \alpha\,\bigl(D_k - D_{k-1}^{filt}\bigr)
\end{aligned}
```

| Symbol | Meaning | Typical on a rate loop |
|---|---|---|
| $f_c$ | filter cutoff | 20–40 Hz |
| $\tau$ | filter time constant | 4–8 ms |
| $\alpha$ | smoothing factor per tick | 0.1–0.3 |

The trade is direct and is worth saying out loud: **lowering $f_c$ removes noise and
adds phase lag**, and phase lag is exactly what A1.6 said destabilises the loop. You
buy quiet motors with stability margin. That is also why a badly balanced prop forces
a lower cutoff, which forces a lower $K_d$, which leaves you with a worse tune — the
vibration problem becomes a control problem.

---

## A1.8 — Feedforward: the term that is not PID

**Goal:** given the *command* alone, output most of the actuator effort before any
error exists.

$$u = \underbrace{K_{ff}\,r}_{\text{feedforward}} + \underbrace{K_p e + K_i I + K_d \dot{e}}_{\text{feedback}}$$

PID is reactive by construction — all three terms are functions of $e$, so all three
need an error before they do anything. If you already know roughly what output a
command requires, supply it directly.

Altitude hold: feed $mg$ forward and the integrator no longer has to discover hover
thrust from scratch. Rate loop: feed the commanded angular acceleration forward and
the PID only cleans up what the model got wrong.

The clean way to say the split:

> **Feedforward handles what you can predict. Feedback handles what you cannot.**

Smaller errors reach the PID, so the gains can be gentler, so the loop is quieter and
more stable. It is the cheapest performance in the whole file — and it is the honest
answer to "how would you make this loop faster without raising the gains?"

---

## The same loop on a real airframe

Altitude hold on a 1.5 kg quad, 400 Hz loop. Every symbol above pinned to a box, with
its real physical quantity and unit.

```
 ┌───────────────┐
 │  PILOT / MISSION │   r = 10.0 m          commanded height above takeoff
 └───────┬───────┘
         │ r [m]
         ▼
      ( + )◄──────────────────────────────────────────────┐
         │                                                │
         │ e = r − y = 0.8 m        height shortfall       │ y [m]
         ▼                                                │
 ┌──────────────────────────────────────────────┐         │
 │  PID CONTROLLER            Δt = 2.5 ms        │         │
 │                                               │         │
 │   P : u_P = Kp·e        Kp = 20 N/m           │         │
 │        20 × 0.8  = 16.0 N   ← error now       │         │
 │                                               │         │
 │   I : u_I = Ki·I        Ki = 4 N/(m·s)        │         │
 │        holds   = 14.7 N     ← hover thrust,   │         │
 │                               learned, = mg    │         │
 │                                               │         │
 │   D : u_D = Kd·(−ẏ)     Kd = 6 N·s/m          │         │
 │        ẏ = +1.2 m/s climb rate (from EKF)     │         │
 │        6 × (−1.2) = −7.2 N  ← brake early     │         │
 │                               f_c = 30 Hz      │         │
 │   FF: u_ff = m·g        = 14.7 N              │         │
 └───────────────────┬──────────────────────────┘         │
                     │ u = 16.0 + 14.7 − 7.2 = 23.5 N      │
                     ▼                                     │
 ┌──────────────────────────────────────────────┐          │
 │  MIXER / ALLOCATION                           │          │
 │  u clamped to [0, 29.4 N]  (2:1 thrust ratio) │          │
 │  → 4 × PWM, 1000–2000 µs                      │          │
 │  SATURATED?  → freeze I  (anti-windup)        │          │
 └───────────────────┬──────────────────────────┘          │
                     │ PWM [µs]                             │
                     ▼                                      │
 ┌──────────────────────────────────────────────┐           │
 │  PLANT                                        │           │
 │  ESC + motor + prop   τ ≈ 30 ms spin-up       │           │
 │  airframe             m = 1.5 kg              │           │
 │  m·z̈ = u − mg + d                             │           │
 │                                               │           │
 │  d = wind gust / payload / battery sag  [N]   │           │
 └───────────────────┬──────────────────────────┘           │
                     │ true height z [m]                     │
                     ▼                                       │
 ┌──────────────────────────────────────────────┐            │
 │  SENSING + ESTIMATOR                          │            │
 │  baro  ±1 cm noise, 50 Hz                     │            │
 │  EKF fuses baro + IMU + GPS → ŷ, ẏ            │            │
 │  lag ≈ 20 ms  ← this is the phase you pay for │            │
 └───────────────────┬──────────────────────────┘            │
                     │ y = 9.2 m,  ẏ = 1.2 m/s                │
                     └────────────────────────────────────────┘
```

Three readings of the diagram worth having ready:

- **The I box holds 14.7 N at zero error.** Point at it when asked what I does — it is supplying weight compensation that P structurally cannot.
- **The 20 ms estimator lag is the stability limit.** It is why $K_p$ cannot be raised indefinitely, and it is the bridge from this block to A2.
- **The saturation arrow runs backwards into the I box.** Control and estimation are not independent: a mixer limit changes what the integrator is allowed to learn.
