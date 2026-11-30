<h1 align="center">
  <img width="1536" height="284" alt="libOBD2_logo" src="https://github.com/user-attachments/assets/6f5d57d5-e018-4def-8afb-e8b2d87b05d9" alt="libOBD2"/>

  <a href="CHANGELOG.md">Changelog</a>
</h1>


![GitHub forks](https://img.shields.io/github/forks/AndreiSaldorfean/libOBD2?style=flat)
![GitHub Repo stars](https://img.shields.io/github/stars/AndreiSaldorfean/libOBD2?style=flat)
![GitHub Issues or Pull Requests](https://img.shields.io/github/issues/AndreiSaldorfean/libOBD2?style=flat)
![GitHub License](https://img.shields.io/github/license/AndreiSaldorfean/libOBD2?style=flat)
![GitHub last commit](https://img.shields.io/github/last-commit/AndreiSaldorfean/libOBD2)

> **v0.0.0 — experimental.** API and build flow may change. ISO 9141 on STM32F4 is the main tested path.

## 📌 Description

**libOBD2** is a lightweight library written in **C**, that aims to create an easy to understand and extend library, for the **OBD2** protocol.

It is split into layers:

- **App** — `LibOBD2_Init`, `LibOBD2_RequestService`
- **Datalink** — ISO 9141-2 (primary), KWP2000 (WIP)
- **Ports** — UART and timer hooks for your MCU

---

## 🚀 Features

- ISO 9141-2 datalink (5-baud init, messaging, checksums)
- KWP2000 datalink (partial)
- Pluggable UART / timing interfaces
- Optional FreeRTOS (`SPT_FREERTOS`) and tracing (`SPT_TRACING`)
- On-target Unity unit tests
- ECU simulator for bench testing
- Example firmware for STM32F401 (`examples/stm32f4/`)
- CMake build + JSON config (`build_config.json`)

---

## 📦 Building

**Requirements:** CMake ≥ 3.14, Python 3, Make, `arm-none-eabi-gcc`, OpenOCD (for flash/debug)

```bash
# First time setup
git clone https://github.com/AndreiSaldorfean/libOBD2.git
cd libOBD2
git submodule update --init --recursive

# libopencm3 (needed for tests & example)
cd examples/libs/libopencm3 && make TARGETS=stm32/f4 && cd ../../..
```

**Configure** — edit `build_config.json` (platform, memory, build type, flags) and `Makefile`:

```makefile
build_type=Release     # must match "TYPE" in build_config.json
memory=flash           # must match "MEMORY" in build_config.json
app=tests              # library | tests | example
```

**Build:**

```bash
make all    # configure (runs utils/gen.py)
make b      # compile
```

| App | Output |
|-----|--------|
| `library` | `builds/library/libOBD2.a` |
| `tests` | `builds/tests_flash_Release/test.elf` |
| `example` | `builds/example_flash_Release/demo.elf` |

Or directly: `python3 utils/gen.py --app tests`

---

## ⚡ How to use (minimal example)

Wire your port layer into a datalink handle, then call the API:

```c
#include "libobd2.h"

obd_ctx_t ctx = {
    .pDataLink = &myDataLink,   /* UART + timer ops, ISO9141 callbacks */
    .connectionStatus = false,
};

if (LibOBD2_Init(&ctx) != OBD_STATUS_OK) { /* error */ }

uint8_t response[64];
size_t len = 0;
LibOBD2_RequestService(&ctx, OBD_GET_COOLANT_TEMP, response, &len);
```

`LibOBD2_Init` also asks the ECU which services and PIDs it supports (the "PIDs supported" PIDs `$00`, `$20`, … of `$01 $02 $05 $06 $08 $09`). `LibOBD2_RequestService` then refuses a service or PID the ECU did not report with `OBD_SRV_NOT_SUPPORTED_BY_ECU`, without sending anything, and returns `OBD_ERR_NOT_INITIALIZED` until `LibOBD2_Init` has succeeded. `LibOBD2_IsSidSupportedByEcu` tells you what init found.

Full wiring: see `examples/stm32f4/` and `ports/stm32f4/`.

### Keeping the session open (keep-alive)

An ISO 9141-2 ECU drops the session after **P3 max (5 s)** without a request. With the keep-alive service (on by default, `LIBOBD2_SPT_KEEP_ALIVE_SERVICE`) the library sends the protocol's keep-alive request (`01 00` on ISO 9141) whenever the line was idle for `LIBOBD2_KEEP_ALIVE_IDLE_MS`, so the application can stay quiet as long as it likes. It needs no OS.

**Who runs it.** `LibOBD2_KeepAliveTick(&ctx)` has to run every `LIBOBD2_KEEP_ALIVE_TICK_MS`:

- **Your port has `start_periodic` / `stop_periodic`** (in `obd_timing_ops_t`; `ports/stm32f4`, `ports/stm32g4`, `ports/host_serial` do): nothing to do. `LibOBD2_Init` hands the tick to the port once connected and stops it before a reconnect.
- **It does not** (both NULL): call the tick yourself, always from the same context: your main loop, your own timer ISR, or one task.

```c
for (;;)
{
    LibOBD2_KeepAliveTick(&ctx);   /* returns at once unless the line was idle long enough */
    /* ... your application ... */
}
```

**The `start_periodic` contract** for your own port: call the callback every `period_ms`, from a context where the UART and `get_time_ms` keep working (a timer ISR at the lowest priority with a polled UART, a thread, a task), never again while it still runs (stop the timer on entry, restart it on exit), and make `stop_periodic` return only once it is not running. The callback runs one K-line exchange, up to `LIBOBD2_KEEP_ALIVE_EXCHANGE_MS` with an answering ECU (P2 max with a silent one).

**Requests and the tick never overlap.** Each takes the line through a two-flag handshake in the context (no lock, no atomics): the tick skips while a request runs, a request waits (`delay_ms`) only while a tick is mid-exchange, which never happens when the tick runs in an ISR.

**When the ECU does not answer** the keep-alive, the session is lost: `ctx.connectionStatus` turns false, every request returns `OBD_ERR_NOT_INITIALIZED` and the tick does nothing until `LibOBD2_Init` connects again.

**Bare-metal limits** (tick in a timer ISR): the main loop and lowest-priority ISRs stall for one exchange every few seconds, the library must not be called from another ISR, and a watchdog has to allow for one exchange.

**Multi-core.** If the tick and the requests can run on two cores at once (hosts, a dual-core ESP32 / RP2040 with the tick on the other core), define `LIBOBD2_MULTICORE` (a real memory fence in the handshake) or your own `LIBOBD2_BARRIER()` (e.g. `__DMB()`). On a single core nothing is needed.

---

## 📄 Single-header usage

libOBD2 can also be used as one stb-style header, `libobd2.h`, with no CMake on your side (bare-metal, RTOS or host).

**Generate it:**

```bash
make amalgamate                                   # -> builds/amalgamation/dist/libobd2.h
# or, from any configured build dir:
cmake --build <build dir> --target amalgamate     # -> <build dir>/dist/libobd2.h
```

**Use it:**

```c
/* in exactly ONE .c file */
#define LIBOBD2_IMPLEMENTATION
#include "libobd2.h"
```

Every other file just does `#include "libobd2.h"` and gets only the declarations. You still provide the UART and timer ops (`obd_uart_ops_t`, `obd_timing_ops_t`) as in the example above; `ports/` is not part of the header.

**Configuration** — define before the include, the same way in every file (a compiler flag is easiest):

| Macro | Effect |
|-------|--------|
| `LIBOBD2_SPT_ISO9141` | ISO 9141-2 support (default when no `LIBOBD2_SPT_*` is defined) |
| `LIBOBD2_SPT_KWP2000` | KWP2000 support (not implemented yet) |
| `LIBOBD2_NO_KEEP_ALIVE_SERVICE` | Leaves the keep-alive service out (`LIBOBD2_SPT_KEEP_ALIVE_SERVICE`, on by default) |
| `LIBOBD2_KEEP_ALIVE_TICK_MS`, `LIBOBD2_KEEP_ALIVE_IDLE_MS`, `LIBOBD2_KEEP_ALIVE_EXCHANGE_MS` | Keep-alive tick period, idle time before a keep-alive, worst-case exchange (ms); their sum must stay below `P3_TIME_MAX` (checked at compile time) |
| `LIBOBD2_MULTICORE` / `LIBOBD2_BARRIER()` | Memory fence of the keep-alive handshake when the tick and the requests run on two cores |
| `LIBOBD2_RELAXED_TIMING` | P1..P4 maximums stretched to 5 s for bench testing (default: the ISO 9141-2 limits, `LIBOBD2_STRICT_TIMING`). A car drops the session after any unanswered request with it |
| `P1_TIME_MIN` … `P4_TIME_MAX` | Override a single timing limit (ms) |
| `SPT_FREERTOS` | FreeRTOS build, needs the FreeRTOS headers on the include path |
| `SPT_TRACING` | Timing trace hooks, needs a `trace.h` (see `ports/<platform>/trace.h`) |
| `NDEBUG` | Compiles out the internal precondition asserts |

`make amalgamate_check` builds the header and compiles a two-file smoke test (`tests/amalgamation/`) with `gcc` and `arm-none-eabi-gcc` (`-Wall -Wextra -Werror -std=c99`). To run the unit tests against the single header instead of the `OBD2` sources, set `"LIBOBD2_USE_AMALGAMATION": "ON"` under `tests` in `build_config.json` (CMake option `-DLIBOBD2_USE_AMALGAMATION=ON`).

---

## 📊 Stats

| | |
|---|---|
| **Version** | 0.0.0 (preview) |
| **License** | MIT |
| **Primary MCU** | STM32F401 |
| **Primary protocol** | ISO 9141-2 |
| **Tests** | Unity, on-target |

---

## ℹ️ My setup

Currently this is my hardware with which i test the library:

- [Stm32f401ccu (Blackpill)](https://wiki.kamamilabs.com/index.php?title=KAmod_BlackPill_411)
- [ISO 9141 CLICK](https://www.mikroe.com/iso-9141-click) - for the uart to k-line transceiver
- **Raspberry PI zero 2 W** - for displaying the data.
- **ESP32 C3 Super Mini** - as the tester, the repo for esp support will be soon available.

Flash `test.elf` or `demo.elf` with OpenOCD / your IDE after `make b`.

---

#### ☕ Support My Work

If you enjoy my projects and want to support me, you can do so through ko-fi:

[![ko-fi](https://img.shields.io/badge/-Ko%20Fi-FFDD00?style=for-the-badge&logo=ko-fi&logoColor=black)](https://ko-fi.com/andreisaldorfean)

#### 📬 Contact

For information, job offers, collaboration, sponsorship, you can contact me via email.

📧 Email: andreisaldorfean@gmail.com

#### 👨‍💻 Tech and Standards i use

- [SemVer](https://semver.org/) - Versioning Scheme
- [Neovim](https://github.com/neovim/neovim) - Text Editor

---
