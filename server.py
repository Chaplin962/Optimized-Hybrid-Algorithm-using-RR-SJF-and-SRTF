#!/usr/bin/env python3
"""
Local backend server for the CPU Scheduling Visualizer.
Compiles and actually executes the C++ programs (round_robin.cpp,
hybrid_rr_sjf.cpp, hybrid_rr_sjf_srtf.cpp) via subprocess and returns
their real stdout and parsed metrics to visualizer.html.

Usage:
    python server.py
Then open http://localhost:8080 in your browser.
"""

import http.server
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BUILD_DIR = ROOT / "build"
PORT = int(os.environ.get("PORT", "8080"))
IS_WIN = sys.platform.startswith("win")
EXT = ".exe" if IS_WIN else ""

CPP_TARGETS = {
    "round_robin": ROOT / "round_robin.cpp",
    "hybrid_rr_sjf": ROOT / "hybrid_rr_sjf.cpp",
    "hybrid_rr_sjf_srtf": ROOT / "hybrid_rr_sjf_srtf.cpp",
}


def compile_binaries():
    compiler = shutil.which("g++") or shutil.which("clang++")
    if not compiler:
        raise RuntimeError("No C++ compiler (g++ or clang++) found in PATH.")

    BUILD_DIR.mkdir(exist_ok=True)
    bins = {}
    for name, src in CPP_TARGETS.items():
        out = BUILD_DIR / f"{name}{EXT}"
        if not out.exists() or src.stat().st_mtime > out.stat().st_mtime:
            cmd = [compiler, "-std=c++17", "-O2", str(src), "-o", str(out)]
            res = subprocess.run(cmd, capture_output=True, text=True, check=False)
            if res.returncode != 0:
                raise RuntimeError(f"Failed to compile {src.name}:\n{res.stderr}")
        bins[name] = out
    return bins


def run_cpp(binary: Path, stdin_data: str) -> str:
    res = subprocess.run(
        [str(binary)],
        input=stdin_data,
        capture_output=True,
        text=True,
        timeout=10,
        check=False,
    )
    if res.returncode != 0:
        raise RuntimeError(f"{binary.name} exited with {res.returncode}: {res.stderr}")
    return res.stdout


def parse_cpp_output(name: str, stdout: str) -> dict:
    def extract_float(pattern: str, default: float = 0.0) -> float:
        m = re.search(pattern, stdout)
        return float(m.group(1)) if m else default

    def extract_int(pattern: str, default: int = 0) -> int:
        m = re.search(pattern, stdout)
        return int(m.group(1)) if m else default

    awt = extract_float(r"Average Waiting Time\s*:\s*([0-9.]+)")
    att = extract_float(r"Average Turnaround Time\s*:\s*([0-9.]+)")
    art = extract_float(r"Average Response Time\s*:\s*([0-9.]+)")
    cs = extract_int(r"Context Switches\s*:\s*(\d+)")
    throughput = extract_float(r"Throughput\s*:\s*([0-9.]+)")

    # Parse ASCII Gantt chart lines
    gantt = []
    lines = stdout.splitlines()
    for idx, line in enumerate(lines):
        if line.strip().startswith("Gantt Chart:") and idx + 2 < len(lines):
            blocks_line = lines[idx + 1]
            times_line = lines[idx + 2]
            labels = [b.strip() for b in blocks_line.strip().split("|") if b.strip()]
            times = [int(t) for t in re.findall(r"\d+", times_line)]
            if len(times) == len(labels) + 1:
                for i, lbl in enumerate(labels):
                    pid = -1 if lbl == "IDLE" else int(lbl.lstrip("P"))
                    gantt.append({"pid": pid, "start": times[i], "end": times[i + 1]})
            break

    makespan = gantt[-1]["end"] if gantt else 0
    return {
        "name": name,
        "awt": awt,
        "att": att,
        "art": art,
        "cs": cs,
        "makespan": makespan,
        "throughput": throughput,
        "gantt": gantt,
        "raw_stdout": stdout,
    }


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def do_GET(self):
        if self.path == "/" or self.path == "/index.html":
            self.path = "/visualizer.html"
        elif self.path == "/api/health":
            self._send_json(200, {"status": "ok", "backend": "cpp"})
            return
        super().do_GET()

    def do_POST(self):
        if self.path != "/api/run":
            self._send_json(404, {"error": "Not found"})
            return

        try:
            length = int(self.headers.get("Content-Length", "0"))
            payload = json.loads(self.rfile.read(length).decode("utf-8"))
            procs = payload.get("processes", [])
            quantum = int(payload.get("rrQuantum", 3))
            if not procs:
                self._send_json(400, {"error": "No processes provided"})
                return

            bins = compile_binaries()
            n = len(procs)
            all_zero_at = all(int(p["at"]) == 0 for p in procs)

            # 1. Run Enhanced Hybrid (hybrid_rr_sjf_srtf.cpp) - Mode 1
            srtf_tokens = ["1", str(n)]
            for p in procs:
                srtf_tokens.extend([str(p["id"]), str(p["bt"]), str(p["at"])])
            srtf_out = run_cpp(bins["hybrid_rr_sjf_srtf"], " ".join(srtf_tokens) + "\n")
            results = [
                parse_cpp_output("Enhanced Hybrid (C++ Binary)", srtf_out)
            ]

            # 2. Run Round Robin & Hybrid RR+SJF C++ binaries when all arrivals == 0,
            #    or run them on burst times as simultaneous-arrival baseline
            if all_zero_at:
                rr_tokens = [str(n)]
                for p in procs:
                    rr_tokens.extend([str(p["id"]), str(p["bt"])])
                rr_tokens.append(str(quantum))
                rr_out = run_cpp(bins["round_robin"], " ".join(rr_tokens) + "\n")
                results.append(parse_cpp_output(f"Round Robin Q={quantum} (C++ Binary)", rr_out))

                sjf_tokens = [str(n)]
                for p in procs:
                    sjf_tokens.extend([str(p["id"]), str(p["bt"])])
                sjf_out = run_cpp(bins["hybrid_rr_sjf"], " ".join(sjf_tokens) + "\n")
                results.append(parse_cpp_output("Hybrid RR+SJF (C++ Binary)", sjf_out))

            self._send_json(200, {
                "backend": "cpp",
                "all_zero_at": all_zero_at,
                "cpp_results": results,
            })
        except Exception as exc:
            self._send_json(500, {"error": str(exc)})

    def _send_json(self, status: int, data: dict):
        body = json.dumps(data).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, format, *args):
        pass  # Keep console clean


if __name__ == "__main__":
    bins = compile_binaries()
    print(f"Compiled C++ binaries in {BUILD_DIR}: {', '.join(bins.keys())}")
    server = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    print(f"Visualizer running at http://localhost:{PORT} (executing real C++ binaries)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")
