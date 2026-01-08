# STM32F746 Graphics Engine

This project showcases high-performance graphics on the **STM32F746 Discovery** board. It features a custom 3D raycasting engine (Wolfenstein-style) and several mini-apps like a virtual abacus (Soroban) and Tic-Tac-Toe.

## What it does
- **3D Raycasting:** A real-time engine optimized for the Cortex-M7 with distance-based fog, a minimap, and multi-touch controls.
- **Hardware Acceleration:** Uses double-buffering in SDRAM and manual LTDC register swaps for smooth, tear-free 272p graphics.
- **Mini-Apps:** Includes a functional Japanese abacus (Soroban) and a BSP-driven Tic-Tac-Toe game.

## The World Map
The engine renders a 24x24 grid based on this layout:
- `0`: Empty Space
- `1`: Standard Wall (Red)
- `2`: Green Wall
- `3`: Blue Wall
- `4`: White Wall
- `5`: Secret/Alternative Wall

```cpp
int worldMap[24][24] = {
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,2,2,2,2,0,0,0,0,3,0,3,0,3,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,3,0,0,0,3,0,0,0,0,0,1},
  {1,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,2,2,0,2,2,0,0,0,0,3,0,3,0,3,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,5,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};
```

## How I work with it
I use a `Makefile` to orchestrate a remote build process on a high-performance server.
- `make push`: Syncs code to the build server.
- `make build`: Compiles the ARM binary remotely.
- `make pull`: Grabs the `.elf` and `.bin` files.
- `make flash`: Burns the firmware locally via **OpenOCD**.

## The Hardware
- **Board:** STM32F746G-Discovery (ARM Cortex-M7 @ 216MHz).
- **Display:** 480x272 TFT LCD.
- **Input:** Capacitive multi-touch (FT5336).
- **Memory:** Utilizes 128Mbit external SDRAM for framebuffers.

## Structure
- `src/main.cpp`: The core 3D engine logic.
- `src/main.bak.soroban`: The abacus implementation.
- `platformio.ini`: STM32Cube framework and board configuration.
