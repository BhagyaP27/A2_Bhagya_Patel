#!/usr/bin/env python3
"""Collect the Part 2-A data: run ./sync_benchmark RUNS times per configuration,
check correctness each time, and print the median elapsed_ms plus system info.

Usage (from the directory containing ./sync_benchmark):
    python3 bench_median.py # 5 runs per configuration (the handout's minimum)
    python3 bench_median.py --runs 9 # more runs = steadier median
"""
import argparse, platform, statistics, subprocess, os

def sysctl(name):
    try:
        out = subprocess.run(["sysctl", "-n", name], capture_output=True, text=True, check=True).stdout.strip()
        return out or None
    except (OSError, subprocess.CalledProcessError):
        return None

def cpu_model():
    if platform.system() == "Darwin":                      # macOS (Intel or Apple Silicon)
        model = sysctl("machdep.cpu.brand_string") or platform.processor() or "unknown"
        perf, eff = sysctl("hw.perflevel0.logicalcpu"), sysctl("hw.perflevel1.logicalcpu")
        if perf and eff:                                   # Apple Silicon: performance + efficiency cores
            model += f"  [{perf} performance + {eff} efficiency logical CPUs]"
        return model
    try:
        with open("/proc/cpuinfo") as f:
            for line in f:
                if line.lower().startswith("model name"):
                    return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.processor() or "unknown"

def os_name():
    if platform.system() == "Darwin":
        try:
            ver = subprocess.run(["sw_vers", "-productVersion"], capture_output=True, text=True, check=True).stdout.strip()
        except (OSError, subprocess.CalledProcessError):
            ver = platform.mac_ver()[0]
        return f"macOS {ver} (kernel Darwin {platform.release()})"
    try:
        with open("/etc/os-release") as f:
            info = dict(l.strip().split("=", 1) for l in f if "=" in l)
        name = info.get("PRETTY_NAME", "").strip('"')
    except OSError:
        name = platform.system()
    release = platform.release()
    wsl = " (WSL)" if "microsoft" in release.lower() else ""
    return f"{name}, kernel {release}{wsl}"

def run_once(primitive, threads, iterations):
    out = subprocess.run(["./sync_benchmark", "--primitive", primitive, "--threads", str(threads),
                          "--iterations", str(iterations)], capture_output=True, text=True, check=True).stdout
    row = out.strip().splitlines()[-1].split(",")
    _, _, _, elapsed, expected, observed, errors = row
    if expected != observed or errors != "0":
        raise SystemExit(f"INCORRECT RESULT (expected={expected} observed={observed} errors={errors}) "
                         f"for {primitive} x{threads}: fix the implementation before timing it")
    return float(elapsed)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", type=int, default=5)
    ap.add_argument("--iterations", type=int, default=10000)
    a = ap.parse_args()
    if a.runs < 5:
        raise SystemExit("the handout requires at least 5 runs per configuration")
    print(f"CPU model: {cpu_model()}")
    print(f"Logical CPUs: {os.cpu_count()}")
    print(f"OS: {os_name()}")
    print()
    print(f"{'Primitive':<10} {'Threads':>7} {'Iter/thread':>12} {'Runs':>5} {'Median elapsed_ms':>18}   all runs")
    for primitive, label in (("spin", "Spinlock"), ("semaphore", "Semaphore")):
        for threads in (1, 8):
            times = [run_once(primitive, threads, a.iterations) for _ in range(a.runs)]
            med = statistics.median(times)
            print(f"{label:<10} {threads:>7} {a.iterations:>12,} {a.runs:>5} {med:>18.3f}   "
                  + " ".join(f"{t:.3f}" for t in times))

if __name__ == "__main__":
    main()