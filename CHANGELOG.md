# Changelog

All notable changes to this project are documented here.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.4.0](https://github.com/AndreiSaldorfean/libOBD2/releases/tag/v0.4.0) - 2026-11-30

### Added

- Keep-alive service (`LIBOBD2_SPT_KEEP_ALIVE_SERVICE`, on by default, `LIBOBD2_NO_KEEP_ALIVE_SERVICE` leaves it out): the library sends `01 00` whenever the line was idle for `LIBOBD2_KEEP_ALIVE_IDLE_MS`, so the ECU no longer drops an idle session after P3 max. It needs no OS. `LibOBD2_Init` hands `LibOBD2_KeepAliveTick` to the port's new, optional `start_periodic` / `stop_periodic` timer ops; a port without them leaves both NULL and the application calls `LibOBD2_KeepAliveTick` itself (main loop, timer ISR or task). `LibOBD2_StopKeepAlive` stops it. A keep-alive the ECU does not answer marks the session lost. See "Keeping the session open" in the README. A port that fills `obd_timing_ops_t` positionally and builds with `-Wmissing-field-initializers -Werror` adds `NULL, NULL` for the two new ops (designated initializers need nothing).
- The stm32f4, stm32g4 and host_serial ports implement `start_periodic` / `stop_periodic` (stm32: TIM3 interrupt at the lowest priority, `periodicTimer*` fields in `timerCtx_t`, `tim3_isr` in the port's vector table; host_serial: a thread). The stm32f4 example's `TesterTask` connects, reads the coolant temperature every 10 s and logs every keep-alive in between.

### Fixed

- ISO 9141 5-baud init: W4 (ECU's inverted address) is timed from the tester's ~KB2 instead of from the end of the echo flush, so an ECU answering early in W4 is no longer rejected as too early (`OBD_ERR_5BAUD_INV_ADDR_NOT_RECVD` / `OBD_ERR_TIMEOUT_MIN`). It failed intermittently on host_serial, whose flush waits for the echo.
- ISO 9141 5-baud init: the tester takes an ECU byte up to `ISO9141_RX_TOLERANCE_MS` (10 ms) before the W1 / W2 / W4 minimum. Those minimums bind the ECU; a car answering the sync byte 57-59 ms after the address (W1 min 60 ms) was rejected with `OBD_ERR_5BAUD_SYNC_NOT_RECVD`.
- stm32f4 / stm32g4 UART ports: the receiver drops what it picked up while the TX pin switched between GPIO and USART (`UART_Init`, end of the 5-baud bit-bang). A stale overrun flag made the ECU's good sync byte come back as `OBD_ERR_UART_OVERRUN`.

### Changed

- Every request (`LibOBD2_RequestRaw`, `LibOBD2_RequestSupportedTids`, `LibOBD2_RequestO2SensorTest`, `LibOBD2_RequestMonitorTests`, `LibOBD2_RequestControl`, like `LibOBD2_RequestService` already did) returns `OBD_ERR_NOT_INITIALIZED` while the context is not connected, instead of sending on a session the ECU has dropped.
- **Breaking:** the P1..P4 limits of ISO 9141-2 are the default (`LIBOBD2_STRICT_TIMING`); the 5 s maximums need `LIBOBD2_RELAXED_TIMING`. With P2 max at 5 s every unanswered request (e.g. a service the car does not support, asked by `LibOBD2_Init`) outlasted P3 max and the ECU dropped the session.
- The stm32f4 and stm32g4 timer ports no longer use FreeRTOS: `delay_ms` busy-waits on the hardware counter (stm32g4 used `vTaskDelay`).

## [0.3.0](https://github.com/AndreiSaldorfean/libOBD2/releases/tag/v0.3.0) - 2026-11-30

### Changed

- **Breaking:** a data link takes its UART and its timer as two interfaces: `dataLink_if_t.pUart` is an `obd_uart_if_t` (`pUartOps`, `pUartHandle`), `dataLink_if_t.pTmr` an `obd_tmr_if_t` (`pTimingOps`, `pTimingHandle`), and the protocol context is `pDlHandle` (was `pProtocolCtx`). Replace `.pUartOps`, `.pTransportHandle`, `.pTimingOps`, `.pTimingHandle` and `.pProtocolCtx` with the two interface structs and `.pDlHandle` (see `examples/host_serial/src/main.c`). Give every data link its own `obd_tmr_if_t`: it holds the link's P2 start, so links sharing one also share that (the ops and the handle may be shared).
- **Breaking:** the services and PIDs `LibOBD2_Init` finds supported are kept in the `obd_ctx_t` (`supportedSids`, `supportedPids`) instead of library globals, so each context remembers its own ECU.

### Removed

- **Breaking:** `LibOBD2_IsSidSupportedByEcu` and `LibOBD2_IsSidWithAvailablePids` are no longer public. `LibOBD2_RequestService` still refuses a service the ECU did not report with `OBD_SRV_NOT_SUPPORTED_BY_ECU`.

## [0.2.0](https://github.com/AndreiSaldorfean/libOBD2/releases/tag/v0.2.0) - 2026-11-19

### Added

- ISO 15031-5 services: all 81 `$01` PIDs from `$00` to `$50` (supported-PID masks, monitor status, fuel system, load, fuel trims, RPM, speed, MAF, temperatures, pressures, conventional and wide-range O2 sensors, throttle / pedal positions, distances, times...), `$02` freeze frame (DTC, fuel system, load, fuel trims, MAP, RPM, speed, coolant, IAT), `$03` / `$07` / `$0A` DTCs, `$04` clear DTCs and the `$09` CVN and in-use performance tracking. Each service's output type is listed in `libobd2_sid_t`; `LibOBD2_DtcToString` formats a DTC as `P0143`.
- `LibOBD2_RequestRaw`: ELM327-style passthrough. Sends any request (any service, PID or manufacturer service) and returns every answer of every ECU until the line stays silent.
- Services `$05`, `$06` and `$08`: `LibOBD2_RequestSupportedTids`, `LibOBD2_RequestO2SensorTest` (Annex C scaling, limits, pass/fail), `LibOBD2_RequestMonitorTests` (every component and limit, pass/fail) and `LibOBD2_RequestControl`.
- Readiness: PID `$01` decodes its monitor bytes B-D, PID `$41` returns the same `libobd2_monitors_t` for the drive cycle, `LibOBD2_IsReady` tells whether every supported monitor has completed. PIDs `$4F` / `$50` (full scales) with `LibOBD2_Rescale`.
- `TP_READ_UNTIL_TO` transfer protocol step: reads answers until none starts within P2 max, so the ECU(s) may send any number of them (DTC services).
- PID formula table (`LIBOBD2_PID_FORMULAS`, `src/app/inc/libobd2_formulas.h`): adding a `$01` / `$02` PID is one row there plus one in `OBD_SUPPORTED_SERVICES`.
- ECU simulator answers every library service; `ECU_LibOBD2_GetAnswer` exposes its table and the `host_virtual` app tests replay it (`APPFX_QueueEcuExchange`).
- `LibOBD2_Init` reads which services and PIDs the ECU supports (#89): every service with "PIDs supported" (`$01 $02 $05 $06 $08 $09`) is probed with its PID `$00`, and the ranges `$20` … `$E0` are followed while a bitmap announces the next one. A service the ECU does not answer (silent or negative response) is unsupported. `$03 $04 $07 $0A` are not probed (`$04` would clear the DTCs). `LibOBD2_IsSidSupportedByEcu` and `LibOBD2_IsSidWithAvailablePids` expose the result.
- `OBD_ERR_NOT_INITIALIZED`: returned by `LibOBD2_RequestService` before a successful `LibOBD2_Init` (`obd_ctx_t.connectionStatus` is now set by `LibOBD2_Init`).
- ECU simulator answers `$02` PID `$00` and `$09` PID `$00`, and its `$01` "PIDs supported" answers list every PID it answers.

### Fixed

- A `$01` answer with fewer data bytes than its PID needs is rejected with `OBD_ERR_APP_SHORT_MSG` instead of decoding missing bytes as 0 (F7, #68).
- A `$01` / `$02` / `$09` answer for another service or PID than the one asked is no longer decoded (`OBD_NOT_SUPPORTED`).
- ECU simulator: VIN reported as ISO 9141-2 requires (count 5, 3 fill bytes first) and with its own message-count answer; requests outside its table get no answer instead of reading past the table.

### Changed

- **Breaking:** `OBD_GET_COOLANT_TEMP` returns an `int16_t` (2 bytes) instead of one byte, so temperatures below 0 degC come out right. Decoded values are written into `response` in their own type (see `libobd2_sid_t`); read them back with `memcpy`.
- **Breaking:** `libobd2_sid_t` values are renumbered (new services); use the names.
- **Breaking:** `LibOBD2_RequestService` refuses a service or PID the ECU did not report at init with `OBD_SRV_NOT_SUPPORTED_BY_ECU`, without sending it (#89). `LibOBD2_Init` fails when the ECU does not answer `01 00`, which every OBD ECU must support.
- **Breaking:** the app layer is split into `src/app/inc/` (headers, the include path) and `src/app/src/` (`libobd2_init.c`, `libobd2_requests.c`, and `libobd2.c` for the supported services / PIDs), with the private header `libobd2_priv.h`. Builds that list the app include directory by hand must use `src/app/inc/`; the single header is unchanged.

## [0.1.0](https://github.com/AndreiSaldorfean/libOBD2/releases/tag/v0.1.0) - 2026-11-17

### Added

- **Automated releases** (#70): release-please computes the next SemVer version from conventional PR titles and keeps a `chore(release): vX.Y.Z` PR open on `develop`; merging it tags the release, publishes notes from this changelog with `libobd2.h` attached, merges the tag into `main` and comments on and closes the released issues. Every Monday it releases by itself when at least `RELEASE_MIN_CHANGES` (3) `feat`/`fix`/`perf`/breaking changes are waiting and the release PR's `ci/*` checks are green. Runs from one container (`tools/release-agent/`) in GitHub Actions, Jenkins or cron; an optional Claude step reviews PRs for breaking changes and drafts release highlights (`.claude/skills/release/`); `/commit-changes` writes commits and opens PRs in the format it expects. See `CONTRIBUTING.md`.
- **CI checks before merge** (#69): Jenkins (`Jenkinsfile`) runs three checks on every PR and on `develop` / `main`, each reported as a GitHub status and each a script that runs locally: `ci/build-matrix` (`scripts/ci/build_matrix.py`: every port with every app it supports, Debug and Release, plus the single-header smoke test), `ci/unit-tests` (`scripts/ci/unit_tests.sh`: host_virtual unit tests must pass, and ignored tests may not increase) and `ci/coverage` (`scripts/ci/coverage.sh`: line / branch / function coverage may never drop below `tests/coverage_baseline.json`). See `scripts/ci/README.md`.
- `scripts/gen.py --platform / --memory / --type / --logging / --set KEY=VALUE / --build-root`: build any combination without editing `build_config.json`.
- `scripts/coverage.py --json`, `--baseline`, `--update-baseline`.
- **Single-header build** (#60): `scripts/amalgamate.py` and the `amalgamate` CMake target (`make amalgamate`) generate an stb-style `dist/libobd2.h`; define `LIBOBD2_IMPLEMENTATION` in one `.c` file. The script fails when two sources would clash in the single translation unit. Smoke test in `tests/amalgamation/` (`make amalgamate_check`, run by the CI build matrix); `-DLIBOBD2_USE_AMALGAMATION=ON` builds the `OBD2` library, and so the unit tests, from the generated header.
- Configurable protocols and timing: `LIBOBD2_SPT_ISO9141` / `LIBOBD2_SPT_KWP2000` can be defined by the user (ISO9141 stays the default), `LIBOBD2_STRICT_TIMING` selects the standard P1..P4 limits, and each `P*_TIME_*` limit can be overridden.
- **host_serial** port (`ports/host_serial/`): K-line on x86 Linux through a serial / USB adapter (KKL, FTDI), on top of libserialport. 5-baud and fast-init wake-ups use the serial BREAK condition; the port asks the driver for low latency so USB adapters do not batch received bytes.
- `examples/host_serial/`: `obd2_reader` command-line example that connects and reads VIN, CALID and coolant temperature.
- libserialport submodule (`examples/libs/libserialport`), built with CMake (`ports/host_serial/cmake/libserialport.cmake`).
- Fault injector for the `host_virtual` UART and timer ports (`ports/host_virtual/fault_injection.h`): declarative rules for UART errors / flipped bits on chosen bytes and failing, early-expiring or shifted timer operations; applied faults show on `kline.fault` in the VCD trace. First part of #46, still under review.

### Fixed

- The unit-test binary now exits with the number of failed tests instead of always 0.
- STM32 test builds no longer try to build `theft` (it needs POSIX `poll.h`); it is built for `host_virtual` only.
- `examples/stm32g4` builds again: it forces `SPT_FREERTOS=ON` like `examples/stm32f4`, and the stm32g4 toolchain uses `-std=gnu99` so TinyUSB's `asm` compiles.
- `examples/libs/cmsis_device_g4` and `ports/stm32g4/RTT` are listed in `.gitmodules`, so `git submodule update --init` works on a fresh clone.
- `scripts/gen.py` runs on Python 3.8 to 3.11 (no nested quotes in f-strings).
- Release (`NDEBUG`) builds no longer warn about parameters only used in `OBD2_DEBUG_ASSERT`; an unused-variable warning in `ISO9141_RecvMessage` is gone.
- `LibOBD2_Init` no longer reports a connection when no ECU answers: the stubbed KWP2000 StartCommunication (tried after ISO9141 fails) returned OK; it now returns `OBD_NOT_SUPPORTED` until KWP2000 is implemented.

### Changed

- `scripts/test-on-pr.sh` is removed; `scripts/ci/` replaces it.
- `datalink.h` no longer includes `utils.h` and `trace.h`; include them directly where their macros are used.
- **Breaking:** the `host` platform is renamed to `host_virtual` (`ports/host_virtual/`, `tests/src/**/host_virtual/`, define `PLATFORM_HOST_VIRTUAL`). Set `"PLATFORM": "host_virtual"` in `build_config.json` and delete `builds/library` once, since its CMake cache still points at the old toolchain path.

## [0.0.0](https://github.com/AndreiSaldorfean/libOBD2/releases/tag/v0.0.0) - 2026-06-24

First public preview. Expect breaking changes before `0.1.0`.

### Added

- Core **libOBD2** library (`LibOBD2_Init`, `LibOBD2_RequestService`)
- **ISO 9141-2** datalink (5-baud init, framing, checksums, connect/send/receive)
- **KWP2000** datalink skeleton and unit tests (not fully integrated)
- Layered architecture: app → datalink → UART/timing ports
- **FreeRTOS** optional integration (`SPT_FREERTOS`)
- Optional timing **trace** hooks (`SPT_TRACING`)
- Optional **LOGGING** compile flag (USB CDC paths on supported builds)
- **ECU simulator** (`ecu/`) for bench testing
- **STM32F4** port (UART, timer, startup, flash/RAM linker scripts)
- **STM32G4** port (early / less tested)
- **Example** firmware: `examples/stm32f4/` (FreeRTOS, TinyUSB)
- **On-target tests** with Unity (`tests/`) — datalink, ISO9141, KWP, app layer, ports (Not working properly, still needs work)
- **CMake** build for library, tests, and example
- `**build_config.json`** — central configuration for platform, memory, build type, feature flags
- `**utils/gen.py**` — generates CMake build directories from JSON config
- **Makefile** wrapper for configure (`make all`) and build (`make b`)

### Supported in this release


| Area                       | Status                                  |
| -------------------------- | --------------------------------------- |
| ISO 9141-2                 | Primary, tested on hardware             |
| STM32F401 + ISO 9141 Click | Reference setup                         |
| Build sytem                | `python3 utils/gen.py --app {library, example, test}`      |


### Known issues

- API is unstable; public headers are under `src/modules/`, not a dedicated install tree.
- KWP2000 service logic still has `#if 0` / TODO sections.
- `build_config.json` and Makefile `memory` / `build_type` must be kept in sync manually.
- Library configure may omit the ARM toolchain when both `SPT_FREERTOS` and `SPT_TRACING` are `OFF` (host `libOBD2.a` — not for firmware).
- `TYPE=Release` does not change `-O0` in the toolchain yet.
- No Makefile targets for flash, run, or debug (OpenOCD/GDB scripts removed in this build flow).
- README / docs site still minimal; no Doxygen or hosted docs yet.
- No CI workflow on the main repository.

### Dependencies (vendored)

Examples and tests bundle third-party code including **FreeRTOS**, **TinyUSB**, **libopencm3**, **CMSIS**, and **Unity**. See respective licenses under `examples/libs/` and `tests/Unity/`.
