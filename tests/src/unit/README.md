# Unit tests of the library

**Is the library correct?** The library's own test suite: the decode formulas, malformed /
late / silent ECU answers, timing and UART faults, and the coverage gate (`tests/coverage_baseline.json`).
One set for every platform, like the port conformance suite, built into the same test binary
(`unit.c`, run after the port conformance suite). So far it holds the keep-alive tests (#96); the coverage
tests are planned in #93, and until they exist the coverage gate (`ci/coverage`) only reports.

## Which folder a test goes to

| Folder | Question it answers | Platforms | Ignored tests |
|---|---|---|---|
| [`tests/src/port_conformance/`](../port_conformance/README.md) | Does this platform work? Minimal set, kept small | all | none |
| `tests/src/unit/` (this one) | Is the library correct? Coverage gate | all | only "this platform cannot produce that ECU answer" (see below) |
| `tests/src/system/` (planned, #100) | Does every service work end to end? Critical service set gates the library | all | only what a car does not support, never a critical service |
| `tests/src/property/` (planned, #101) | Do the library's properties hold for every input? (theft) | hosts only: theft needs POSIX | - |

A test that exists for coverage, needs a scripted ECU answer or checks a value the ECU decides belongs here,
not in `port_conformance/`.

## Layout

The same as `port_conformance/`: the tests are the same on every platform, only the fixture has a
platform half.

```text
<layer>/                  drivers, datalink, app
    positive/             tests of expected use, the same on every platform
    negative/             tests of invalid input, faults, timeouts, the same on every platform
    fixture/common/       the fixture API the tests use (ut_<layer>_fixture.c/.h)
    fixture/specific/<platform>/
                          the platform half of the fixture (ut_<layer>_fixture_specific.c/.h)
```

Both suites share one binary and one include path, so the files and functions here carry a `ut_` /
`UT<LAYER>FX_` prefix (`ut_app_fixture.h`, `UTAPPFX_SetUpConnected`) where the port conformance suite has
none. `tests/cmake/unitSources.cmake` collects every layer that exists; a layer without a fixture half for
the platform stops the configure.

There is no `common/` or `specific/` under `positive/` or `negative/`: a test that cannot be written against
the fixture API does not belong in this suite.

## Rules

1. **Tests use only the library API, the port API (`TMR_*`, `UART_*`) and the fixture API.** No platform
   types, no `#ifdef PLATFORM_*`, no driver internals.
2. **The ECU answer is described through the fixture**, never put on the line by the test, e.g.
   `UTAPPFX_EcuAnswers(...)`, `UTAPPFX_EcuIsSilent()`. Each platform half produces it
   its own way:
   - host_virtual: queues it on the virtual K-line
   - stm32f4 / stm32g4: queues it in the ECU simulator
   - host_serial: lets the car answer when the answer is a nominal one; an answer a car cannot produce
     (malformed, late, negative, silent) ignores the test
3. **An ignored test is a decision of one platform-half function, with its reason**:
   `TEST_IGNORE_MESSAGE("host_serial: a car cannot send a wrong checksum")`. There are no generic weak
   fallbacks: a platform that misses a fixture function does not link. The number of ignored tests is
   tracked by CI (`tests/ignored_baseline.txt`), so it shows how much of the suite each platform runs.
4. **Values the ECU decides** (VIN, PID values, keyword bytes) are asserted exactly where the fixture
   scripts the ECU and only for range / protocol on host_serial, through the fixture's assert helpers.

Test header, names and traces follow [`port_conformance/README.md`](../port_conformance/README.md).
