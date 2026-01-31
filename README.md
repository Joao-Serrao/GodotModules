# Godot Live Screen Capture Modules (Windows)

# 

##### &nbsp;This repository contains two custom native Godot modules for live desktop capture on Windows, created to fill a missing feature in the Godot engine.

##### 

##### &nbsp;Godot does not currently provide a built-in way to capture the desktop in real time for use inside the engine. These modules were written to enable that functionality, with two different approaches focused on performance and latency.

# 

## Modules Overview



##### godotModules/

##### ├── live\_screen\_capture/

##### │   └── CPU-based desktop capture

##### │

##### └── live\_screen\_capture\_spout/

##### &nbsp;   └── GPU-based desktop capture using Spout

# 

1. ### live\_screen\_capture (CPU-based)

# 

##### &nbsp;-Captures the Windows desktop using CPU readback

##### 

##### &nbsp;-Transfers pixel data directly into Godot

##### 

##### &nbsp;-Simple and dependency-free

##### 

##### &nbsp;-Higher latency due to CPU → GPU transfer

##### 

##### &nbsp;-Useful as a baseline or fallback solution

# 

### 2\. live\_screen\_capture\_spout (GPU-based)

# 

##### &nbsp;-Uses Spout for GPU-to-GPU texture sharing

##### 

##### &nbsp;-Significantly lower latency

##### 

##### &nbsp;-Designed to reduce frame delay compared to CPU capture

##### 

##### &nbsp;Better suited for:

##### 

##### &nbsp; \*Real-time compositing

##### 

##### &nbsp; \*Live visuals

##### 

##### &nbsp; \*Interactive or performance-critical use cases

##### 

##### &nbsp;This module exists specifically to address the latency limitations of CPU-based desktop capture.

# 

## Motivation

# 

##### &nbsp;These modules were created because Godot does not natively support live desktop capture on Windows.

##### 

##### &nbsp;The goal was to:

##### 

##### &nbsp; -Capture the desktop in real time

##### 

##### &nbsp; -Make it available directly inside Godot as a texture

##### 

##### &nbsp; -Avoid external screen capture applications

##### 

##### &nbsp; -Reduce latency as much as possible (via Spout)

##### 

##### &nbsp;The Spout-based implementation was added specifically to experiment with and achieve lower delay compared to CPU-based capture.

# 

## Platform Support

# 

##### &nbsp;-Windows only

##### 

##### &nbsp;-Godot native module (requires engine rebuild)

##### 

##### &nbsp;-Spout module requires:

##### 

##### &nbsp; \*Spout SDK

##### 

##### &nbsp; \*Compatible GPU and drivers

# 

## Installation

# 

##### &nbsp;1.Clone or copy the modules into your Godot source tree:

##### 

##### &nbsp;  "godot/modules/"

##### 

##### 

##### &nbsp;2.Place each module in its respective folder:

##### 

##### &nbsp; "godot/modules/live\_screen\_capture/"

##### &nbsp; "godot/modules/live\_screen\_capture\_spout/"

##### 

##### 

##### &nbsp;3.Rebuild Godot from source (Windows):

##### 

##### &nbsp; "scons platform=windows"

##### 

##### 

##### &nbsp;4.The modules will be available once the engine is built.

# 

## Use Cases

# 

##### &nbsp;-Live desktop compositing

##### 

##### &nbsp;-Screen-based visual effects

##### 

##### &nbsp;-Projection mapping

##### 

##### &nbsp;-Streaming tools

##### 

##### &nbsp;-Virtual production

##### 

##### &nbsp;-Performance art \& VJ setups

##### 

##### &nbsp;-Tooling and editor extensions

# 

## Notes \& Limitations

# 

##### &nbsp;-These are engine modules, not GDExtensions

##### 

##### &nbsp;-Requires rebuilding Godot

##### 

##### &nbsp;-Windows-only by design

##### 

##### &nbsp;-CPU version has noticeable latency

##### 

##### &nbsp;-Spout version depends on external GPU-sharing support

# 

## Possible Future Improvements

# 

##### &nbsp;-GDExtension-based implementation

##### 

##### &nbsp;-Cross-platform capture (where possible)

##### 

##### &nbsp;-Multi-monitor support

##### 

##### &nbsp;-Region/window-specific capture

##### 

##### &nbsp;-Dynamic resolution handling

##### 

##### &nbsp;-Better synchronization controls

