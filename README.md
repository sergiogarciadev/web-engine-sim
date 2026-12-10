# Engine Simulator

![Alt text](docs/public/screenshots/screenshot_v01.png?raw=true)

---

## Update (Linux/Web Port Using AI)

This project was forked from @ange-yaghi and ported to Linux and to Web using Emscripten. The port was almost entirely made by AI, use with caution and don't expect support.

## What is this?

This is a real-time internal combustion engine simulation **designed specifically to produce engine audio and simulate engine response characteristics.** It is NOT a scientific tool and cannot be expected to provide accurate figures for the purposes of engineering or engine tuning.

## How do I install it?

This is a code repository and might not look like other software that you're used to downloading and installing (if you're not familiar with programming). To download a ready-to-use version of the application, navigate to the [releases page](https://github.com/sergiogarciadev/web-engine-sim/releases), find the most recent release (ex. `v0.1.5a`), click "Assets" and download the .zip file with a name that starts with `engine-sim-build`. Unzip this file, then run `bin/engine-sim-app.exe`. The simulator should then start normally.

Check out [our Frequently Asked Questions](https://github.com/ange-yaghi/engine-sim/wiki/Frequently-Asked-Questions) if you need more details.

## How do I use it?

The UI is extremely minimalistic and there are only a few controls used to interact with the engine:

| Keyboard       | Joystick   | Action                                                             |
| :------------: | :--------: | :----------------------------------------------------------------: |
| A              | Y          | Toggle ignition                                                    |
| S              | A          | Hold for starter                                                   |
| D              | X          | Enable dyno                                                        |
| H              | B          | Enable RPM hold (see below for instructions)                       |
| G + Scroll     |            | Change hold speed                                                  |
| F              |            | Enter fullscreen mode                                              |
| I              |            | Display dyno stats in the information panel                        |
| Shift          | LT         | Clutch (hold spacebar at the same time to slowly engage/disengage) |
| Up Arrow       | RB         | Up Gear                                                            |
| Down Arrow     | LB         | Down Gear                                                          |
| Z + Scroll     |            | Volume                                                             |
| X + Scroll     |            | Convolution Level                                                  |
| C + Scroll     |            | High frequency gain                                                |
| V + Scroll     |            | Low frequency noise                                                |
| B + Scroll     |            | High frequency noise                                               |
| N + Scroll     |            | Simulation frequency                                               |
| M              |            | Increase view layer                                                |
| ,              |            | Decrease view layer                                                |
| Enter          |            | Reload engine script                                               |
| Escape         |            | Exit the program                                                   |
| Q, W, E, R     | RT         | Change throttle position                                           |
| Space + Scroll |            | Fine throttle adjustment                                           |
| 1, 2, 3, 4, 5  |            | Simulation time warp                                               |
| Tab            |            | Change screen                                                      |
| L              | Start      | Show engine script menu                                            |

### Using the RPM hold

The RPM hold feature will hold the engine at a specific RPM and also measure the engine's horsepower and torque at that RPM. You can enable RPM hold by pressing the `H` key. **You must then enable the dynomometer** (press the `D` key) in order for the RPM hold to take effect. To change the hold speed, hold the `G` key and scroll with the mouse wheel. The RPM hold will be shown on the `DYNO. SPEED` gauge in the lower left of the screen.

## Why is the code so sloppy?

I wrote this to demo in a [YouTube video](https://youtu.be/RKT-sKtR970), not as a real product. If you would like it to become a usable product please reach out to me or join my Discord (link can be found in the description of the aforementioned YouTube video). I use this codebase for my own purposes and so it might change frequently and without warning.

## Why is the code is now even more sloppy?

The port to Linux, WebAssembly and Gamepad support was assisted by AI.

## How do I build it?

All dependencies (`raylib` and `googletest`) are fetched automatically via CMake `FetchContent`, and `piranha` and `simple-2d-constraint-solver` are vendored under `dependencies/` (no git submodules or Boost required).

### Step 2 - Install CMake
Install the latest version of CMake [here](https://cmake.org/) if it's not already installed.

### Step 3 - Install Dependencies
You will need to install the following dependencies and CMake will need to be able to locate them (ie. they need to be listed on your PATH):

    1. SDL2
    2. SDL2_image
    3. Boost (make sure to build the optional dependencies)
    4. Flex and Bison

### Step 4 - Build and Run
From the root directory of the project, run the following commands:

### Linux

Install build tools and X11/OpenGL development headers (Ubuntu/Debian example):

```bash
sudo apt-get install -y cmake ninja-build g++ flex bison \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libgl1-mesa-dev libglu1-mesa-dev
```
Configure, build, and run:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target engine-sim-app
cd build && ./engine-sim-app
```

### Windows

Install **CMake**, **Visual Studio** (C++ desktop workload), and **Flex/Bison** (e.g. `choco install winflexbison3`), then run:

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target engine-sim-app
cd build
cmake ..
cmake --build .
```

### Web (WebAssembly)

Install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) (`emsdk`) and **Flex/Bison**, then run:

```bash
emcmake cmake -B build-wasm -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build-wasm --target engine-sim-app
```
Serve `build-wasm/` with any static HTTP server and open `http://localhost:8080/`:
```bash
python3 -m http.server -d build-wasm 8080
```
