# Architecture

## Layers

1. **Platform** (`src/platform/`) — the only code that touches the OS:
   `procfs` (read + `key: value` parsing), `sysfs` (attributes, symlinks,
   directory scans), `pci` (libpci enumeration with names, sysfs fallback,
   USB enumeration from `/sys/bus/usb/devices`).
2. **Collectors** (`src/collectors/`) — one file per subsystem. Each fills
   its slice of the unified model and nothing else. GPU runs after PCI so
   names resolve from the PCI database; everything else is independent.
3. **Engine** (`src/engine/`) — `lhi_collect_all()` orchestration, JSON
   serialization of the model, and hardware change detection
   (inventory keys → baseline file → added/removed diff).
4. **CLI** (`src/cli/`) — text report, JSON output, per-section views,
   the live dashboard, and baseline/changes commands.

## Unified data model

`src/model.h` defines `lhi_report`: system, CPU, memory, arrays of GPUs,
disks, network interfaces, thermal zones, PCI devices and USB devices.
Every output (terminal, JSON, dashboard, diff) is a pure function of this
structure, which keeps collectors testable and outputs consistent.

## Graceful degradation

Systems differ: sensors may be absent, SMART may need privileges, libpci
may not be installed. Collectors record what they could read and mark the
rest `unknown`/`unavailable` instead of failing the whole report — the
engine must produce a useful report on any Linux machine.

## Testing

- CTest unit tests for the procfs parser and the change-detection diff.
- Regression direction: fixture `/proc` and `/sys` snapshots from
  different architectures (x86_64, ARM), integrated vs discrete GPUs,
  and sensor-less systems, replayed against the collectors.
