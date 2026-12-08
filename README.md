# LINUX Hardware Intelligence

**Live site:** blog.masoko.net

A Linux hardware discovery and monitoring engine written in C — a lightweight combination of **hardware inventory**, **system monitoring** and **diagnostic reporting**.

One command produces a complete hardware inventory and system health report:

```bash
lhi            # full text report
lhi json       # the same report as JSON
```

## Features

- CPU architecture, cores and frequency (current + max)
- RAM and swap usage
- PCI discovery via libpci (with a pure-sysfs fallback) and USB discovery
- GPU model and driver detection (integrated and discrete, via DRM/sysfs + PCI database)
- Disk inventory with SMART health where supported
- Network interface information (state, MAC, speed, driver, wireless)
- Thermal sensor readings
- Kernel and distribution information
- **Hardware change detection** — save a baseline, then diff the machine against it
- Real-time terminal dashboard

## Build

```bash
sudo apt install build-essential cmake libpci-dev smartmontools   # Debian/Ubuntu
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
sudo cmake --install build
```

libpci is optional: without it, PCI enumeration falls back to sysfs (IDs only, no names).

## Usage

```bash
lhi                 # complete inventory + health report (final demonstration)
lhi json            # JSON report
lhi dashboard       # real-time terminal dashboard (Ctrl+C to stop)
lhi cpu             # one section: cpu | memory | gpu | storage | network | thermal | system
lhi baseline        # save hardware baseline (~/.lhi-baseline)
lhi changes         # report hardware added/removed since the baseline
```

## Architecture

```text
CLI ──► System Intelligence Engine ──► CPU / Memory / GPU / Storage / Network collectors
                                            │
                              platform layer: /proc, /sys, libpci, USB sysfs
                                            ▼
                              Unified Data Model ──► Terminal Dashboard / JSON Reports
```

Collectors read only through the platform layer and fill one normalized
structure (`src/model.h`); the dashboard, JSON serializer and change
detection read only that model. See `docs/ARCHITECTURE.md`.

## Layout

```text
src/collectors/   cpu, memory, gpu, storage, network, thermal, system, devices
src/platform/     procfs, sysfs, pci (+ USB)
src/engine/       collector orchestration, JSON serialization, change detection
src/cli/          the lhi command
tests/            CTest unit tests (procfs parsing, change diff)
```

## License

MIT
