# Optimized Hybrid CPU Scheduling Algorithm (RR + SJF + SRTF)

An open-source C++17 reference implementation and comparison suite for an **Optimized Hybrid CPU Scheduling Algorithm** that combines **Round Robin (RR)**, **Shortest Job First (SJF)**, and **Shortest Remaining Time First (SRTF)** using an adaptive **Effective Time Quantum (ETQ)**.

---

## Why This Algorithm?

Traditional CPU scheduling algorithms each carry trade-offs:

- **Round Robin (RR):** Fair time-sharing via a fixed time quantum, but a poorly chosen quantum leads to either excessive context switching (too small) or FCFS-like convoy delays with high Average Waiting Time (AWT) and Average Turnaround Time (ATT) (too large).
- **Shortest Job First (SJF):** Minimizes waiting time for batch jobs, but is non-preemptive and assumes all processes arrive simultaneously.
- **Shortest Remaining Time First (SRTF):** Preemptive SJF, but frequent preemptions on every new arrival can introduce heavy context-switch overhead.

This hybrid approach computes an **Effective Time Quantum (ETQ)** from the workload itself and schedules the shortest remaining arrived process for up to one ETQ at a time—reducing both AWT and ATT compared to standard Round Robin while bounding preemption overhead.

---

## Repository Contents

| File | Description |
| :--- | :--- |
| [`round_robin.cpp`](round_robin.cpp) | Baseline **Round Robin** scheduler (simultaneous arrival at $t = 0$, user-specified time quantum). |
| [`hybrid_rr_sjf.cpp`](hybrid_rr_sjf.cpp) | **Hybrid RR + SJF** scheduler (simultaneous arrival at $t = 0$, sorts by burst time and uses ETQ). |
| [`hybrid_rr_sjf_srtf.cpp`](hybrid_rr_sjf_srtf.cpp) | **Enhanced Hybrid RR + SJF + SRTF** scheduler (dynamic ready-queue ETQ, aging-based starvation prevention, optional exponential averaging burst prediction, and full OS metrics + Gantt chart). |
| [`visualizer.html`](visualizer.html) | **Interactive Browser Visualizer** comparing Enhanced Hybrid against FCFS, SJF, SRTF, and Standard RR with animated Gantt charts and bar charts. |
| [`server.py`](server.py) | **Local C++ Execution Server** (`python server.py`) that compiles and runs the real C++ binaries for `visualizer.html` at `http://localhost:8080`. |
| [`Optimized Hybrid Algorithm using RR, SJF and SRTF.docx`](Optimized%20Hybrid%20Algorithm%20using%20RR,%20SJF%20and%20SRTF.docx) | Project synopsis and specification document. |
| [`Optimized Hybrid Algorithm using RR, SJF and SRTF.pptx`](Optimized%20Hybrid%20Algorithm%20using%20RR,%20SJF%20and%20SRTF.pptx) | Presentation deck with Gantt charts and experimental comparisons. |

---

## How the Hybrid Algorithm Works

### 1. Effective Time Quantum (ETQ)

Given $N$ processes with burst times $BT_1, BT_2, \dots, BT_N$:

$$\text{mean} = \frac{1}{N} \sum_{i=1}^{N} BT_i$$

$$\text{ETQ} = \left\lceil \frac{\text{mean} + \min(BT_i)}{2} \right\rceil$$

### 2. Enhancements in `hybrid_rr_sjf_srtf.cpp`

To address classic SJF/SRTF/RR limitations, the enhanced scheduler adds:
- **Per-Step Dynamic ETQ:** Recomputes $\text{ETQ}$ over only the **currently ready** processes at each scheduling step rather than once at $t = 0$.
- **Aging-Based Starvation Prevention:** Selects the ready process minimizing $\text{score} = \text{rem\_bt} - 0.25 \times \text{wait\_since\_last\_run}$, ensuring long processes cannot be indefinitely starved by continuous short arrivals.
- **Exponential Averaging Burst Prediction (Mode 2):** Estimates future burst times from historical bursts via $\tau_{n+1} = \alpha t_n + (1 - \alpha)\tau_n$.
- **Full OS Metrics & ASCII Gantt Chart:** Reports Completion Time, Waiting Time, Turnaround Time, Response Time, Context Switches, CPU Utilization, Throughput, and an execution timeline.

### 3. Scheduling Flow

