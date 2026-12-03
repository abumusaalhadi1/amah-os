#!/usr/bin/env python3

import json
import socket
import struct
import subprocess
import tempfile
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PART2 = ROOT / "Part 2"

passed = 0


def check(condition, message):
    global passed

    if not condition:
        raise AssertionError(message)

    passed += 1
    print(f"PASS: {message}", flush=True)


def wait_for(function, description, timeout=20):
    deadline = time.monotonic() + timeout

    while time.monotonic() < deadline:
        result = function()

        if result:
            return result

        time.sleep(0.15)

    raise AssertionError(f"Timeout: {description}")


# =============================================
# Validate both kernel builds
# =============================================

for part in ["Part 1", "Part 2"]:
    directory = ROOT / part
    kernel = directory / "kernel.elf"
    data = kernel.read_bytes()

    check(
        data[:5] == b"\x7fELF\x01",
        f"{part}: 32-bit ELF kernel"
    )

    valid = False

    for offset in range(0, min(8192, len(data)) - 11, 4):
        magic, flags, checksum = struct.unpack_from(
            "<III", data, offset
        )

        if magic == 0x1BADB002:
            if (magic + flags + checksum) & 0xffffffff == 0:
                valid = True
                break

    check(valid, f"{part}: valid Multiboot header")

    undefined = subprocess.check_output(
        ["nm", "-u", str(kernel)], text=True
    ).strip()

    check(
        not undefined,
        f"{part}: no unresolved kernel symbols"
    )

    check(
        (directory / "os.iso").stat().st_size > 0,
        f"{part}: bootable ISO image generated"
    )


# =============================================
# QEMU monitor connection
# =============================================

symbols = {}

for line in subprocess.check_output(
    ["nm", "-a", str(PART2 / "kernel.elf")],
    text=True
).splitlines():

    fields = line.split()

    if len(fields) == 3:
        try:
            symbols[fields[2]] = int(fields[0], 16)
        except ValueError:
            pass


class VM:
    def __enter__(self):
        self.temp = tempfile.TemporaryDirectory(
            prefix="amah-test-"
        )

        self.directory = Path(self.temp.name)
        self.path = self.directory / "qmp.sock"

        self.process = subprocess.Popen(
            [
                "qemu-system-i386",
                "-display", "none",
                "-vga", "std",
                "-monitor", "none",
                "-serial", "none",
                "-no-reboot",
                "-m", "32",
                "-boot", "d",
                "-cdrom", str(PART2 / "os.iso"),
                "-qmp",
                f"unix:{self.path},server=on,wait=off"
            ],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL
        )

        wait_for(self.path.exists, "QEMU monitor socket")

        self.socket = socket.socket(socket.AF_UNIX)
        self.socket.settimeout(15)
        self.socket.connect(str(self.path))

        self.stream = self.socket.makefile("rwb")

        self.stream.readline()
        self.command("qmp_capabilities")

        return self

    def command(self, name, arguments=None):
        request = {"execute": name}

        if arguments is not None:
            request["arguments"] = arguments

        self.stream.write(
            json.dumps(request).encode() + b"\n"
        )

        self.stream.flush()

        while True:
            line = self.stream.readline()

            if not line:
                raise RuntimeError("QEMU connection closed")

            response = json.loads(line)

            if "error" in response:
                raise RuntimeError(response["error"])

            if "return" in response:
                return response["return"]

    def monitor(self, text):
        return self.command(
            "human-monitor-command",
            {"command-line": text}
        )

    def key(self, key):
        self.monitor(f"sendkey {key} 60")
        time.sleep(0.18)

    def type(self, text):
        special = {
            " ": "spc",
            "-": "minus",
            "/": "slash",
            "\n": "ret"
        }

        for character in text:
            self.key(special.get(character, character))

    def read_memory(self, address, size):
        output = self.directory / "memory.bin"

        if output.exists():
            output.unlink()

        self.command(
            "pmemsave",
            {
                "val": address,
                "size": size,
                "filename": str(output)
            }
        )

        data = output.read_bytes()

        assert len(data) == size

        return data

    def variable(self, name, size):
        return self.read_memory(symbols[name], size)

    def number(self, name):
        return struct.unpack(
            "<I", self.variable(name, 4)
        )[0]

    def screen(self):
        data = self.read_memory(0xB8000, 4000)
        chars = data[::2]

        return "\n".join(
            chars[i:i + 80].decode("ascii", errors="replace")
            for i in range(0, len(chars), 80)
        )

    def expect(self, text):
        return wait_for(
            lambda: text in self.screen(),
            f"Screen contains {text!r}"
        )

    def screenshot(self, destination):
        ppm = self.directory / "screen.ppm"

        self.command(
            "screendump", {"filename": str(ppm)}
        )

        magic, dimensions, maximum, pixels = (
            ppm.read_bytes().split(b"\n", 3)
        )

        w, h = map(int, dimensions.split())

        assert magic == b"P6"
        assert maximum == b"255"
        assert (w, h) == (640, 480)
        assert len(pixels) == w * h * 3

        def chunk(kind, data):
            return (
                struct.pack(">I", len(data))
                + kind + data
                + struct.pack(
                    ">I", zlib.crc32(kind + data) & 0xffffffff
                )
            )

        rows = b"".join(
            b"\0" + pixels[y*w*3:(y+1)*w*3]
            for y in range(h)
        )

        if not destination.exists():
            destination.write_bytes(
                b"\x89PNG\r\n\x1a\n"
                + chunk(
                    b"IHDR",
                    struct.pack(">IIBBBBB", w,h,8,2,0,0,0)
                )
                + chunk(b"IDAT", zlib.compress(rows, 9))
                + chunk(b"IEND", b"")
            )

            print(f"Saved: {destination}", flush=True)
        else:
            print(
                f"Preserved existing screenshot: {destination}",
                flush=True
            )

        return pixels

    def __exit__(self, *args):
        try:
            self.command("quit")
        except Exception:
            pass

        self.stream.close()
        self.socket.close()

        try:
            self.process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()

        self.temp.cleanup()


