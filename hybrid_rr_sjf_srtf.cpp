/**
 * @file hybrid_rr_sjf_srtf.cpp
 * @brief Enhanced Optimized Hybrid CPU Scheduling Algorithm (RR + SJF + SRTF)
 *        with O((N + K) log N) Min-Heap + Multiset Scheduling, Dynamic Ready-Queue ETQ,
 *        Aging-Based Starvation Prevention, and Exponential Averaging Burst Prediction.
 *
 * Complexity Optimization:
 *   - Uses an arrival-sorted pointer (`next_arrival_idx`) instead of scanning all N processes.
 *   - Uses a time-invariant aging key `key = rem_bt + aging_rate * last_active_time`
 *     in a min-heap (`std::priority_queue`) for O(log N) process selection.
 *   - Tracks `ready_sum` and `std::multiset<int> ready_rem_bts` for O(1) dynamic ETQ
 *     computation (`ceil((mean + min) / 2.0)`) and O(log N) updates.
 *   - Overall Time Complexity: O((N + K) log N), Space Complexity: O(N).
 */

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <queue>
#include <set>
#include <string>
#include <vector>

struct Process {
    int id;
    int arrival_time;
    int burst_time;
    int remaining_time;
    int last_active_time;
    int first_response_time = -1;
    int completion_time = 0;
    int waiting_time = 0;
    int turnaround_time = 0;
    int response_time = 0;
};

struct GanttSlice {
    int process_id;  // -1 indicates CPU idle
    int start_time;
    int end_time;
};

struct ReadyEntry {
    double key;  // rem_bt + aging_rate * last_active_time (time-invariant at any fixed t)
    int arrival_time;
    int index;

    bool operator>(const ReadyEntry& other) const {
        if (std::abs(key - other.key) > 1e-9) {
            return key > other.key;
        }
        if (arrival_time != other.arrival_time) {
            return arrival_time > other.arrival_time;
        }
        return index > other.index;
    }
};

int predictBurstExponentialAveraging(int initial_guess,
                                     const std::vector<int>& past_bursts,
                                     double alpha) {
    double tau = static_cast<double>(initial_guess);
    for (int actual : past_bursts) {
        tau = alpha * static_cast<double>(actual) + (1.0 - alpha) * tau;
    }
    return std::max(1, static_cast<int>(std::round(tau)));
}

