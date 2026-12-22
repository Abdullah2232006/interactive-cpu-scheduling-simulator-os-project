# Codebase Notes: `src/Results.h` (header for `results_and_gantt.cpp`)

*(Note: There is no `results_and_gantt.h` file — the actual header for `results_and_gantt.cpp` is [Results.h](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/Results.h).)*

## Full Code (Lines 1–42)

```cpp
// Results.h — واجهة وحدة النتائج على نفس أنواع الريبو (Process.h + Scheduler.h)
// دي الواجهة المشتركة اللي بيربط الـ CLI بوحدة الحساب والرسم بدون أي تعارض أنواع.
#ifndef RESULTS_H
#define RESULTS_H

#include "Process.h"
#include "Scheduler.h"
#include <vector>

using namespace std;

// نتيجة عملية واحدة: نفس العملية + الأزمنة المحسوبة من الـ timeline
struct ProcessResult {
    Process process;
    int completionTime;      // CT
    int turnaroundTime;      // TAT = CT - AT
    int waitingTime;         // WT  = TAT - BT
};

// تقرير جدولة كامل: جدول النتائج + المتوسطات + طول الجدولة + عدد المقاطعات
struct ScheduleReport {
    vector<ProcessResult> results;
    double averageWaitingTime = 0.0;
    double averageTurnaroundTime = 0.0;
    int makespan = 0;
    int contextSwitches = 0;
};

// بيحسب CT/TAT/WT من الـ timeline مع التحقق من سلامة الجدولة (بيرمي exception لو في تضارب)
ScheduleReport calculateResults(const vector<Process>& processes,
                                const vector<Segment>& timeline);

// بيرسم الـ Gantt chart النصي (عرض المربع متناسب مع مدة القطعة)
void printGanttChart(const vector<Segment>& timeline);

// بيطبع جدول النتائج + المتوسطات + Makespan + Context switches
void printResults(const ScheduleReport& report, bool showFinalResults = true);

// الاختبارات المدمجة (مثال FCFS من دليل المشروع + حالة IDLE)
// void runTests();

#endif
```

### Purpose
Shared contract connecting `schedulingInterface.cpp` to `results_and_gantt.cpp` using the repo's exact `Process` and `Segment` types (no duplicate structs).

### Line-by-Line
- `#ifndef RESULTS_H` / `#define RESULTS_H` / `#endif` — Include guard.
- `struct ProcessResult` — Holds one process plus its 3 calculated OS metrics:
  - `CT` = Completion Time (when it finished).
  - `TAT = CT - AT` = Turnaround Time (total time from arrival to finish).
  - `WT = TAT - BT` = Waiting Time (time spent waiting in the ready queue).
- `struct ScheduleReport` — Holds the entire simulation report: the `results` vector, `averageWaitingTime`, `averageTurnaroundTime`, `makespan` (total schedule end time), and `contextSwitches`.
- Declares the 3 functions implemented in `results_and_gantt.cpp`: `calculateResults()`, `printGanttChart()`, and `printResults()`.

### Syntax Note
- **Default argument `bool showFinalResults = true`:** Declared **only** in `Results.h` (not repeated in `results_and_gantt.cpp`, because C++ forbids repeating a default argument in both the declaration and definition).

---
---

# Codebase Notes: `src/results_and_gantt.cpp`

Complete, line-by-line walkthrough of all active code in [results_and_gantt.cpp](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/results_and_gantt.cpp) (lines 1–145). *(Lines 147–190 are commented-out unit tests and a standalone `main()` from earlier development.)*

## 1. Includes (Lines 1–13)

```cpp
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

using namespace std;
```

