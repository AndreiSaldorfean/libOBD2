# Port conformance suite

**The minimal tests that prove a platform works.** Not the library's test suite: a port (host_virtual,
host_serial, stm32f4, stm32g4, or a new one) is validated by running this set, and the set stays small on
purpose. Tests of the library itself (every service, malformed ECU answers, timing faults, property tests,
coverage) go to [`tests/src/unit/`](../unit/README.md).

The same test proves the same behaviour on every platform; what differs between platforms lives only in
the fixtures:

- **host_virtual**: the virtual K-line (`ports/host_virtual`), a loopback UART and a virtual millisecond
  clock. The ECU answers are queued on the line ahead of time, so the suite runs in microseconds and the
  exchanges can be traced.
- **host_serial**: the x86 host (monotonic clock, libserialport) and a real ECU (a car) through a USB
  K-line adapter on `$LIBOBD2_SERIAL_PORT` (default `/dev/ttyUSB0`). The run stops before the first test
  when the adapter cannot be opened.

```sh
make all     # configure (app=tests in the Makefile, PLATFORM in build_config.json)
make b       # build
make r       # run: ./builds/tests_flash_Debug/test
```

## What belongs here

A test is added here only if **all** of these hold:

1. **It fails when a port is broken**: a timer, UART, data link or app path every port needs.
2. **It passes on every platform, against any ECU.** No platform types, no `#ifdef PLATFORM_*`, no driver
   internals (virtual clock, fault hooks).
3. **It uses only the library API, the port API (`TMR_*`, `UART_*`) and the fixture API.**
4. **It never scripts the ECU.** A test tells the fixture what it is about to do
   (`*_Pre<Step>SetUpPlatformSpecific`): host_virtual queues what the ECU answers, host_serial lets the
   car answer. Malformed, late or silent ECU answers cannot be produced by a car, so they are not tested
   here.
5. **It only checks what every ECU gets right**: statuses, the protocol around the data (sid, PID echoed,
   lengths) and the range of a value, not the value an ECU decides (VIN, temperatures, keyword bytes).

Coverage is not a reason to add a test here. When in doubt, the test goes to `tests/src/unit/`.
Changes to this folder need a review from its owner (`.github/CODEOWNERS`).

## Layout

```text
port_conformance.c/.h     the one ordered test list (PORT_RunTests), called by every platform's runner
<layer>/                  drivers, datalink, app
    positive/             tests of expected use, the same on every platform
    negative/             tests of invalid input, the same on every platform
    fixture/common/       the fixture API the tests use (<layer>_fixture.c/.h)
    fixture/specific/<platform>/
                          the platform half of the fixture (<layer>_fixture_specific.c/.h)
```

`tests/cmake/portConformanceSources.cmake` builds `positive/`, `negative/`, `fixture/common/` and
`fixture/specific/${PLATFORM}/` of every layer. A platform without a fixture half for a layer does not
configure. All folders share one include path, so every header name must be unique.

- **positive**: the code is used as intended and must succeed.
- **negative**: the code must fail cleanly on invalid arguments.

**A new platform** implements the whole fixture API in `<layer>/fixture/specific/<platform>/` of every
layer. There are no fallbacks: a platform that misses a fixture function does not link.

Time: what must take no time (a call refused before it touches the line) is checked within
`<LAYER>FX_TIME_TOLERANCE_MS` (0 on host_virtual, the host's jitter on host_serial).

host_serial: the adapter is one exclusive port, shared by the fixtures of every layer
(`tests/src/ports/host_serial/serial_line.h`). A session with the car is reused while it lasts; before a
new 5-baud init the fixture waits P3 max so the car has dropped the last one (until keep-alive, #96).

## Test header

Every test function starts with this header. Number the steps and mark them in the body with
`/* 1. */`, `/* 2. */` ... so the header and the code can be read side by side.

```c
/******************************************************************
 * - brief:       One line: what the test proves
 * - description: The scenario and why it matters, wrapped at the
 *                same indent. ECU bytes go here too, e.g.
 *                ECU: 48 6B 12 41 05 A CS
 * - steps:
 *     1. Set-up / stimulus
 *     2. Call under test and its expected result
 *     3. Side effects that must (not) have happened
 ******************************************************************/
void test_neg_DL_Api_0(void)
```

The folder gives the type, so the header does not repeat it.

## Test names

`test_<type>_<MODULE>_<Function>_<n>`, e.g. `test_pos_DL_Connect_0`, `test_neg_DL_Api_0`.

- `<type>` is `pos` / `neg`, matching the folder the test lives in.
- `<MODULE>` is the module prefix: `TMR`, `UART`, `DL`, `ISO9141`, `LIBOBD2`.
- `<n>` counts the tests of one type and function from 0, in run order. A new test takes the next free
  number; what it checks goes in its `brief:`.

A new test is added to `PORT_RunTests()` in `port_conformance.c`: positive tests first, then negative, each group
driver -> datalink -> app.

Name the trace after the test (`UART_TRACE_Begin("test_pos_DL_Connect_0.vcd")`), so `test_results/`
sorts by type, then module.

## Waveform traces

`UART_TRACE_Begin("test_X.vcd")` ... `UART_TRACE_End()` (see `tests/src/ports/host_virtual/uart_trace.h`)
records the virtual K-line. Relative names land in `test_results/` in the directory the test binary runs
from (the repository root with `make r`). Each trace comes with a `test_X.pvs`, and PulseView loads it
automatically when you open or import `test_X.vcd`, so the UART decoders are set already:

- **K-line**: RX = `line` (what was on the wire), TX = `rx_data` (what the library read), 10400 baud 8N1
- **5-baud init**: RX = `line` at 5 baud, only in traces that contain the bit-banged wake-up address

host_serial has no tracer yet (#77): its `uart_trace.h` makes the calls do nothing.

```sh
pulseview -i test_results/test_pos_DL_Connect_0.vcd -I vcd
```

## Running it and reading the output

One test binary runs this suite and the unit tests (`tests/src/unit/`). Where the Unity output goes is
picked with `TEST_OUTPUT` (`tests/src/test_output.h`), e.g. `scripts/gen.py --app tests --set TEST_OUTPUT=ram`:

| `TEST_OUTPUT` | Output |
|---|---|
| `auto` (default) | `stdout` on hosts and on a target built with `LOGGING=ON`, `ram` on a target without it |
| `stdout` | the terminal (hosts), the USB CDC console (stm32, needs `LOGGING=ON`; the run waits for a terminal) |
| `ram` | a ring buffer on the target, printed over the debug probe without halting it: `python3 scripts/target_test_log.py builds/tests_flash_Debug/test.elf --wait` |
| `none` | dropped |

A new backend (SWO, a spare UART, semihosting) is one more branch in `tests/src/test_output.c`.

On a target (stm32f4 so far, #73 for the others): build, flash, read the output.

```bash
python3 scripts/gen.py --app tests --platform stm32f4
cmake --build builds/tests_flash_Debug
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program builds/tests_flash_Debug/test.elf verify reset exit"
python3 scripts/target_test_log.py builds/tests_flash_Debug/test.elf --wait   # exit 0: no failure
```

The board is the tester: USART1 (PA9 / PA10) behind a K-line transceiver, a real ECU on the other side
(`tests/src/ports/stm32f4/board_line.h`).
