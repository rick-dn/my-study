# my_cpp

Hands-on C++17 practice, building toward robotics work with ROS, MAVLink and drone autopilots.

## Layout

- `src/basics/`: core language exercises (vectors, pointers, references, const)
- `src/mavlink/`: systems topics (memory, RAII, move semantics, file descriptors, serial/UDP, threads and synchronisation)
- `include/`: shared headers (`SerialPort`)

Each `.cpp` file has its own `main()` and builds into its own program.

## Build

```bash
cmake -S . -B build
cmake --build build                    # everything
cmake --build build --target pointers_1  # one program
./build/pointers_1
```

`src/mavlink/main.cpp` builds as target `main` and outputs `build/mavlink`.