# =============================================
# Runtime regression tests
# =============================================

with VM() as vm:
    vm.expect("amah>")

    check(True, "Amah OS boots to interactive terminal")

    vm.type("clear\n")
    vm.type("version\n")
    vm.expect("Version 2.0")

    check(True, "Amah OS v2.0 identification")

    vm.type("echo assembly\n")
    vm.expect("assembly")

    check(True, "Original echo command")

    vm.type("clear\n")
    vm.type("format-test\n")
    vm.expect("-2147483648")

    check(
        "4294967295" in vm.screen(),
        "Signed and unsigned integer formatting"
    )

    check(
        "0xCAFEBABE" in vm.screen(),
        "Hexadecimal formatting"
    )

    vm.type("clear\n")
    vm.type("sys")
    vm.key("tab")
    vm.key("ret")
    vm.expect("CPU vendor:")

    check(True, "Tab completion and CPUID reporting")

    vm.type("clear\n")
    vm.type("memtest\n")
    vm.expect("Memory allocation test passed")

    check(
        "double-free tests passed" in vm.screen(),
        "Physical memory read/write and double-free rejection"
    )

    baseline = vm.number("allocated_frames")

    check(baseline == 3, "Three allocated background task stacks")

    first_ticks = vm.number("ticks")
    first_switches = vm.number("total_switches")

    time.sleep(2)

    check(
        vm.number("ticks") > first_ticks,
        "PIT hardware timer advances"
    )

    check(
        vm.number("total_switches") > first_switches,
        "Background context switching continues"
    )

    vm.type("taskmgr\n")
    vm.expect("REAL-TIME TASK MANAGER")

    vm.key("a")
    vm.key("a")

    wait_for(
        lambda: vm.number("allocated_frames") == baseline + 2,
        "Task Manager allocation"
    )

    check(True, "Task Manager allocates real physical frames")

    vm.key("f")

    wait_for(
        lambda: vm.number("allocated_frames") == baseline + 1,
        "Task Manager frame release"
    )

    check(True, "Task Manager releases frames")

    vm.key("q")
    vm.expect("Task Manager closed.")

    check(
        vm.number("allocated_frames") == baseline,
        "Task Manager cleanup restores memory baseline"
    )

    # Launch the graphical desktop.

    vm.type("desktop\n")
    time.sleep(2)

    vm.key("f6")
    vm.key("f3")

    vm.type("mem\n")

    wait_for(
        lambda: b"Allocated:" in
        vm.variable("terminal_lines", 7 * 43),
        "Graphical terminal memory report"
    )

    check(True, "Graphical terminal reads real memory statistics")

    vm.key("f4")
    vm.type("12-3\n")

    wait_for(
        lambda: vm.variable("calculation", 24)
        .split(b"\0")[0] == b"9",
        "Calculator result"
    )

    check(True, "Calculator correctly evaluates 12 - 3")

    vm.key("c")
    vm.type("8/0\n")

    wait_for(
        lambda: b"Division by zero" in
        vm.variable("calculation", 24),
        "Division by zero handling"
    )

    check(True, "Calculator rejects division by zero")

    vm.key("c")
    vm.type("12-3\n")

    vm.key("f5")
    vm.key("a")
    vm.key("a")
    vm.key("a")
    vm.key("f")

    wait_for(
        lambda: vm.number("lab_count") == 2,
        "Memory Lab remaining allocations"
    )

    check(
        vm.number("allocated_frames") == baseline + 2,
        "Memory Lab allocates and releases real physical frames"
    )

    screenshot = (
        PART2 / "screenshots/advanced/"
        "10-desktop-applications.png"
    )

    pixels = vm.screenshot(screenshot)

    check(
        len(pixels) == 640 * 480 * 3,
        "640 x 480 pixel graphics output"
    )

    vm.key("f7")

    wait_for(
        lambda: vm.number("allocated_frames") == baseline,
        "Memory Lab automatic cleanup"
    )

    check(True, "Closing Memory Lab releases all demo memory")

    vm.key("f1")
    time.sleep(1)

    check(
        vm.number("front") == 0,
        "Window manager restores Task Manager"
    )

    before = vm.number("packets")

    vm.monitor("mouse_move 20 10")

    wait_for(
        lambda: vm.number("packets") > before,
        "PS/2 mouse packet"
    )

    check(True, "Mouse interrupt and packet processing")


print(f"\nRESULT: {passed} checks passed.")
