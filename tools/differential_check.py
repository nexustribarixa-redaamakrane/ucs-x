#!/usr/bin/env python3
"""Randomized differential check: UCS-X C implementation vs. the Perl oracle.

Requires a built ucsxconv (build/main/ucsxconv.exe) and perl.

Usage: python tools/differential_check.py [count-per-space] [seed]
"""

from __future__ import annotations

import pathlib
import random
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ORACLE = ROOT / "tools" / "oracle" / "convert.pl"
CLI = ROOT / "build" / "main" / "ucsxconv.exe"

SPACES = {
    "M": ("-m", "-6", 0x10FFFF),
    "G": ("-g", "-8", 0x7FFFFFFF),
    "E": ("-e", "-16", 0x7FFFFFFFFFFFFFFF),
    "INF": ("-i", "-128", None),
}

LINE = re.compile(r"^(UTF[^\r\n=]*?)\s*=\s*(.*?)\s*$", re.MULTILINE)


def strip_ansi(text: str) -> str:
    return re.sub(r"\x1b\[[0-9;]*m", "", text)


def oracle(flag: str, value: str) -> dict[str, str]:
    proc = subprocess.run(["perl", str(ORACLE), flag, "U+" + value.zfill(4)],
                          capture_output=True, text=True, cwd=ROOT)
    text = strip_ansi(proc.stdout)
    if "Invalid input" in text:
        raise RuntimeError(f"oracle rejected {flag} U+{value}")
    return {name: payload for name, payload in LINE.findall(text)}


def cli(space_flag: str, value: str) -> dict[str, str]:
    proc = subprocess.run([str(CLI), space_flag, "U+" + value],
                          capture_output=True, text=True, cwd=ROOT)
    if proc.returncode != 0:
        raise RuntimeError(f"ucsxconv failed for {space_flag} U+{value}: {proc.stderr}")
    return {name: payload for name, payload in LINE.findall(proc.stdout)}


def random_value(rng: random.Random, maximum: int | None) -> str:
    if maximum is not None:
        while True:
            v = rng.randrange(0, maximum + 1)
            if not (0xD800 <= v <= 0xDFFF):
                return format(v, "X")
    length = rng.randrange(1, 129)
    digits = "".join(rng.choice("0123456789ABCDEF") for _ in range(length))
    if length == 128 and digits[0] not in "1234567":
        digits = rng.choice("1234567") + digits[1:]
    if length <= 4 and 0xD800 <= int(digits, 16) <= 0xDFFF:
        return "E000"
    return digits.lstrip("0") or "0"


def main() -> int:
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 40
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20261217
    rng = random.Random(seed)
    failures = 0
    checks = 0
    for name, (space_flag, oracle_flag, maximum) in SPACES.items():
        for _ in range(count):
            value = random_value(rng, maximum)
            expected = oracle(oracle_flag, value)
            actual = cli(space_flag, value)
            for form in ("8", "16", "32"):
                key = next(k for k in expected if k.endswith("-" + form))
                checks += 1
                if expected[key] != actual.get(key):
                    failures += 1
                    print(f"MISMATCH space={name} U+{value} form={form}: "
                          f"oracle={expected[key]} cli={actual.get(key)}")
    print(f"differential: {checks - failures} of {checks} codes matched "
          f"({count} values per space, seed {seed})")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