```
  [Compute ETQ = ceil((mean + min) / 2)]
                    |
                    v
  [Select arrived, unfinished process with]
  [shortest remaining burst time (tie: FCFS)]
                    |
          +---------+---------+
          |                   |
  rem_bt > ETQ          rem_bt <= ETQ
          |                   |
          v                   v
  Run for ETQ units    Run to completion
  t += ETQ             t += rem_bt
  rem_bt -= ETQ        CT = t, TAT = CT - AT, WT = TAT - BT
          |                   |
          +---------+---------+
                    |
                    v
        [Repeat until all done]
```

*(If no process has arrived by `t`, the scheduler advances `t` directly to the earliest next arrival time.)*

---

## Getting Started

### Prerequisites

Any C++17-compatible compiler (`g++`, `clang++`, or MSVC).

### Build & Run

#### Linux / macOS

```bash
# 1. Baseline Round Robin
g++ -std=c++17 -O2 round_robin.cpp -o round_robin
./round_robin

# 2. Hybrid RR + SJF (simultaneous arrival)
g++ -std=c++17 -O2 hybrid_rr_sjf.cpp -o hybrid_rr_sjf
./hybrid_rr_sjf

# 3. Hybrid RR + SJF + SRTF (dynamic arrival times)
g++ -std=c++17 -O2 hybrid_rr_sjf_srtf.cpp -o hybrid_rr_sjf_srtf
./hybrid_rr_sjf_srtf
```

#### Windows (MinGW / PowerShell)

```powershell
# 1. Baseline Round Robin
g++ -std=c++17 -O2 round_robin.cpp -o round_robin.exe
.\round_robin.exe

# 2. Hybrid RR + SJF (simultaneous arrival)
g++ -std=c++17 -O2 hybrid_rr_sjf.cpp -o hybrid_rr_sjf.exe
.\hybrid_rr_sjf.exe

# 3. Hybrid RR + SJF + SRTF (dynamic arrival times)
g++ -std=c++17 -O2 hybrid_rr_sjf_srtf.cpp -o hybrid_rr_sjf_srtf.exe
.\hybrid_rr_sjf_srtf.exe
```

---

## How to Check & Verify Outputs

### Option 1: Interactive Visualizer (Recommended — Live C++ Execution)

1. Start the local execution server (requires Python 3 and `g++` or `clang++` in `PATH`):
   ```bash
   python server.py
   ```
2. Open **`http://localhost:8080`** in your browser. Confirm the top-right badge reads **`Live C++ Backend (Executing Compiled Binaries)`**.
3. Use the **Workload & Parameters** panel to switch presets (*Case 1*, *Case 2*, *Starvation Stress Test*, or *Randomize*), add/edit processes, or adjust **RR Quantum (Q)**, **Aging Rate**, and **CS Overhead**.
4. Use the **Live CPU Execution Stage** (`Play`, `Prev`, `Step`, and the **Timeline Scrubber**) to watch processes move between *Not Arrived*, *Ready Queue*, *CPU Core*, and *Completed* tick-by-tick.
5. Scroll down to inspect the **Synchronized Gantt Charts**, **Comparison Bar Charts**, **Hybrid Advantage Summary**, and the **Live C++ Binary Terminal Output (`stdout`)** panel.

### Option 2: Direct CLI Verification (Pipe Sample Inputs)

After compiling the executables, you can reproduce the benchmark outputs directly in the terminal:

```bash
# Case 1 — Baseline Round Robin (5 processes, Q=5) -> AWT: 17.60, ATT: 25.00
echo "5 0 15 1 6 2 1 3 4 4 11 5" | ./round_robin

# Case 1 — Hybrid RR + SJF (5 processes, ETQ=5) -> AWT: 11.80, ATT: 19.20
echo "5 0 15 1 6 2 1 3 4 4 11" | ./hybrid_rr_sjf

# Case 2 — Enhanced Hybrid RR + SJF + SRTF (Mode 1, 6 processes) -> AWT: 6.33, ATT: 10.83
echo "1 6 1 5 3 2 4 4 3 7 2 4 8 0 5 1 1 6 2 5" | ./hybrid_rr_sjf_srtf

# Starvation Stress Test (Mode 1, 1 long job BT=30 + 6 short arrivals BT=2) -> AWT: 1.71, ATT: 7.71
echo "1 7 1 30 0 2 2 1 3 2 3 4 2 5 5 2 7 6 2 9 7 2 11" | ./hybrid_rr_sjf_srtf

# Exponential Averaging Burst Prediction (Mode 2, alpha=0.5, 2 processes) -> AWT: 2.50, ATT: 8.50
echo "2 0.5 2 1 10 3 6 4 8 0 2 5 2 4 6 1" | ./hybrid_rr_sjf_srtf
```