void simulateEnhancedHybrid(std::vector<Process>& processes,
                            double aging_rate,
                            std::vector<GanttSlice>& gantt,
                            int& context_switches,
                            int& total_idle_time) {
    std::stable_sort(processes.begin(), processes.end(),
                     [](const Process& a, const Process& b) {
                         return a.arrival_time < b.arrival_time;
                     });

    int n = static_cast<int>(processes.size());
    int next_arrival_idx = 0;
    int completed = 0;
    int current_time = 0;
    int last_pid = -1;
    context_switches = 0;
    total_idle_time = 0;

    std::priority_queue<ReadyEntry, std::vector<ReadyEntry>, std::greater<ReadyEntry>> ready_pq;
    std::multiset<int> ready_rem_bts;
    long long ready_sum = 0;

    auto pushArrivalsUpTo = [&](int t) {
        while (next_arrival_idx < n && processes[next_arrival_idx].arrival_time <= t) {
            const Process& p = processes[next_arrival_idx];
            double key = static_cast<double>(p.remaining_time) +
                         aging_rate * static_cast<double>(p.last_active_time);
            ready_pq.push({key, p.arrival_time, next_arrival_idx});
            ready_rem_bts.insert(p.remaining_time);
            ready_sum += p.remaining_time;
            ++next_arrival_idx;
        }
    };

    while (completed < n) {
        pushArrivalsUpTo(current_time);

        if (ready_pq.empty()) {
            int next_arrival = processes[next_arrival_idx].arrival_time;
            gantt.push_back({-1, current_time, next_arrival});
            total_idle_time += (next_arrival - current_time);
            current_time = next_arrival;
            last_pid = -1;
            continue;
        }

        ReadyEntry top = ready_pq.top();
        ready_pq.pop();
        int selected = top.index;

        if (last_pid != -1 && last_pid != processes[selected].id) {
            ++context_switches;
        }
        last_pid = processes[selected].id;

        if (processes[selected].first_response_time == -1) {
            processes[selected].first_response_time = current_time;
            processes[selected].response_time =
                current_time - processes[selected].arrival_time;
        }

        // O(1) dynamic ETQ from maintained ready_sum and ready_rem_bts minimum
        double mean = static_cast<double>(ready_sum) /
                      static_cast<double>(ready_rem_bts.size());
        int min_rem = *ready_rem_bts.begin();
        int etq = std::max(1, static_cast<int>(std::ceil((mean + min_rem) / 2.0)));

        int slice = std::min(processes[selected].remaining_time, etq);
        int next_end = current_time + slice;

        // Check only upcoming arrivals within (current_time, next_end)
        for (int k = next_arrival_idx;
             k < n && processes[k].arrival_time < next_end; ++k) {
            int rem_at_arrival =
                processes[selected].remaining_time -
                (processes[k].arrival_time - current_time);
            if (processes[k].remaining_time < rem_at_arrival) {
                next_end = processes[k].arrival_time;
                break;
            }
        }

        int executed = next_end - current_time;
        if (!gantt.empty() && gantt.back().process_id == processes[selected].id &&
            gantt.back().end_time == current_time) {
            gantt.back().end_time = next_end;
        } else {
            gantt.push_back({processes[selected].id, current_time, next_end});
        }

        // Update maintained ready structures in O(log N)
        auto it = ready_rem_bts.find(processes[selected].remaining_time);
        if (it != ready_rem_bts.end()) {
            ready_rem_bts.erase(it);
        }
        ready_sum -= executed;

        current_time = next_end;
        processes[selected].remaining_time -= executed;
        processes[selected].last_active_time = current_time;

        if (processes[selected].remaining_time == 0) {
            processes[selected].completion_time = current_time;
            processes[selected].turnaround_time =
                processes[selected].completion_time - processes[selected].arrival_time;
            processes[selected].waiting_time =
                processes[selected].turnaround_time - processes[selected].burst_time;
            ++completed;
        } else {
            ready_rem_bts.insert(processes[selected].remaining_time);
            double new_key = static_cast<double>(processes[selected].remaining_time) +
                             aging_rate * static_cast<double>(processes[selected].last_active_time);
            ready_pq.push({new_key, processes[selected].arrival_time, selected});
        }
    }
}

void printGanttChart(const std::vector<GanttSlice>& gantt) {
    std::cout << "\nGantt Chart:\n ";
    for (const auto& s : gantt) {
        if (s.process_id == -1) {
            std::cout << "| IDLE ";
        } else {
            std::cout << "|  P" << s.process_id << "  ";
        }
    }
    std::cout << "|\n ";

    std::cout << gantt.front().start_time;
    for (const auto& s : gantt) {
        std::string label = (s.process_id == -1)
                                ? " IDLE "
                                : ("  P" + std::to_string(s.process_id) + "  ");
        std::string end_str = std::to_string(s.end_time);
        int pad = static_cast<int>(label.size()) + 1 - static_cast<int>(end_str.size());
        if (pad < 1) {
            pad = 1;
        }
        std::cout << std::string(pad, ' ') << end_str;
    }
    std::cout << "\n";
}