### Key New Headers
- `<unordered_map>` — Hash map (like Java's `HashMap<K, V>`), used for $O(1)$ lookup by PID.
- `<unordered_set>` — Hash set (like Java's `HashSet<T>`), used to record which PIDs ran.
- `<iomanip>` — Provides `left`, `setw()`, `fixed`, and `setprecision()` for aligned tables and decimal formatting.
- `<algorithm>` — Provides `min()` and `max()`.

---

## 2. `calculateResults()` — Part A: Validate Processes (Lines 16–31)

```cpp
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
```

### Purpose
Builds a lookup map `processById` (`"P1" -> Process`) while checking that no PID is empty, `"IDLE"`, or duplicated, and that arrival/burst times are valid.

### Syntax Note
- **`processById.emplace(key, value).second`:**
  - `.emplace()` tries to insert `(key, value)` into the hash map and returns a `pair<iterator, bool>`.
  - `.second` is a `bool`: `true` if inserted, `false` if that key **already existed** (duplicate PID!).

---

## 3. `calculateResults()` — Part B: Walk Timeline & Count Context Switches (Lines 33–65)

```cpp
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
```

### Purpose
Scans every `Segment` on the timeline to:
1. Verify segments are valid, ordered, and don't overlap.
2. Verify each process exists and didn't start before its arrival time.
3. Track each process's **last end time** (`completionTimes`) and **total time executed** (`executedTimes`).
4. Count **context switches** — a direct transition from one process to a *different* process (going through `"IDLE"` clears `previousProcess`, so `P1 -> IDLE -> P2` is **not** counted as a context switch here).

### Syntax Notes
- **`processById.find(key)`** — Returns an iterator pointing to the `(key, value)` pair, or `processById.end()` if not found.
- **`it->second`** — Dereferences the iterator's value (`Process`); `it->first` would be the key (`string`).
- **`executedTimes[pid] += ...`** — If `pid` isn't in the map yet, `[]` automatically creates it with value `0` before adding.
- **`previousProcess.clear()`** — Empties the string (sets it to `""`).

---

## 4. `calculateResults()` — Part C: Compute CT, TAT, WT & Averages (Lines 67–96)

```cpp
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
```

### Purpose
Verifies every process ran for its full burst time, computes the OS formulas (`CT`, `TAT = CT - AT`, `WT = TAT - BT`), averages them, and returns the `ScheduleReport`.

### Syntax Notes
- **`executedTimes.at(pid)`** — Like `[]`, except safer for reading: throws an exception if the key is missing instead of silently inserting `0`.
- **`seen.count(pid)`** — Returns `1` if `pid` is in the set, `0` otherwise.
- **`double totalWT = 0.0;`** — Using `double` ensures `totalWT / processes.size()` performs **floating-point division** (not truncated integer division!).

---

## 5. `printGanttChart()` (Lines 98–125)

```cpp
// Draws the segments in sequence; each box width is roughly proportional to its execution time.
void printGanttChart(const vector<Segment>& timeline) {
    if (timeline.empty()) {
        cout << "The Gantt chart is empty.\n";
        return;
    }

    vector<int> widths;
    string borders = "+";
    string labels = "|";
    for (const auto& segment : timeline) {
        const int duration = segment.end - segment.start;
        const int width = max(7, min(30, duration * 3));
        widths.push_back(width);
        borders += string(width, '-') + "+";
        const string name = segment.pid;
        const int padding = max(0, width - static_cast<int>(name.size()));
        const int left = padding / 2;
        const int right = padding - left;
        labels += string(left, ' ') + name + string(right, ' ') + "|";
    }

    cout << borders << '\n' << labels << '\n' << borders << '\n';
    for (size_t i = 0; i < timeline.size(); ++i) {
    cout << left << setw(widths[i] + 1) << timeline[i].start;
}
cout << timeline.back().end << '\n';
}
```

### Purpose
Draws a proportional ASCII Gantt chart with centered PID labels and timestamps aligned directly beneath each `+` border.

### Line-by-Line Highlights
- `const int width = max(7, min(30, duration * 3));` — Box width scales as `duration * 3`, clamped between **7** (min so `"IDLE"` fits) and **30** (max so huge bursts don't wrap the screen).
- `left = padding / 2; right = padding - left;` — Splits extra spaces evenly to center the PID name inside its box.
- `setw(widths[i] + 1)` — Prints each start timestamp padded to `box width + 1` (the `+` character), so every number lines up right under its vertical border `|`.
- `cout << timeline.back().end << '\n';` — Prints the final ending timestamp under the last `+`.

### Syntax Note
- **`left` & `setw(n)`** (from `<iomanip>`): Left-aligns the next printed value inside a field of width `n` (padded with spaces on the right). `setw()` applies **only to the very next `<<` item**, whereas `left` stays active until changed.

---

## 6. `printResults()` (Lines 126–145)

```cpp
// Prints the per-process results table, then the averages and scheduling data.
void printResults(const ScheduleReport& report, bool /*showFinalResults*/) {
    cout << "\n" << left
         << setw(10) << "PID" << setw(8) << "AT"
         << setw(8) << "BT" << setw(8) << "CT"
         << setw(8) << "WT" << setw(8) << "TAT" << '\n';
    for (const auto& row : report.results) {
        cout << setw(10) << row.process.getPID()
             << setw(8) << row.process.getArrivalTime()
             << setw(8) << row.process.getBurstTime()
             << setw(8) << row.completionTime
             << setw(8) << row.waitingTime
             << setw(8) << row.turnaroundTime << '\n';
    }
    cout << fixed << setprecision(2)
         << "Average WT  = " << report.averageWaitingTime << '\n'
         << "Average TAT = " << report.averageTurnaroundTime << '\n'
         << "Makespan    = " << report.makespan << " time units\n"
         << "Context switches = " << report.contextSwitches << '\n';
}
```

### Purpose
Prints the aligned `PID AT BT CT WT TAT` table followed by averages (`2` decimal places), makespan, and context switches.

### Syntax Notes
- **`bool /*showFinalResults*/`** — Parameter name is commented out to silence "unused parameter" warnings (the summary is always printed currently).
- **`fixed << setprecision(2)`** — Formats floating-point numbers with exactly **2 digits after the decimal point** (e.g., `4.00`, `8.33`).

---

[← Back to Index](code_base_notes.md)
