# Real-Time Camera Filter System on Zynq-7000

## Project Overview

This project aims to build a real-time camera filter system for a Zynq-7000-series platform. Four dedicated board switches will control which hardware filter is displayed. A bare-metal C application on the ARM reads the switches and sends the selection to the video-routing hardware.

The target Zynq device has not been selected yet and is listed as **XXX** for now. The exact board, camera interface, and implementation details will be defined later.

## How It Is Intended to Work

The system is designed to process four filter outputs in parallel. The software selects one output without starting or stopping the filters. With all switches off, the original image is selected; if multiple switches are on, the lowest-numbered switch takes priority.

The planned processing flow is:

1. Capture a frame from the camera.
2. Distribute the pixel stream to four concurrent hardware filters and an original-image path.
3. Generate one filtered stream for each filter option.
4. Read the dedicated switches in the ARM application and write the selection to a GPIO output.
5. Route the selected stream to the video output.

Preparing the filter outputs in parallel is intended to make filter selection feel immediate. Actual response time will depend on the final hardware, software, and display pipeline.

The video-routing hardware still needs to handle stream flow control and selection changes correctly.

## Hardware

| Component | Status |
| --- | --- |
| FPGA / SoC | Zynq-7000 series |
| Camera | To be determined |
| Filter selection | Four switches read by bare-metal C on the ARM |
| Display or video output | HDMI |

## Filter Options

The system will provide selectable filters. Their specific effects have not been defined yet:

1. Filter 1 — GrayScale
2. Filter 2 — Blur
3. Filter 3 — Stretch
4. Filter 4 — Contrast

## Project Status

The repository includes an HLS Sobel implementation and a [bare-metal filter-selection application](./sw/README.md). The software selection rule has a host test; the ARM application requires a generated Xilinx BSP and the proposed dual-channel AXI GPIO. The camera, filter fan-out, video router, and display path are not integrated yet.

## Future Work

- Select the exact Zynq-7000 device and development board.
- Choose and integrate a compatible camera and video output.
- Define the filter algorithms.
- Integrate the parallel hardware filters and video router.
- Connect the switches and selection output through AXI GPIO and validate the ARM application on the board.
