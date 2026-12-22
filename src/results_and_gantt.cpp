#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "Results.h"
#include "Tui.h"

using namespace std;


// Calculates CT, TAT, and WT from the execution timeline, plus the averages and schedule length.
ScheduleReport calculateResults(const vector<Process>& processes,
                                const vector<Segment>& timeline) {
    if (processes.empty()) {
        throw invalid_argument("There are no processes to calculate results for.");
    }

    unordered_map<string, Process> processById;
    for (const auto& process : processes) {
        if (process.getPID().empty() || process.getPID() == "IDLE")
            throw invalid_argument("Invalid process identifier.");
        if (process.getArrivalTime() < 0 || process.getBurstTime() <= 0)
            throw invalid_argument("Arrival time must be non-negative and burst time must be positive.");
        if (!processById.emplace(process.getPID(), process).second)
            throw invalid_argument("Duplicate process identifier found.");
    }

    unordered_map<string, int> completionTimes;
    unordered_map<string, int> executedTimes;
    int previousEnd = -1;
    string previousProcess;
    unordered_set<string> seen;
    int contextSwitches = 0;

    for (const auto& segment : timeline) {
        if (segment.start < 0 || segment.end <= segment.start)
            throw invalid_argument("A timeline segment has an invalid time range.");
        if (previousEnd >= 0 && segment.start < previousEnd)
            throw invalid_argument("Timeline segments overlap or are not in order.");

        if (segment.pid != "IDLE") {
            const auto it = processById.find(segment.pid);
            if (it == processById.end())
                throw invalid_argument("Gantt chart contains an unregistered process: " + segment.pid);
            if (segment.start < it->second.getArrivalTime())
                throw invalid_argument("A process started before its arrival time: " + segment.pid);

            // A context switch is counted as a direct transition between two different processes.
            // IDLE periods are not counted as a switch between two processes.
            if (!previousProcess.empty() && previousProcess != segment.pid)
                ++contextSwitches;
            previousProcess = segment.pid;
            completionTimes[segment.pid] = segment.end;
            executedTimes[segment.pid] += segment.end - segment.start;
            seen.insert(segment.pid);
        } else {
            previousProcess.clear();
        }
        previousEnd = segment.end;
    }

    ScheduleReport report;
    report.contextSwitches = contextSwitches;
    report.makespan = timeline.empty() ? 0 : timeline.back().end;
    double totalWT = 0.0;
    double totalTAT = 0.0;

    for (const auto& process : processes) {
        const string pid = process.getPID();
        const int arrivalTime = process.getArrivalTime();
        const int burstTime = process.getBurstTime();

        if (!seen.count(pid))
            throw invalid_argument("The process has no execution segment: " + pid);
        if (executedTimes.at(pid) != burstTime)
            throw invalid_argument("Total execution time of the process does not match its Burst Time: " + pid);
        const int completion = completionTimes.at(pid);
        const int turnaround = completion - arrivalTime;
        const int waiting = turnaround - burstTime;
        if (waiting < 0)
            throw invalid_argument("Execution duration in the chart does not match the process duration: " + pid);

        report.results.push_back({process, completion, turnaround, waiting});
        totalWT += waiting;
        totalTAT += turnaround;
    }

    report.averageWaitingTime = totalWT / processes.size();
    report.averageTurnaroundTime = totalTAT / processes.size();
    return report;
}