*(On Windows PowerShell, use `cmd /c "echo ... | .\hybrid_rr_sjf_srtf.exe"`.)*

---

## Worked Examples & Comparison

### Case 1: Simultaneous Arrival ($t = 0$)

Input: 5 processes with burst times `[15, 6, 1, 4, 11]` (baseline RR quantum = `5`).

| Algorithm | Time Quantum | Avg. Waiting Time | Avg. Turnaround Time | Avg. Response Time |
| :--- | :---: | :---: | :---: | :---: |
| Standard Round Robin (`round_robin.cpp`) | 5 | 17.60 | 25.00 | 8.20 |
| **Hybrid RR + SJF** (`hybrid_rr_sjf.cpp`) | **5 (ETQ)** | **11.80** | **19.20** | **6.20** |

**Result:** **32.95% reduction** in Average Waiting Time, **23.20% reduction** in Average Turnaround Time, and **24.39% reduction** in Average Response Time.

### Case 2: Dynamic Arrival Times

Input: 6 processes:

| Process ID | Arrival Time | Burst Time |
| :---: | :---: | :---: |
| 1 | 3 | 5 |
| 2 | 4 | 4 |
| 3 | 2 | 7 |
| 4 | 0 | 8 |
| 5 | 1 | 1 |
| 6 | 5 | 2 |

| Algorithm | Time Quantum | Avg. Waiting Time | Avg. Turnaround Time | Avg. Response Time | Context Switches |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Enhanced Hybrid RR + SJF + SRTF** (`hybrid_rr_sjf_srtf.cpp`) | **Dynamic ETQ** | **6.33** | **10.83** | **4.00** | **8** |

*(Standard Round Robin with quantum = 3 on the same workload yields ~15.00 AWT / ~18.00 ATT as documented in the presentation slides.)*

---

## Time & Space Complexity

| Implementation | Data Structures | Per-Dispatch Complexity | Overall Time Complexity | Space Complexity |
| :--- | :--- | :---: | :---: | :---: |
| [`round_robin.cpp`](round_robin.cpp) | `std::queue<int>` | $O(1)$ | $O(N + K)$ | $O(N)$ |
| [`hybrid_rr_sjf.cpp`](hybrid_rr_sjf.cpp) | `std::stable_sort` + `std::queue<int>` | $O(1)$ | $O(N \log N + K)$ | $O(N)$ |
| [`hybrid_rr_sjf_srtf.cpp`](hybrid_rr_sjf_srtf.cpp) | Min-heap (`std::priority_queue`) + `std::multiset<int>` + arrival pointer | $O(\log N)$ | $O((N + K) \log N)$ | $O(N)$ |

*Where $N$ is the number of processes and $K$ is the total number of execution slices.*

---

## Comparison with Classic & Market Schedulers

| Algorithm / Scheduler | Domain | Scheduling Basis | Starvation Prevention | Burst Knowledge Required? | Per-Step Complexity |
| :--- | :--- | :--- | :--- | :---: | :---: |
| **Enhanced Hybrid RR+SJF+SRTF** (this repo) | Academic / Batch / Simulation | Dynamic $\text{ETQ} = \lceil(\text{mean}+\min)/2\rceil$ + aging-adjusted SRTF | Yes (aging: `rem_bt - 0.25 * wait`) | Optional (Known or Exponential Averaging) | $O(\log N)$ |
| **FCFS (First-Come, First-Served)** | Batch / Simple queues | Arrival order | Yes | No | $O(1)$ |
| **SJF / SRTF** | Theoretical optimum | Shortest burst / remaining time | No (can starve long jobs) | Yes | $O(\log N)$ |
| **Round Robin (RR)** | Basic time-sharing | Fixed static quantum $Q$ | Yes (circular queue) | No | $O(1)$ |
| **Linux CFS** (v2.6.23–v6.5) | General-purpose OS | Lowest virtual runtime (`vruntime`) | Yes (proportional fair share) | No | $O(\log N)$ RB-tree |
| **Linux EEVDF** (v6.6+) | Modern Linux Desktop & Server | Eligible tasks (`lag >= 0`), earliest virtual deadline | Yes (fair share + latency target) | No (uses requested slice) | $O(\log N)$ RB-tree |
| **Windows MLFQ** | Desktop / Server / Hybrid CPUs | 32 priority tiers + I/O vs. CPU feedback boosts | Yes (Balance Set Manager) | No (runtime heuristics) | $O(1)$ bitmask queues |
| **FreeBSD ULE** | SMP Servers / Networking | Per-CPU run queues + interactivity score | Mostly (sleep/run ratio) | No (runtime heuristics) | $O(1)$ per CPU |
| **RTOS EDF / RMS** | Real-Time / Embedded | Earliest Deadline First / Rate Monotonic | Yes (if utilization $U \le 1$) | Yes (WCET & deadlines) | $O(\log N)$ |

