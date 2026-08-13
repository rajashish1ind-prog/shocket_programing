# 🚀 Real-Time C++ System Resource Monitor

A high-performance, multithreaded system resource monitoring server written in modern **C++17**. It captures system telemetry (CPU usage, per-core metrics, RAM composition, Disk I/O, Network traffic, and Top processes) and broadcasts real-time telemetry over WebSockets to a web-based dashboard.

The server features a zero-dependency **custom HTTP & WebSocket protocol implementation (RFC 6455)** built directly on BSD sockets, capable of pushing updates at sub-second intervals (up to 10 Hz / 100 ms).

---

## ✨ Features

- **⚡ Zero External Library Dependencies**: Native implementation of HTTP static file serving and WebSocket handshake/framing (RFC 6455) using standard C++17 and OS-native socket APIs.
- **📊 Detailed Real-Time Telemetry**:
  - **CPU Monitoring**: Overall CPU utilization percentage, per-core CPU load breakdown, core count, and CPU model identification.
  - **Memory Metrics**: Total RAM, used RAM, free RAM, breakdown of Active/Wired/Compressed memory, and memory utilization percentage.
  - **Disk Performance**: Capacity usage, read/write I/O speed (KB/s), and mount point telemetry.
  - **Network Traffic**: Live RX/TX byte counters and real-time network throughput (KB/s).
  - **System Info & Load**: System uptime, hostname, OS name, and 1m / 5m / 15m load averages.
  - **Process Monitor**: Top CPU and memory consuming processes updated continuously.
- **⚡ High Broadcast Rates**: Configurable telemetry sampling and WebSocket push frequency (default 100 ms / 10 Hz).
- **🖥️ Dynamic Web Dashboard**: Glassmorphism UI built with HTML5, CSS3, and Vanilla JavaScript, featuring live real-time chart visualizations.
- **🍏 Native macOS & Linux System Integration**: Uses macOS system APIs (`sysctl`, `mach`, `host_statistics64`, `IOKit`, `proc_pidinfo`) for fast, low-overhead metric collection.

---

## 📁 Project Architecture

```
.
├── CMakeLists.txt         # CMake build configuration
├── Makefile               # Alternative Makefile build setup
├── build.sh               # One-click build script
├── include/
│   ├── json_builder.hpp   # Lightweight zero-allocation JSON formatter
│   ├── system_metrics.hpp # Telemetry data structures & metric collector interface
│   └── websocket_server.hpp # HTTP static server & WebSocket protocol engine
├── src/
│   ├── main.cpp           # CLI parser, signal handling, and server lifecycle
│   ├── system_metrics.cpp # macOS system metric collection implementations
│   └── websocket_server.cpp # Socket handling, HTTP responder, and WS client manager
└── public/
    ├── index.html         # Web dashboard UI layout
    ├── style.css          # Visual styling, dark mode & layout rules
    └── app.js             # WebSocket client connection & chart render engine
```

---

## 🛠️ Prerequisites & Requirements

- **Operating System**: macOS (Darwin) or Linux
- **Compiler**: C++17 compatible compiler (`clang++` or `g++`)
- **Build System**: CMake (v3.15+) or GNU `make`
- **System Frameworks (macOS)**: `CoreFoundation` and `IOKit` (linked automatically)

---

## ⚙️ Building the Application

### Method 1: Using `build.sh` (Recommended)

Run the included automated build script:

```bash
chmod +x build.sh
./build.sh
```

### Method 2: Manual CMake Build

```bash
mkdir -p build
cd build
cmake ..
make -j$(sysctl -n hw.ncpu 2>/dev/null || echo 4)
```

### Method 3: Using `make` Directives

```bash
make clean
make
```

---

## 🚀 Running the Monitor

Launch the compiled executable from the project root:

```bash
./build/system_monitor --port 8080 --rate 100
```

Or using Makefile `run` target:

```bash
make run
```

Once running, open your web browser and navigate to:
👉 **`http://localhost:8080`**

### Command-Line Arguments

| Flag | Argument | Description | Default |
| :--- | :--- | :--- | :--- |
| `--port` | `<number>` | Port number for HTTP/WebSocket server | `8080` |
| `--rate` | `<ms>` | Metrics broadcast interval in milliseconds | `100` (10 Hz) |
| `--public` | `<path>` | Directory path for static web dashboard files | `./public` |
| `--help` | - | Display help menu and command options | - |

---

## 💡 How It Works

1. **System Telemetry Collector**: Periodically queries native kernel structures (via `mach_host_self()`, `sysctlbyname`, and `proc_listpids`) to calculate differential CPU usage and disk/network transfer rates.
2. **WebSocket & HTTP Engine**:
   - Accepts incoming socket connections on the configured TCP port.
   - Serves static web assets (`index.html`, `style.css`, `app.js`) via standard HTTP/1.1 requests.
   - Upgrades WebSocket upgrade requests using Sec-WebSocket-Key SHA-1 hashing & Base64 encoding.
3. **Broadcaster**: Spawns a dedicated background ticker thread that serializes metrics into JSON via `JsonBuilder` and broadcasts binary/text WS frames to all active client sessions.

---

## 📜 License

This project is licensed under the MIT License.