// Draws the segments in sequence; each box width is roughly proportional to its execution time.
void printGanttChart(const vector<Segment>& timeline) {
    if (timeline.empty()) {
        tui::printInfo("The Gantt chart is empty.");
        return;
    }

    vector<int> widths;
    string borders = "+";
    for (const auto& segment : timeline) {
        const int duration = segment.end - segment.start;
        const int width = max(7, min(30, duration * 3));
        widths.push_back(width);
        borders += string(width, '-') + "+";
    }

    cout << tui::DIM << borders << tui::RESET << '\n';
    for (size_t i = 0; i < timeline.size(); ++i) {
        const string name = timeline[i].pid;
        const int padding = max(0, widths[i] - static_cast<int>(name.size()));
        const int left = padding / 2;
        const int right = padding - left;
        const char* color = tui::colorForPid(name);

        cout << tui::DIM << '|' << tui::RESET;
        if (name == "IDLE") {
            cout << color << string(left, ' ') << name << string(right, ' ') << tui::RESET;
        } else {
            cout << color << tui::BOLD << string(left, ' ') << name << string(right, ' ') << tui::RESET;
        }
    }
    cout << tui::DIM << '|' << tui::RESET << '\n';
    cout << tui::DIM << borders << tui::RESET << '\n';

    cout << tui::BOLD;
    for (size_t i = 0; i < timeline.size(); ++i) {
        cout << left << setw(widths[i] + 1) << timeline[i].start;
    }
    cout << timeline.back().end << tui::RESET << '\n';
}
// Prints the per-process results table, then the averages and scheduling data.
void printResults(const ScheduleReport& report, bool /*showFinalResults*/) {
    cout << "\n" << tui::BOLD << tui::CYAN << left
         << setw(10) << "PID" << setw(8) << "AT"
         << setw(8) << "BT" << setw(8) << "CT"
         << setw(8) << "WT" << setw(8) << "TAT"
         << tui::RESET << '\n';
    cout << tui::DIM << string(50, '-') << tui::RESET << '\n';

    for (const auto& row : report.results) {
        const string pid = row.process.getPID();
        cout << tui::colorForPid(pid) << tui::BOLD << left << setw(10) << pid << tui::RESET
             << setw(8) << row.process.getArrivalTime()
             << setw(8) << row.process.getBurstTime()
             << setw(8) << row.completionTime
             << setw(8) << row.waitingTime
             << setw(8) << row.turnaroundTime << '\n';
    }
    cout << tui::DIM << string(50, '-') << tui::RESET << '\n';
    cout << fixed << setprecision(2)
         << tui::BOLD << "Average WT       = " << tui::RESET << tui::CYAN << report.averageWaitingTime << tui::RESET << '\n'
         << tui::BOLD << "Average TAT      = " << tui::RESET << tui::CYAN << report.averageTurnaroundTime << tui::RESET << '\n'
         << tui::BOLD << "Makespan         = " << tui::RESET << tui::GREEN << report.makespan << tui::RESET << " time units\n"
         << tui::BOLD << "Context switches = " << tui::RESET << tui::GREEN << report.contextSwitches << tui::RESET << '\n';
}

// Tests based on the FCFS example in the project proposal, plus an idle-period test.
// void runTests() {
//     const vector<Process> processes = {
//         {"P1", 0, 5}, {"P2", 2, 3}, {"P3", 1, 5}
//     };
//     const vector<Segment> chart = {
//         {"P1", 0, 5}, {"P3", 5, 10}, {"P2", 10, 13}
//     };
//     const auto report = calculateResults(processes, chart);
//     assert(report.results[0].completionTime == 5);
//     assert(report.results[0].waitingTime == 0);
//     assert(report.results[1].completionTime == 13);
//     assert(report.results[1].waitingTime == 8);
//     assert(report.results[2].turnaroundTime == 9);
//     assert(report.contextSwitches == 2);
//     assert(report.makespan == 13);
//     assert(report.averageWaitingTime > 3.99 && report.averageWaitingTime < 4.01);
//     assert(report.averageTurnaroundTime > 8.32 && report.averageTurnaroundTime < 8.34);

//     const vector<Process> withIdle = {{"P1", 2, 2}};
//     const vector<Segment> idleChart = {{"IDLE", 0, 2}, {"P1", 2, 4}};
//     const auto idleReport = calculateResults(withIdle, idleChart);
//     assert(idleReport.results[0].waitingTime == 0);
//     assert(idleReport.makespan == 4);
//     assert(idleReport.contextSwitches == 0);
// }

#ifndef RESULTS_MODULE_NO_MAIN
// int main() {
//     runTests();
//     cout << "All tests passed.\n\nExample FCFS Gantt chart:\n";
//     const vector<Process> processes = {
//         {"P1", 0, 5}, {"P2", 2, 3}, {"P3", 1, 5}
//     };
//     const vector<Segment> timeline = {
//         {"P1", 0, 5}, {"P3", 5, 10}, {"P2", 10, 13}
//     };
//     printGanttChart(timeline);
//     printResults(calculateResults(processes, timeline));

//     system("pause");
//     return 0;
// }
#endif
