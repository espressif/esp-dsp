#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

"""Build, flash and score the Unity example on the connected ESP32-P4."""

from __future__ import annotations

import argparse
import json
import math
import os
import re
import subprocess
import sys
import time
from pathlib import Path

import serial

from config import Config

START_RE = re.compile(r"BENCH_START cases=(\d+)(?:\s+(.*))?$")
CASE_RE = re.compile(r"CASE\s+(\S+)\s+(pass|fail)(?:\s+(.*))?$")
DONE_RE = re.compile(r"BENCH_DONE cases=(\d+)\s+fails=(\d+)")
UNITY_SUMMARY_RE = re.compile(r"\d+\s+Tests\s+(\d+)\s+Failures")
PANIC_RE = re.compile(
    r"Guru Meditation|abort\(\) was called|assert failed|Stack smashing|"
    r"Brownout detector|rst:.*RTC_SW_SYS|rst:.*TG\dWDT"
)
BUILD_ERR_RE = re.compile(
    r"error:|Error |FAILED:|fatal error|undefined reference"
)
RUN_TIMEOUT_S = 120


def log(message: str) -> None:
    print(f"[eval] {message}", file=sys.stderr, flush=True)


def parse_kv(text: str | None) -> dict[str, str]:
    return dict(item.split("=", 1) for item in (text or "").split()
                if "=" in item)


def idf(cfg: Config, *args: str) -> subprocess.CompletedProcess[str]:
    env = os.environ.copy()
    return subprocess.run(
        ["idf.py", *args],
        cwd=cfg.app_dir,
        capture_output=True,
        text=True,
        env=env,
    )


def build(cfg: Config) -> str | None:
    log(f"building {cfg.app_dir}")
    result = idf(cfg, "build")
    if result.returncode == 0:
        return None
    lines = [line for line in (result.stdout + result.stderr).splitlines()
             if BUILD_ERR_RE.search(line)]
    return "\n".join(lines[:40]) or f"idf.py build exited {result.returncode}"


def resolve_port(cfg: Config) -> str:
    if cfg.port:
        return cfg.port
    if os.environ.get("ESPPORT"):
        return os.environ["ESPPORT"]
    raise SystemExit("[eval] board.port or ESPPORT is required")


def flash(cfg: Config, port: str) -> str | None:
    log(f"flashing {port}")
    result = idf(cfg, "-p", port, "flash")
    if result.returncode == 0:
        return None
    tail = "\n".join((result.stdout + result.stderr).splitlines()[-20:])
    return f"idf.py flash exited {result.returncode}:\n{tail}"


def capture(port: str) -> tuple[dict, dict, str | None]:
    """Run all Unity tests and capture one BENCH protocol block."""
    serial_port = serial.Serial()
    serial_port.port = port
    serial_port.baudrate = 115200
    serial_port.timeout = 1
    serial_port.dtr = False
    serial_port.rts = False
    serial_port.open()
    serial_port.reset_input_buffer()

    bench_info: dict = {}
    cases: dict = {}
    done_seen = False
    buffer = b""
    sent = False
    menu_seen = False
    opened_at = time.monotonic()
    saw_output = False
    unity_failures = 0
    deadline = time.monotonic() + RUN_TIMEOUT_S
    try:
        while time.monotonic() < deadline:
            if not sent and (menu_seen or time.monotonic() - opened_at > 4):
                serial_port.write(b"*\r\n")
                sent = True
            chunk = serial_port.read(512)
            if chunk:
                saw_output = True
                buffer += chunk
            while b"\n" in buffer:
                raw, _, buffer = buffer.partition(b"\n")
                line = raw.decode("utf-8", errors="replace").strip()
                if "Press ENTER to see the list of tests." in line:
                    menu_seen = True
                if done_seen and line.startswith("Enter next test"):
                    return bench_info, cases, None
                if PANIC_RE.search(line):
                    return bench_info, cases, f"panic: {line}"
                if match := UNITY_SUMMARY_RE.search(line):
                    unity_failures = int(match.group(1))
                if match := START_RE.search(line):
                    bench_info.update(parse_kv(match.group(2)))
                elif match := CASE_RE.search(line):
                    values = parse_kv(match.group(3))
                    case = {"pass": match.group(2) == "pass"}
                    for key in ("cycles", "old", "new", "min", "med"):
                        if key in values:
                            case[key] = int(float(values[key]))
                    if "ratio" in values:
                        case["ratio"] = float(values["ratio"])
                    if "reason" in values:
                        case["reason"] = values["reason"]
                    cases[match.group(1)] = case
                elif match := DONE_RE.search(line):
                    if int(match.group(2)) or unity_failures:
                        return bench_info, cases, "Unity test failure"
                    done_seen = True
        if not saw_output:
            return bench_info, cases, "no serial output"
        return bench_info, cases, "timeout waiting for BENCH_DONE"
    finally:
        serial_port.close()