### When to Use Which (Trade-Offs & No-Free-Lunch Principle)
No single CPU scheduling algorithm wins every metric on every workload:
- **SRTF** is mathematically optimal for pure AWT/ATT when burst times are known and context-switch cost is zero, but it can **starve long processes**.
- **SJF / FCFS** achieve the minimum possible context switches (`N - 1`), but suffer from **convoy effects** when short jobs arrive behind long ones.
- **Round Robin (RR)** guarantees fairness without knowing burst times, but suffers from high AWT/ATT and higher context-switch overhead.
- **This Enhanced Hybrid Algorithm** targets the **balanced sweet spot**: near-SRTF waiting/turnaround times, **zero starvation** (via aging), **immunity to convoy effects**, and far fewer context switches than static Round Robin.
- **Production OS Schedulers (Linux EEVDF, Windows MLFQ, FreeBSD ULE)** remain the right choice for general-purpose multi-core operating systems where future CPU burst lengths are unknown and $O(1)$ / $O(\log N)$ per-CPU scalability is required.

---

## Original vs. Enhanced Implementation Comparison

| Aspect | Original (`Program.cpp` / `Program2.cpp`) | Current (`hybrid_rr_sjf.cpp` / `hybrid_rr_sjf_srtf.cpp`) |
| :--- | :--- | :--- |
| **C++ Standard** | Non-standard VLAs (`int bt[n]`) | ISO C++17 (`std::vector`, `std::queue`, `std::priority_queue`, `std::multiset`) |
| **Arrival-Time Math** | `wt[i] = t - bt[i]` (omitted `- arrival_time`) | True OS formulas: `TAT = CT - AT`, `WT = TAT - BT`, plus `Response Time` |
| **CPU Idle Handling** | Incremented `t += quantum` when no process was ready | Jumps directly to `next_arrival` and records `IDLE` in the Gantt chart |
| **ETQ Scope** | Computed once at $t = 0$ over all processes | `hybrid_rr_sjf.cpp`: static ($t=0$); `hybrid_rr_sjf_srtf.cpp`: **dynamic per-step** over ready processes |
| **Starvation Protection** | None (long jobs could starve under continuous short arrivals) | **Aging** (`rem_bt - 0.25 * wait`) guarantees long jobs always complete |
| **Unknown Burst Times** | Required exact burst times up front | Supports **Mode 2 (Exponential Averaging)** for burst-time prediction |
| **Time Complexity** | $O(N^2 + N \cdot \text{rounds})$ / $O(N^3 \cdot \text{steps})$ | **$O(N \log N + K)$** / **$O((N + K) \log N)$** |
| **Case 1 Output** | `ETQ = 5`, AWT `11.80`, ATT `19.20` | **Identical:** `ETQ = 5`, AWT `11.80`, ATT `19.20`, ART `6.20` |
| **Case 2 Output** | Static `ETQ = 3` (fixed static: `7.00` AWT / `11.50` ATT) | **Improved:** Dynamic ETQ gives **AWT `6.33`**, **ATT `10.83`**, **ART `4.00`** |
| **Diagnostics** | Table + AWT + ATT only | Table + Completion/Response Time + **ASCII Gantt Chart** + Context Switches + CPU Utilization + Throughput |

---

## Project Members

- [@Abhishek Arya](https://github.com/Chaplin962)
- [@Abhisek Rana](https://github.com/AbhisekRana)
- [@Abhay Rao](https://github.com/Abhay0912)
