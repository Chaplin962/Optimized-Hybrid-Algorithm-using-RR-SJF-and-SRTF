/**
 * @file hybrid_rr_sjf.cpp
 * @brief Optimized Hybrid CPU Scheduling Algorithm combining Round Robin (RR)
 *        and Shortest Job First (SJF) for simultaneous arrivals (t = 0),
 *        using O(N log N) sorting and O(1) queue-based dispatch.
 *
 * Time Complexity: O(N log N + K), where K = total execution slices.
 * Space Complexity: O(N).
 */

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

struct Process {
    int id;
    int burst_time;
    int remaining_time;
    int first_response_time = -1;
    int completion_time = 0;
    int waiting_time = 0;
    int turnaround_time = 0;
    int response_time = 0;
};

struct GanttSlice {
    int process_id;
    int start_time;
    int end_time;
};

int computeEffectiveTimeQuantum(const std::vector<Process>& processes) {
    double sum = 0.0;
    int min_bt = processes[0].burst_time;

    for (const auto& p : processes) {
        sum += p.burst_time;
        if (p.burst_time < min_bt) {
            min_bt = p.burst_time;
        }
    }

    double mean = sum / static_cast<double>(processes.size());
    double etq = (mean + static_cast<double>(min_bt)) / 2.0;
    return std::max(1, static_cast<int>(std::ceil(etq)));
}

void simulateHybridRRSJF(std::vector<Process>& processes,
                         int quantum,
                         std::vector<GanttSlice>& gantt,
                         int& context_switches) {
    // Arrange ready queue in ascending order of burst time (SJF)
    std::stable_sort(processes.begin(), processes.end(),
                     [](const Process& a, const Process& b) {
                         return a.burst_time < b.burst_time;
                     });

    int n = static_cast<int>(processes.size());
    std::queue<int> ready_queue;
    for (int i = 0; i < n; ++i) {
        ready_queue.push(i);
    }

    int current_time = 0;
    int last_pid = -1;
    context_switches = 0;

    while (!ready_queue.empty()) {
        int idx = ready_queue.front();
        ready_queue.pop();

        if (last_pid != -1 && last_pid != processes[idx].id) {
            ++context_switches;
        }
        last_pid = processes[idx].id;

        if (processes[idx].first_response_time == -1) {
            processes[idx].first_response_time = current_time;
            processes[idx].response_time = current_time;
        }

        int slice = std::min(processes[idx].remaining_time, quantum);
        gantt.push_back({processes[idx].id, current_time, current_time + slice});
        current_time += slice;
        processes[idx].remaining_time -= slice;

        if (processes[idx].remaining_time > 0) {
            ready_queue.push(idx);
        } else {
            processes[idx].completion_time = current_time;
            processes[idx].turnaround_time = current_time;
            processes[idx].waiting_time =
                processes[idx].turnaround_time - processes[idx].burst_time;
        }
    }
}

void printGanttChart(const std::vector<GanttSlice>& gantt) {
    std::cout << "\nGantt Chart:\n ";
    for (const auto& s : gantt) {
        std::cout << "|  P" << s.process_id << "  ";
    }
    std::cout << "|\n ";

    std::cout << gantt.front().start_time;
    for (const auto& s : gantt) {
        std::string label = "  P" + std::to_string(s.process_id) + "  ";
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
                  int quantum,
                  const std::vector<GanttSlice>& gantt,
                  int context_switches) {
    double total_wt = 0.0;
    double total_tat = 0.0;
    double total_rt = 0.0;
    int makespan = gantt.empty() ? 0 : gantt.back().end_time;

    std::cout << "\n---------------------------------------------------------------------------------\n"
              << "| PID | Burst | Completion | Waiting | Turnaround | Response |\n"
              << "---------------------------------------------------------------------------------\n";

    for (const auto& p : processes) {
        total_wt += p.waiting_time;
        total_tat += p.turnaround_time;
        total_rt += p.response_time;
        std::cout << "| " << std::setw(3) << p.id << " | "
                  << std::setw(5) << p.burst_time << " | "
                  << std::setw(10) << p.completion_time << " | "
                  << std::setw(7) << p.waiting_time << " | "
                  << std::setw(10) << p.turnaround_time << " | "
                  << std::setw(8) << p.response_time << " |\n";
    }

    std::cout << "---------------------------------------------------------------------------------\n";
    printGanttChart(gantt);

    double n = static_cast<double>(processes.size());
    double throughput = makespan > 0 ? n / static_cast<double>(makespan) : 0.0;

    std::cout << std::fixed << std::setprecision(2)
              << "\nSummary Metrics (Hybrid RR + SJF):\n"
              << "  Effective Time Quantum  : " << quantum << "\n"
              << "  Average Waiting Time    : " << total_wt / n << "\n"
              << "  Average Turnaround Time : " << total_tat / n << "\n"
              << "  Average Response Time   : " << total_rt / n << "\n"
              << "  Context Switches        : " << context_switches << "\n"
              << "  CPU Utilization         : 100.00%\n"
              << "  Throughput              : " << throughput << " processes/unit time\n";
}

int main() {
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
        std::cout << "Enter Burst Time: ";
        std::cin >> processes[i].burst_time;
        if (processes[i].burst_time <= 0) {
            std::cerr << "Error: Burst time must be positive.\n";
            return 1;
        }
        processes[i].remaining_time = processes[i].burst_time;
    }

    int quantum = computeEffectiveTimeQuantum(processes);
    std::vector<GanttSlice> gantt;
    int context_switches = 0;
    simulateHybridRRSJF(processes, quantum, gantt, context_switches);
    printResults(processes, quantum, gantt, context_switches);

    return 0;
}