def target(cfg: Config) -> str:
    description = cfg.app_dir / "build" / "project_description.json"
    try:
        return json.loads(description.read_text()).get("target", cfg.target)
    except (OSError, json.JSONDecodeError):
        return cfg.target


def case_cycles(case: dict | None) -> int | None:
    """Cycle count printed by one performance test."""
    if not case or not case.get("pass") or "cycles" not in case:
        return None
    return int(case["cycles"])


def compare(cfg: Config, cases: dict, baseline: dict) -> tuple[dict, list[str]]:
    """Pair each original function with its suffixed copy.

    Both tests print only cycles. The coefficient is the stored baseline
    divided by the new test's cycles.
    """
    comparisons = {}
    missing = []
    for name, base in baseline.get("cases", {}).items():
        new_name = f"{name}{cfg.suffix}"
        cycles = case_cycles(cases.get(new_name))
        old = base.get("old")
        if cycles is None or not old or cycles <= 0:
            missing.append(new_name)
            continue
        comparisons[name] = {
            "old": old,
            "new": cycles,
            "ratio": old / cycles,
        }
    return comparisons, missing


def run(cfg: Config, write_baseline: bool = False) -> dict:
    cfg.prepare_state()
    if error := build(cfg):
        return {"status": "build_error", "reason": error}
    try:
        port = resolve_port(cfg)
    except SystemExit as error:
        return {"status": "infra_error", "reason": str(error)}
    if error := flash(cfg, port):
        return {"status": "infra_error", "reason": error}

    log("running all Unity tests")
    info, cases, reason = capture(port)
    result = {
        "status": "ok",
        "target": target(cfg),
        "bench_info": info,
        "cases": cases,
    }
    if reason:
        result["status"] = "infra_error" if reason == "no serial output" else "incorrect"
        result["reason"] = reason
        return result

    failed = [name for name, case in cases.items() if not case["pass"]]
    if failed:
        return {**result, "status": "incorrect",
                "reason": f"failed cases: {', '.join(failed)}"}

    names = [target["function"] for target in cfg.targets]
    if write_baseline:
        baseline_cases = {}
        missing = []
        for name in names:
            cycles = case_cycles(cases.get(name))
            if cycles is None or cycles <= 0:
                missing.append(name)
                continue
            baseline_cases[name] = {"old": cycles}
        if missing:
            return {**result, "status": "config_error",
                    "reason": "baseline run must report cycles for: "
                    + ", ".join(missing)}
        baseline = {"target": result["target"], "cases": baseline_cases}
        cfg.baseline_path.write_text(json.dumps(baseline, indent=1) + "\n")
        result["score"] = 1.0
        log(f"baseline written to {cfg.baseline_path}")
        return result

    try:
        baseline = json.loads(cfg.baseline_path.read_text())
    except (OSError, json.JSONDecodeError) as error:
        return {**result, "status": "config_error",
                "reason": f"cannot read baseline: {error}"}

    comparisons, missing = compare(cfg, cases, baseline)
    if missing or not comparisons:
        return {**result, "status": "incorrect",
                "reason": "missing cycles for: " + ", ".join(missing)}
    for name, item in comparisons.items():
        log(f"{name}: old={item['old']} new={item['new']} "
            f"ratio={item['ratio']:.4f}")
    score = math.exp(sum(math.log(item["ratio"]) for item in comparisons.values())
                     / len(comparisons))
    result["score"] = round(score, 4)
    result["comparisons"] = {
        name: {"old": item["old"], "new": item["new"],
               "ratio": round(item["ratio"], 4)}
        for name, item in comparisons.items()
    }
    return result


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default="autoresearch.toml")
    parser.add_argument("--write-baseline", action="store_true")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    result = run(Config(args.config), args.write_baseline)
    log(f"status={result['status']}"
        + (f" score={result['score']}" if "score" in result else "")
        + (f" reason={result['reason']}" if "reason" in result else ""))
    if args.json:
        print(json.dumps(result, indent=1))
    raise SystemExit(0 if result["status"] == "ok" else 1)


if __name__ == "__main__":
    main()
