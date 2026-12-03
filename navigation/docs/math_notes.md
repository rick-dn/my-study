# Math notes

The maths behind the fusion node, one section per idea.

## 1. Barometer → height

Pressure is turned into height with the International Standard Atmosphere
model (valid up to 11 km). It assumes the air cools at a fixed rate as you
climb; with hydrostatics and the gas law that gives

    p = p0 · (1 − L·h / T0)^(g·M / (R·L))

and solved for height:

    h = (T0 / L) · (1 − (p / p0)^(R·L / (g·M)))
      = 44330 · (1 − (p / p0)^(1 / 5.255))

| Symbol | Value             | Meaning                     |
|--------|-------------------|-----------------------------|
| T0     | 288.15 K          | sea-level temperature       |
| L      | 0.0065 K/m        | temperature lapse rate      |
| g      | 9.80665 m/s²      | gravity                     |
| M      | 0.0289644 kg/mol  | molar mass of air           |
| R      | 8.31446 J/(mol·K) | gas constant                |

p0 is the average of the first 50 readings on the ground, taken once before
arming and then fixed, so h is height above takeoff. It is not a moving
average: each reading after that is converted on its own, and the filter
does the smoothing.

## 2. Covariance in a ROS pose message

`PoseWithCovarianceStamped` carries a 6x6 covariance over
(x, y, z, roll, pitch, yaw), stored row by row in 36 doubles:

           x   y   z   r   p   yw
    x   [  0   1   2   3   4   5 ]
    y   [  6   7   8   9  10  11 ]
    z   [ 12  13  14  15  16  17 ]
    r   [ 18  19  20  21  22  23 ]
    p   [ 24  25  26  27  28  29 ]
    yw  [ 30  31  32  33  34  35 ]

The diagonal holds the variances (σ²); off-diagonal entries are correlations.
Index of (row, col) = 6·row + col, so var(z) is index 14.

For the barometer height, covariance[14] = 0.25 m², i.e. σ = 0.5 m.
The other entries stay 0: robot_localization only uses the rows and
columns of the fields enabled in ekf.yaml.

## 3. How the filter uses it

The covariance is the measurement noise R in the Kalman update. For a single
value like z:

    K     = P / (P + R)
    z_new = z_pred + K · (h_baro − z_pred)

P is the filter's own variance on z. Small R (trusted sensor) gives K ≈ 1
and the filter follows the measurement; large R (noisy sensor) gives K ≈ 0
and it mostly ignores it.
