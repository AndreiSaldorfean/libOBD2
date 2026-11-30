#!/usr/bin/env python3
"""Print the Unity output of a test run on a target built with TEST_OUTPUT=ram (tests/src/test_output.h).

    python3 scripts/target_test_log.py builds/tests_flash_Debug/test.elf
    python3 scripts/target_test_log.py builds/tests_flash_Debug/test.elf --wait     # until the run is done
    python3 scripts/target_test_log.py test.elf --target target/stm32g4x.cfg

Reads testOutputRam over the debug probe (openocd; the CPU keeps running) and prints it; arm-none-eabi-gdb
only looks its address up in the elf. With --wait it polls until the Unity summary ("N Tests M Failures K Ignored") is there.
Exit code: 0 when the summary says 0 failures, 1 when tests failed, 2 when there is no summary (yet).
Needs arm-none-eabi-gdb on PATH, or ARM_TOOLCHAIN_BIN pointing at its bin/.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

SUMMARY = re.compile(r"(\d+) Tests (\d+) Failures (\d+) Ignored")


def gdb_path() -> str:
    tool_dir = os.environ.get("ARM_TOOLCHAIN_BIN")
    gdb = str(Path(tool_dir) / "arm-none-eabi-gdb") if tool_dir else shutil.which("arm-none-eabi-gdb")
    if not gdb:
        sys.exit("arm-none-eabi-gdb not found: put it on PATH or set ARM_TOOLCHAIN_BIN")
    return gdb


def ram_location(elf: Path) -> tuple[int, int]:
    """Address and size of testOutputRam, from the elf alone (no target)."""
    out = subprocess.run([gdb_path(), "-nx", "-q", "-batch", str(elf),
                          "-ex", "printf \"%lu %lu\\n\", (unsigned long)&testOutputRam, (unsigned long)sizeof(testOutputRam)"],
                         capture_output=True, text=True, check=False).stdout.split()
    if len(out) < 2 or not out[-2].isdigit():
        sys.exit(f"no testOutputRam in {elf}: build the tests with TEST_OUTPUT=ram (or auto without LOGGING)")
    return int(out[-2]), int(out[-1])


def read_log(elf: Path, interface: str, target: str) -> str:
    addr, size = ram_location(elf)
    with tempfile.TemporaryDirectory() as tmp:
        dump = Path(tmp) / "log.bin"
        # openocd reads the memory while the CPU keeps running: a halt could break a K-line exchange
        subprocess.run(["openocd", "-f", interface, "-f", target, "-c", "init",
                        "-c", f"dump_image {dump} {addr:#x} {size}", "-c", "exit"],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
        if not dump.exists():
            sys.exit("could not read testOutputRam over the probe: is it connected?")
        raw = dump.read_bytes()

    written = int.from_bytes(raw[:4], "little")
    buf = raw[4:]
    size = len(buf)
    if written <= size:
        text = buf[:written]
    else:  # the ring wrapped: the oldest kept character is the next one to be written
        start = written % size
        text = buf[start:] + buf[:start]
    return text.decode(errors="replace")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("elf", type=Path, help="the test.elf that runs on the target")
    parser.add_argument("--interface", default="interface/stlink.cfg", help="openocd interface config")
    parser.add_argument("--target", default="target/stm32f4x.cfg", help="openocd target config")
    parser.add_argument("--wait", action="store_true", help="poll until the run is done")
    parser.add_argument("--timeout", type=int, default=600, help="seconds --wait gives up after")
    args = parser.parse_args()

    deadline = time.monotonic() + args.timeout
    log = read_log(args.elf, args.interface, args.target)
    while args.wait and not SUMMARY.search(log) and time.monotonic() < deadline:
        time.sleep(5)
        log = read_log(args.elf, args.interface, args.target)

    print(log, end="" if log.endswith("\n") else "\n")
    summary = SUMMARY.search(log)
    if not summary:
        return 2
    return 0 if int(summary.group(2)) == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