void printResults(const std::vector<Process>& processes,
                  const std::vector<GanttSlice>& gantt,
                  int context_switches,
                  int total_idle_time) {
    double total_wt = 0.0;
    double total_tat = 0.0;
    double total_rt = 0.0;
    int makespan = gantt.empty() ? 0 : gantt.back().end_time;

    std::cout << "\n---------------------------------------------------------------------------------------------------\n"
              << "| PID | Arrival | Burst | Completion | Waiting | Turnaround | Response |\n"
              << "---------------------------------------------------------------------------------------------------\n";

    for (const auto& p : processes) {
        total_wt += p.waiting_time;
        total_tat += p.turnaround_time;
        total_rt += p.response_time;
        std::cout << "| " << std::setw(3) << p.id << " | "
                  << std::setw(7) << p.arrival_time << " | "
                  << std::setw(5) << p.burst_time << " | "
                  << std::setw(10) << p.completion_time << " | "
                  << std::setw(7) << p.waiting_time << " | "
                  << std::setw(10) << p.turnaround_time << " | "
                  << std::setw(8) << p.response_time << " |\n";
    }

    std::cout << "---------------------------------------------------------------------------------------------------\n";
    printGanttChart(gantt);

    double n = static_cast<double>(processes.size());
    double cpu_util = makespan > 0
                          ? (static_cast<double>(makespan - total_idle_time) / makespan) * 100.0
                          : 0.0;
    double throughput = makespan > 0 ? n / static_cast<double>(makespan) : 0.0;

    std::cout << std::fixed << std::setprecision(2)
              << "\nSummary Metrics (Dynamic ETQ + Aging):\n"
              << "  Average Waiting Time    : " << total_wt / n << "\n"
              << "  Average Turnaround Time : " << total_tat / n << "\n"
              << "  Average Response Time   : " << total_rt / n << "\n"
              << "  Context Switches        : " << context_switches << "\n"
              << "  CPU Utilization         : " << cpu_util << "%\n"
              << "  Throughput              : " << throughput << " processes/unit time\n";
}

int main() {
    int mode = 1;
    std::cout << "Select Input Mode (1 = Known Burst Times, 2 = Exponential Averaging Prediction): ";
    if (!(std::cin >> mode) || (mode != 1 && mode != 2)) {
        std::cerr << "Error: Invalid mode. Choose 1 or 2.\n";
        return 1;
    }

    double alpha = 0.5;
    if (mode == 2) {
        std::cout << "Enter smoothing factor alpha (0.0 to 1.0, e.g., 0.5): ";
        if (!(std::cin >> alpha) || alpha < 0.0 || alpha > 1.0) {
            std::cerr << "Error: alpha must be between 0.0 and 1.0.\n";
            return 1;
        }
    }

    int n = 0;
    std::cout << "Enter Number of Processes: ";
    if (!(std::cin >> n) || n <= 0) {
        std::cerr << "Error: Number of processes must be a positive integer.\n";
        return 1;
    }

    std::vector<Process> processes(n);
    for (int i = 0; i < n; ++i) {
        std::cout << "\nEnter Process ID: ";
        std::cin >> processes[i].id;

        if (mode == 1) {
            std::cout << "Enter Burst Time: ";
            std::cin >> processes[i].burst_time;
        } else {
            int tau0 = 0;
            int history_len = 0;
            std::cout << "Enter Initial Burst Estimate (tau_0): ";
            std::cin >> tau0;
            std::cout << "Enter Number of Past Actual Bursts: ";
            std::cin >> history_len;
            std::vector<int> history(std::max(0, history_len));
            for (int h = 0; h < history_len; ++h) {
                std::cout << "  Past Burst " << (h + 1) << ": ";
                std::cin >> history[h];
            }
            processes[i].burst_time =
                predictBurstExponentialAveraging(tau0, history, alpha);
            std::cout << "  -> Predicted Burst Time: " << processes[i].burst_time << "\n";
        }

        if (processes[i].burst_time <= 0) {
            std::cerr << "Error: Burst time must be positive.\n";
            return 1;
        }

        std::cout << "Enter Arrival Time: ";
        std::cin >> processes[i].arrival_time;
        if (processes[i].arrival_time < 0) {
            std::cerr << "Error: Arrival time cannot be negative.\n";
            return 1;
        }

        processes[i].remaining_time = processes[i].burst_time;
        processes[i].last_active_time = processes[i].arrival_time;
    }

    const double aging_rate = 0.25;  // Prevents starvation under continuous short arrivals
    std::vector<GanttSlice> gantt;
    int context_switches = 0;
    int total_idle_time = 0;

    simulateEnhancedHybrid(processes, aging_rate, gantt, context_switches, total_idle_time);
    printResults(processes, gantt, context_switches, total_idle_time);

    return 0;
}
