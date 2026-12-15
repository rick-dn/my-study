# A2 — Bandwidth, margins, and the cascade

Why loops are nested, and what each one in a flight controller is allowed to do.
**Part 1** is abstract: scalars, a single loop, no airframe. **Part 2** is the
multirotor stack. **Part 3** flies it.

**Part 1 — Theory**

- [A2.1 Bandwidth: what a loop can follow](#a21--bandwidth-what-a-loop-can-follow)
- [A2.2 Gain margin, phase margin, delay margin](#a22--gain-margin-phase-margin-delay-margin)
- [A2.3 Why loops are nested](#a23--why-loops-are-nested)

**Part 2 — The cascade**

- [A2.4 The stack](#a24--the-stack)
- [A2.5 The rate loop](#a25--the-rate-loop)
- [A2.6 The attitude loop](#a26--the-attitude-loop)
- [A2.7 The velocity and position loops](#a27--the-velocity-and-position-loops)
- [A2.8 Allocation and saturation priority](#a28--allocation-and-saturation-priority)

**Part 3 — On an airframe**

- [A2.9 The whole stack, flown](#a29--the-whole-stack-flown)

---

# Part 1 — Theory

## A2.1 — Bandwidth: what a loop can follow

**Goal:** given a closed loop, output the range of setpoint frequencies it can
track.

### First: what a setpoint's frequency means

A1 treated $r$ as a number. It is not — it is a signal in time, and like any
signal it has **frequency content**: a measure of how rapidly it changes.

The cleanest way to pin that down is to make the setpoint a sinusoid. Command
$r(t) = \sin(\omega t)$, let the loop settle, and watch $y$. Being linear, the loop
returns a sinusoid at the *same* frequency, differing only in two ways:

- **magnitude** — the ratio of output amplitude to input amplitude. Unity means the output matches the command; one half means it only moves half as far as asked.
- **phase** — how far behind the output runs, measured in degrees of the cycle. $0°$ is in step; $90°$ is a quarter-cycle late; $180°$ is exactly backwards, moving down as the command moves up.

Sweep $\omega$ and record both numbers at each frequency, and you have described
the loop's response to **every possible command** — because any real command
decomposes into sinusoids. A step, a ramp, a pilot's stick input, a trajectory:
each is a sum of sinusoids, so each is handled by what you have already measured.

"Setpoint frequency" is therefore **how fast the command itself is changing**:

| Command | Its frequency |
|---|---|
| A waypoint reached every 10 s | 0.1 Hz |
| A pilot rocking the stick twice a second | 2 Hz |
| A vibration coupling into the stick | 20 Hz |

A magnitude and a phase at each frequency is naturally one complex number, which
is why everything below is complex-valued. The notation $j\omega$ marks it as the
frequency-domain response; treat $C(j\omega)$ as "what $C$ does to a sinusoid of
frequency $\omega$" and nothing is lost.

### Variables introduced

| Symbol | Type | Meaning |
|---|---|---|
| $\omega$ | $\mathbb{R}^+$ | frequency of the command, rad/s |
| $\lvert \cdot \rvert$ | $\mathbb{R}^+$ | magnitude: output amplitude ÷ input amplitude |
| $\angle\,\cdot$ | deg | phase: how far the output lags, in degrees |
| $C(j\omega)$ | $\mathbb{C}$ | controller's response at $\omega$ |
| $P(j\omega)$ | $\mathbb{C}$ | plant's response at $\omega$ |
| $L(j\omega)$ | $\mathbb{C}$ | **open-loop** response, $L = CP$: once round the loop, feedback not connected |
| $T(j\omega)$ | $\mathbb{C}$ | **closed-loop** response, setpoint to output, feedback connected |
| $\omega_c$ | $\mathbb{R}^+$ | crossover frequency: where $\lvert L \rvert = 1$ |
| $\omega_B$ | $\mathbb{R}^+$ | closed-loop bandwidth |

The distinction between $L$ and $T$ is the one to be careful with. $L$ is the
signal's journey through the controller and then the plant, measured by cutting
the loop open and injecting a test sinusoid — it is a *design* quantity. $T$ is
what the vehicle actually does with the feedback connected. Margins in A2.2 are
properties of $L$; tracking performance is a property of $T$.

### Transform

$$T(j\omega) = \frac{L(j\omega)}{1 + L(j\omega)}$$

Two regimes, and only two matter:

- **$\lvert L \rvert \gg 1$** — the loop has plenty of authority at this frequency. Then $T \approx 1$: the output follows the setpoint, and any disturbance is suppressed by a factor of $\lvert L \rvert$.
- **$\lvert L \rvert \ll 1$** — the loop has almost no authority here. Then $T \approx L$: the output barely responds, and what little it does is badly lagged.

The transition between them sits at $\omega_c$, where $\lvert L \rvert$ passes
through 1. Hence $\omega_B \approx \omega_c$, and that single frequency is the
loop's entire specification.

### What to do with it

Bandwidth is **how fast the loop can be told to change its mind**. Command it
slower than $\omega_B$ and it tracks; faster and it attenuates the command and
lags it.

Two consequences follow immediately, and both are used later:

- **A step contains all frequencies**, so bandwidth and step response are the same statement made twice. Rise time $\approx 0.35 / f_B$: a 7 Hz loop rises in roughly 50 ms.
- **Disturbances have frequencies too.** A loop rejects a disturbance only inside its own bandwidth, by the factor $\lvert L \rvert$ above. This is why gust rejection belongs to the 25 Hz rate loop and not the 0.5 Hz position loop — the same conclusion A2.3 reaches from the time domain.

This is also why bandwidth, not the gains, is the number to quote when comparing
two controllers: gains are meaningless without the plant they act on, whereas a
bandwidth is a statement about behaviour.

---

## A2.2 — Gain margin, phase margin, delay margin

**Goal:** given an open loop, output how much more gain or lag it tolerates before
instability.

### First: what instability is

Feedback subtracts. A correction computed from a positive error comes back as a
negative contribution, which is what makes the loop stable.

Now suppose that at some frequency the signal is delayed by exactly half a cycle
on its way round — $180°$ of phase, by A2.1's definition. The correction arrives
inverted. The subtraction has become an addition, and the loop is now *amplifying*
its own error rather than removing it.

Whether that runs away depends on magnitude. If the signal returns inverted but
smaller than it left, each pass shrinks it and the loop survives, ringing. If it
returns inverted and **the same size or larger**, each pass preserves or grows it,
and the oscillation sustains itself with no input at all. That is instability, and
written in the notation of A2.1 it is a single condition:

$$L(j\omega) = -1 \qquad\text{i.e.}\qquad \lvert L \rvert = 1 \;\text{ and }\; \angle L = -180°$$

Two quantities must coincide for it to happen — unity magnitude *and* inverted
phase. A margin is simply the distance from that coincidence, and since there are
two quantities, there are two ways to measure it.

### Gain margin — the distance measured in magnitude

Find the frequency where the phase has reached $-180°$ (call it
$\omega_{180}$: the phase condition is met here, so only magnitude protects you).
Ask how much larger $\lvert L \rvert$ could be made before it reaches 1.

$$\text{GM} = \frac{1}{\lvert L(j\omega_{180})\rvert}$$

If $\lvert L \rvert = 0.5$ there, the gain margin is 2: you could double every
gain in the loop before it oscillates. It is conventionally quoted in **decibels**,
$20\log_{10}$ of that ratio, so a factor of 2 is 6 dB.

### Phase margin — the distance measured in phase

Find the frequency where the magnitude has reached 1 — that is $\omega_c$, already
defined in A2.1 (the magnitude condition is met here, so only phase protects you).
Ask how much *further* lag could be added before the phase reaches $-180°$.

$$\text{PM} = 180° + \angle L(j\omega_c)$$

If the phase at crossover is $-130°$, the phase margin is $50°$: the loop
tolerates another $50°$ of lag from anywhere — a filter, a slower sensor, a
sluggish motor — before it becomes unstable.

| Symbol | Type | Meaning |
|---|---|---|
| $\omega_{180}$ | $\mathbb{R}^+$ | frequency where $\angle L = -180°$ |
| GM | dB | factor $\lvert L \rvert$ may be raised at $\omega_{180}$ before instability |
| PM | deg | extra lag tolerable at $\omega_c$ before instability |
| $t_d$ | s | delay margin |

Targets in practice: $\text{PM} = 45°$–$60°$, $\text{GM} \ge 6$ dB. Below $30°$ of
phase margin a loop rings visibly; at $0°$ it oscillates steadily, which is the
definition of the stability limit you reach when tuning by raising P until the
airframe buzzes.

### The one that matters for flight

Of the two, phase margin is the one you will be asked about, because it converts
directly into a quantity you can measure on a real vehicle: tolerable **time
delay**.

The link is that a pure delay of $t_d$ seconds costs $\omega t_d$ radians of phase
at frequency $\omega$ — the same delay is a larger fraction of a cycle the faster
the cycle is. Setting that equal to the available margin at crossover gives the
delay the loop can absorb before its margin is spent:

$$t_d = \frac{\text{PM}\ [\text{rad}]}{\omega_c}$$

This is the formula that makes A1.6's hand-waving quantitative. A loop crossing at
$\omega_c = 10$ rad/s with $50°$ of phase margin tolerates
$0.87 / 10 \approx 87$ ms of delay. Spend 20 ms on estimator lag and 30 ms on motor
spin-up and most of the budget is gone before the controller has done anything.

Two consequences to state cold:

1. **Delay costs phase in proportion to frequency:** a fixed delay $t_d$ costs $\omega t_d$ radians, so it hurts the fast loops and barely touches the slow ones.
2. **Raising a gain raises $\omega_c$, which raises the phase already spent on the same delay.** This is the precise mechanism by which a large $K_p$ destabilises.

---

## A2.3 — Why loops are nested

**Goal:** given one hard control problem, output several easy ones.

A single controller from outermost command to actuator must simultaneously reject
fast disturbances and track slow commands, through a plant spanning both
timescales. Nesting splits it.

Let the inner loop have bandwidth $\omega_{in}$ and the outer $\omega_{out}$. If

$$\omega_{in} \gtrsim 5\,\omega_{out}$$

then across the outer loop's whole working range the inner loop has already
settled, so the outer loop sees it as $T_{in} \approx 1$ — a wire. The outer
controller is then designed against a trivial plant.

| Property | Consequence |
|---|---|
| Timescale separation | each loop is designed independently, against a simple plant |
| Local disturbance rejection | a fast disturbance is killed by the fast loop, never reaching the slow one |
| Saturation is localised | each loop's output is limited in its own units before passing down |
| Partial failure | an outer loop can be dropped and the inner ones still fly |

That last row is the one with operational weight: lose the position estimate and
the attitude and rate loops are untouched, which is exactly what a degraded flight
mode is.

### The cost

Each nesting level adds its own lag, so the outermost loop's bandwidth is a small
fraction of the innermost's. The stack buys robustness and modularity with
response speed at the top.

---

# Part 2 — The cascade

## A2.4 — The stack

Four loops, each converting its error into the **setpoint of the loop inside it**.
Nothing commands an actuator except the innermost.

| Loop | Input setpoint | Output = next setpoint | Typical rate | Typical bandwidth |
|---|---|---|---|---|
| Position | position [m] | velocity [m/s] | 50 Hz | ~0.5 Hz |
| Velocity | velocity [m/s] | acceleration → tilt [deg] | 50 Hz | ~1–2 Hz |
| Attitude | attitude [quaternion] | body rate [rad/s] | 250–400 Hz | ~5–10 Hz |
| Rate | body rate [rad/s] | torque → motor mix | 400–1000 Hz | ~20–30 Hz |

Each bandwidth is roughly $5\times$ the one outside it, which is A2.3's condition
holding at every level. Each loop's **rate** is roughly $10$–$20\times$ its own
bandwidth, which is the sampling rule, not the nesting rule — two different
factors of separation, often conflated.

**Flight mode** names which loop the pilot's stick is talking to. The three worth
knowing: **acro** (also *rate mode*) hands the stick to the rate loop;
**stabilised** (*angle mode*) hands it to the attitude loop, so releasing the
stick levels the vehicle; **position hold** (*loiter*) hands it to the velocity
loop, so releasing the stick stops it. Each mode simply switches off the loops
above its entry point.

> **If asked "what happens between a stick input and a motor spinning?"** — in
> stabilised modes the stick is an *attitude* setpoint, so it enters at the
> attitude loop, which produces a rate setpoint, which the rate PID turns into
> torque demands, which the mixer resolves into four motor commands. In acro the
> stick is a *rate* setpoint and enters one level lower. In position hold it is a
> *velocity* setpoint and enters two levels higher.

---

## A2.5 — The rate loop

**Goal:** given a commanded body angular rate, output the torque demand that
achieves it.

| Symbol | Meaning | Units |
|---|---|---|
| $\boldsymbol{\omega} = (p, q, r)$ | body rates: roll, pitch, yaw | rad/s |
| $\boldsymbol{\omega}_{sp}$ | commanded body rates | rad/s |
| $\boldsymbol{\tau}$ | torque demand about the three body axes | N·m |

Three independent PIDs, one per axis, each exactly the A1.5 controller:

$$\boldsymbol{\tau} = K_p\,\mathbf{e}_\omega + K_i \textstyle\int \mathbf{e}_\omega + K_d\,\dot{\mathbf{e}}_\omega, \qquad \mathbf{e}_\omega = \boldsymbol{\omega}_{sp} - \boldsymbol{\omega}$$

This is the only loop with a full PID, and the reasons are worth having ready:

- **P** — the main term; it is what people mean by "the tune".
- **I** — absorbs standing torque: a shifted **centre of gravity** (CG, the point the vehicle rotates about — off-centre, so every hover needs a constant correcting torque), a bent arm, an unbalanced payload, uneven motor efficiency.
- **D** — damps; and it is the term that eats gyro noise, which is why A1.7's filter lives here and why the **notch filters** of A4 exist. A notch filter removes a narrow band of frequencies rather than everything above a cutoff, which is what you want against propeller vibration: it sits at one frequency set by the motor's RPM, so it can be cut out while leaving the rest of the signal — and its phase — intact.

**Why it is innermost.** It is fed by the gyro — the fastest, lowest-latency,
least-processed sensor on the airframe, with no estimator in the path. Every other
loop's feedback has been through the EKF and carries its lag. The rate loop is
therefore the only one that can be given real bandwidth, and so it is the one that
must absorb gust torque before it becomes an attitude error.

**Why it matters most.** Everything above it assumes $T_{in} \approx 1$. A bad rate
tune invalidates that assumption for all three loops above, so every symptom in a3
is diagnosed at the rate loop first.

---

## A2.6 — The attitude loop

**Goal:** given a commanded attitude, output the body rate that closes toward it.

| Symbol | Meaning |
|---|---|
| $\mathbf{q}$ | current attitude, body from world |
| $\mathbf{q}_{sp}$ | commanded attitude |
| $\mathbf{q}_e$ | attitude error, as a rotation |
| $q_{e,w}$ | scalar part of $\mathbf{q}_e$ |
| $\mathbf{q}_{e,xyz}$ | vector part of $\mathbf{q}_e$ |
| $\boldsymbol{\theta}_e$ | error as an axis-angle vector, rad |

### The error is a rotation, not a subtraction

Attitude is not a quantity you can subtract. Two orientations differ by a
*rotation*: the one that would carry the vehicle from where it is to where it was
asked to be. So the error is formed by composing the setpoint with the inverse of
the current attitude —

$$\mathbf{q}_e = \mathbf{q}_{sp} \otimes \mathbf{q}^{-1}$$

— and $\mathbf{q}_e$ answers the question "which single rotation remains?" It is
identity when the vehicle is where it should be.

A quaternion is not yet a command, though. The rate loop below wants a vector in
rad/s, so the error rotation has to be reduced to an axis and an angle. For a unit
quaternion the vector part carries the axis scaled by $\sin(\theta/2)$, so for the
small errors a stabilised loop actually sees, doubling the vector part recovers the
angle directly:

$$\boldsymbol{\theta}_e = 2\,\mathrm{sign}(q_{e,w})\,\mathbf{q}_{e,xyz}$$

The direction of $\boldsymbol{\theta}_e$ is the axis to rotate about; its magnitude
is how far, in radians. That is exactly the shape of a body-rate command, which is
why the conversion is this cheap — three multiplies, no trigonometry, no matrix.

The $\mathrm{sign}(q_{e,w})$ factor exists because $\mathbf{q}$ and $-\mathbf{q}$
are the same orientation, so every error has two representations: the short way
round and the long way round. Taking the sign of the scalar part selects the
hemisphere containing the short one. Omit it and the vehicle will occasionally
decide that the way to correct a $60°$ heading error is to rotate $300°$ the other
way — a spectacular and entirely avoidable failure.

### The controller

Having reduced the error to a vector, the controller is **proportional only**:

$$\boldsymbol{\omega}_{sp} = K_{p,att}\,\boldsymbol{\theta}_e$$

A single gain, and nothing else. This surprises people who expect symmetry with
the rate loop below, and the three questions it invites are reliable interview
material.

**Why no I term?** Because the plant already contains one. The relationship
between the rate loop's output and this loop's measurement is
$\dot{\boldsymbol{\theta}} = \boldsymbol{\omega}$ — hold a constant rate and the
angle ramps without bound. By A1.2's argument, steady-state error survives only
where the plant needs a standing input to hold a standing output, and an
integrating plant does not: zero rate holds any angle indefinitely. The error
integrates itself away, so there is nothing for an I term to fix. Adding one
anyway stacks a second integrator in series, costing a further $90°$ of phase at
every frequency, and it winds up through any manoeuvre where the rate limit, not
the gain, is what is holding the vehicle back.

**Why no D term?** Because the loop below already is one. The derivative of angle
error is rate error, and the rate loop's proportional term acts on precisely that.
A D term here would be a second, slower, noisier copy of a job already being done
one level down at $400$ Hz with an unfiltered gyro. The cascade's division of
labour makes it redundant.

**Why a quaternion rather than Euler angles?** Three reasons, in increasing order
of seriousness. Euler error is a valid approximation only for small angles.
It decomposes differently depending on the rotation sequence, so roll-pitch-yaw
and yaw-pitch-roll disagree about the same physical error. And it is singular at
$\pm90°$ pitch, where roll and yaw become the same axis and the error is
undefined. The quaternion formulation has none of these: one rotation about one
axis, well-defined out to $180°$, which is what makes large-angle recovery,
aggressive flips and inverted flight representable at all. A controller that can
only describe small errors cannot recover from large ones.

### Reading the gain

$K_{p,att}$ looks like a gain but behaves as a time constant. Since
$\boldsymbol{\omega}_{sp} = K_p\,\boldsymbol{\theta}_e$ and
$\dot{\boldsymbol{\theta}} = \boldsymbol{\omega}$, the closed loop is
$\dot{\boldsymbol{\theta}}_e = -K_p\,\boldsymbol{\theta}_e$: a first-order decay
with time constant $1/K_p$. At $K_p = 6$, attitude error falls to a third of its
value every 170 ms.

That is a useful thing to be able to say, because it converts a tuning parameter
into a statement about behaviour. It also makes the nesting condition checkable by
inspection: a 170 ms attitude response needs a rate loop settling in well under
40 ms, and sits comfortably inside a velocity loop responding over roughly a
second. Each level's time constant should be a factor of several from its
neighbours, and if two of them collide, the loops fight — which is one of the
oscillation signatures in a3.

---

## A2.7 — The velocity and position loops

**Goal:** given a commanded position, output the attitude that flies to it.

| Loop | Error | Output |
|---|---|---|
| Position | $\mathbf{p}_{sp} - \mathbf{p}$ | velocity setpoint |
| Velocity | $\mathbf{v}_{sp} - \mathbf{v}$ | acceleration setpoint |

**Position: P only.** As in A2.6, the plant from velocity to position is an
integrator, so no I is needed, and the output is velocity-limited rather than
gain-limited — the P gain sets how aggressively it converges, the limit sets how
fast it may travel.

**Velocity: PID, and this is where wind is handled.** Steady wind is a constant
force, so holding position against it needs a constant tilt, so this integrator
holds the lean angle that cancels the wind. Fly the same airframe in 8 m/s of wind
and the velocity integrator is doing the work.

The conversion from acceleration to attitude is the join between the translational
and rotational halves of the stack. A multirotor's only lateral force is tilted
thrust, so a horizontal acceleration demand **is** a tilt demand:

$$\theta_{sp} \approx \arctan\!\left(\frac{a_{sp}}{g}\right)$$

A $2\ \text{m/s}^2$ demand is about $11.5°$ of lean. Two things follow.

First, the tilt limit — typically $35°$–$45°$ — is directly an acceleration limit,
and therefore a limit on how aggressively the vehicle can be asked to move.

Second, the vehicle is **underactuated**: it has six degrees of freedom to control
(three positions, three attitudes) but only four independent inputs (one thrust,
three torques). Translation and rotation are consequently not independent — the
only lateral force available is tilted thrust, so the vehicle *cannot* accelerate
sideways without first rotating. Every horizontal move is a rotation followed by a
translation, which is exactly why the attitude loop must be several times faster
than this one: the velocity loop's command is not executed until the attitude loop
has delivered the lean.

---

## A2.8 — Allocation and saturation priority

**Goal:** given a thrust and three torque demands, output four motor commands.

| Symbol | Meaning |
|---|---|
| $T$ | collective thrust demand, N |
| $\tau_\phi, \tau_\theta, \tau_\psi$ | roll, pitch, yaw torque demands, N·m |
| $f_i$ | thrust of motor $i$, N |
| $M$ | allocation (mixer) matrix |

```math
\begin{bmatrix} T \\ \tau_\phi \\ \tau_\theta \\ \tau_\psi \end{bmatrix}
= M \begin{bmatrix} f_1 \\ f_2 \\ f_3 \\ f_4 \end{bmatrix}
```

Four demands, four motors, so $M$ is square and inverts: there is exactly one
motor combination producing any requested thrust and torque, with no freedom left
over. A quadrotor is **exactly actuated** in this sense — contrast a hexarotor,
which has six motors for the same four demands and so has spare solutions to
choose between, which is what lets it keep flying after losing one.

Note that "exactly actuated" here is a statement about the *mixer* having as many
motors as demands. It does not contradict the vehicle being underactuated in
A2.7, which is a statement about the *airframe* having fewer inputs than degrees
of freedom. Four demands, four motors; six degrees of freedom, four inputs.

The mixer's signs come from geometry: roll and pitch from the arm length $l$ —
motors further from the axis give more torque per newton — and yaw from the
propeller drag coefficient and the spin directions, since diagonal pairs turn
opposite ways.

$$\mathbf{f} = M^{-1}\begin{bmatrix} T & \tau_\phi & \tau_\theta & \tau_\psi \end{bmatrix}^\top$$

### Where it stops being linear

Each $f_i$ is bounded: a motor cannot produce negative thrust, and it saturates at
full throttle. When $M^{-1}$ returns an infeasible $\mathbf{f}$, something must be
given up, and the order is not arbitrary:

| Priority | Demand | Why |
|---|---|---|
| 1 | roll, pitch | lose these and the vehicle tips; nothing else matters |
| 2 | collective thrust | altitude may be sacrificed to stay upright |
| 3 | yaw | a heading error is survivable; it is given up first |

**Yaw is sacrificed first** because yaw torque comes from differential *drag*,
which is roughly an order of magnitude weaker than the differential *thrust* that
produces roll and pitch. It is both the least important demand and the most
expensive in motor authority.

This priority is why an aggressively yawing multirotor at high throttle drifts in
heading, and why "it won't hold yaw in fast forward flight" is a saturation
report, not a tuning complaint.

### The feedback into A1.7

Saturation at the mixer must be reported *back up* the cascade so the loops above
freeze their integrators. A loop whose output is being clipped downstream is
accumulating error against a constraint it cannot affect — exactly A1.7's windup,
one level removed.

Two named features implement exactly this. **Airmode** (PX4) keeps the attitude
and rate loops fully authoritative even at zero throttle, by allowing the mixer to
raise some motors above the commanded collective rather than clipping the torque
demand — without it, a vehicle at idle throttle has no authority left to correct
with, and tumbles. **Thrust boost** (ArduPilot) does the counterpart at the top of
the range, raising collective thrust so that roll and pitch demands still fit
inside the motors' remaining headroom. Both are answers to the same question: when
there is not enough authority to go round, what gets scaled back?

---

# Part 3 — On an airframe

## A2.9 — The whole stack, flown

1.5 kg quadrotor holding position in 6 m/s of wind, commanded 3 m east.

Two symbols appear in the plant box that have not been used before. $J$ is the
**inertia matrix**, the rotational equivalent of mass: it says how much torque is
needed per unit of angular acceleration about each axis, and it is larger about
the yaw axis than roll or pitch on most airframes. $\hat{z}$ is the **body's
thrust axis** — the unit vector pointing out of the top of the vehicle — so
$R\,T\,\hat{z}$ is the thrust vector rotated into world coordinates, which is the
formal statement of A2.7's point that lateral force comes only from tilting.

**Trim** is the steady state the vehicle settles into when all commands are
constant: the standing inputs it must hold indefinitely just to stay where it is.

```
 ┌──────────────────────────────────────────────────────────────────┐
 │ POSITION LOOP                             50 Hz,  BW ≈ 0.5 Hz    │
 │   p_sp = 3.0 m east      p̂ = 1.2 m        e = 1.8 m              │
 │   P only,  Kp = 1.0 1/s                                          │
 │   v_sp = 1.8 m/s  →  limited to 2.0 m/s                          │
 └────────────────────────────┬─────────────────────────────────────┘
                              │ v_sp [m/s]
                              ▼
 ┌──────────────────────────────────────────────────────────────────┐
 │ VELOCITY LOOP                             50 Hz,  BW ≈ 1.5 Hz    │
 │   v̂ = 1.1 m/s            e = 0.7 m/s                             │
 │   PID.  I holds the wind lean:  +4.2° steady                     │
 │   a_sp = 2.0 m/s²                                                │
 │   θ_sp = atan(a_sp/g) = 11.5°  (+4.2° wind)  →  15.7°            │
 │   limited to ±35°  ← a tilt limit IS an acceleration limit       │
 └────────────────────────────┬─────────────────────────────────────┘
                              │ q_sp  [attitude]
                              ▼
 ┌──────────────────────────────────────────────────────────────────┐
 │ ATTITUDE LOOP                            400 Hz,  BW ≈ 7 Hz      │
 │   q_e = q_sp ⊗ q⁻¹   →   θ_e = 4.1°  =  0.072 rad                │
 │   P only,  Kp = 6 1/s   (τ = 170 ms)                             │
 │   ω_sp = 6 × 0.072 = 0.43 rad/s  =  25 °/s                       │
 │   limited to 220 °/s                                             │
 └────────────────────────────┬─────────────────────────────────────┘
                              │ ω_sp [rad/s]
                              ▼
 ┌──────────────────────────────────────────────────────────────────┐
 │ RATE LOOP                                400 Hz,  BW ≈ 25 Hz     │
 │   gyro: ω = 0.38 rad/s     e = 0.05 rad/s    ← raw, NO estimator │
 │   full PID.  D filtered at f_c = 30 Hz                           │
 │   I absorbs CG offset:  +0.02 N·m standing                       │
 │   τ_φ = 0.31 N·m                                                 │
 └────────────────────────────┬─────────────────────────────────────┘
                              │ T = 14.9 N,  τ = (0.31, 0.04, 0.01) N·m
                              ▼
 ┌──────────────────────────────────────────────────────────────────┐
 │ MIXER / ALLOCATION                                                │
 │   f = M⁻¹ [T, τ_φ, τ_θ, τ_ψ]ᵀ                                     │
 │   f = (4.9, 3.1, 3.4, 3.5) N      each in [0, 7.4 N]              │
 │   → PWM 1000–2000 µs                                              │
 │   SATURATED? → give up yaw, then thrust, never roll/pitch         │
 │             → freeze upstream integrators        (A1.7)           │
 └────────────────────────────┬─────────────────────────────────────┘
                              │ PWM [µs]
                              ▼
 ┌──────────────────────────────────────────────────────────────────┐
 │ PLANT                      m = 1.5 kg,  l = 0.22 m                │
 │   ESC + motor + prop,  τ ≈ 30 ms                                  │
 │   J·ω̇ = τ − ω × Jω + τ_dist      rotational                      │
 │   m·v̇ = R·T·ẑ − mg·ẑ + F_wind    translational                   │
 │   wind:  6 m/s  →  F ≈ 1.1 N lateral                              │
 └──────┬──────────────────────────────────────┬────────────────────┘
        │ true ω [rad/s]                        │ true p, v
        │                                       ▼
        │                        ┌──────────────────────────────────┐
        │                        │ EKF                              │
        │                        │ IMU + GPS + baro → p̂, v̂, q       │
        │                        │ lag ≈ 20 ms                      │
        │                        └──────┬───────────────────────────┘
        │                               │ p̂, v̂, q
        │  gyro, 0 ms estimator lag     │
        ▼                               ▼
   back to RATE                  back to POSITION / VELOCITY / ATTITUDE
```

### Three readings to have ready

- **Bandwidths go 0.5 → 1.5 → 7 → 25 Hz.** Each is roughly $5\times$ the one outside it, which is A2.3's condition satisfied at every level. Quote this ladder when asked to describe the architecture — it is the architecture.
- **Only the rate loop is fed by a raw sensor.** Every other loop closes through the EKF and pays its 20 ms. By A2.2, 20 ms at the rate loop's $\omega_c \approx 157$ rad/s would cost $180°$ — the rate loop could not exist if it had to wait for the estimator. That is the reason for the whole structure.
- **Two integrators are holding steady values at trim:** the velocity loop's, holding $4.2°$ of lean against the wind, and the rate loop's, holding $0.02$ N·m against the CG offset. Different disturbances, absorbed at different levels — which is A2.3's "local disturbance rejection" made concrete.

> Numbers are illustrative and internally consistent, not a real tune. Bandwidths
> are the right order for a 5" multirotor; gains and parameter names land in a4.
