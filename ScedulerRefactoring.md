# Scheduler Refactoring Plan (Option 2: `ScheduleOutput`)

## Goal
Decouple Scheduler.cpp from printing by making `Scheduler` return execution data (`segments` + per-process `results`) via a `ScheduleOutput` struct, while `results_and_gantt` handles summary calculations (averages, makespan, context switches), Gantt chart rendering, and results table printing.

## Target Data Flow

```text
ProcessManager
   │ vector<Process>
   ▼
Scheduler::run (processes)
   │ returns ScheduleOutput { segments, results }
   ▼
results_and_gantt
   ├── printGanttChart(output.segments)
   ├── buildReport(output)  ──► ScheduleReport (averages, makespan, contextSwitches)
   └── printResults(report)
```

---

## Files to Change

### 1. `src/Scheduler.h` — [MODIFY]
- Add `struct ScheduleOutput` which is a struct of 2 vectors: `segments` and `results`.
  ```cpp
  struct Segment
  {
      string pid; // "IDLE" when CPU is idle
      int start;
      int finish;
  };

  struct ProcessResult
  {
      string pid;
      int arrival;
      int burst;
      int completion;
      int waiting;
      int turnaround;
  };

  struct ScheduleOutput
  {
      vector<Segment> segments;
      vector<ProcessResult> results;
  };
  ```
- Change all 5 methods to return `ScheduleOutput`:
  - `runFCFS(vector<Process> processes)`
  - `runSJF(vector<Process> processes)`
  - `runSRTF(vector<Process> processes)`
  - `runPriorityNonPreemptive(vector<Process> processes)`
  - `runPriorityPreemptive(vector<Process> processes)`

### 2. `src/Scheduler.cpp` — [MODIFY]
- Remove helper `centerText()`.
- Remove unused headers (`<iostream>`, `<iomanip>`).
- In all 5 methods:
  - Return `{}` if `processes.empty()`.
  - Keep existing scheduling selection, tie-breaking, `IDLE` handling, and per-process `completion` / `turnaround` / `waiting` calculations.
  - Remove `totalWaiting`, `totalTurnaround`, `contextSwitches`, `lastProcess`, and all Gantt chart / results table `cout` code.
  - Return `{segments, results}`.

### 3. `src/results_and_gantt.h` — [UPDATE]
*(Currently drafted for Option 1 — update to include `Scheduler.h` and expose `buildReport`.)*

```cpp
#ifndef RESULTS_AND_GANTT_H
#define RESULTS_AND_GANTT_H

#include "Scheduler.h"

struct ScheduleReport
{
    vector<ProcessResult> results;
    double averageWaitingTime = 0.0;
    double averageTurnaroundTime = 0.0;
    int makespan = 0;
    int contextSwitches = 0;
};

ScheduleReport buildReport(const ScheduleOutput& output);
void printGanttChart(const vector<Segment>& segments);
void printResults(const ScheduleReport& report);

#endif
```

### 4. `src/results_and_gantt.cpp` — [MODIFY]
- Add `#include "results_and_gantt.h"`.
- Remove duplicate local definitions of `struct Process`, `struct Segment`, `struct ProcessResult`, and `struct ScheduleReport`.
- Implement `buildReport(const ScheduleOutput& output)`:
  - Copy `output.results` into `report.results`.
  - Compute `makespan = output.segments.back().finish` (when non-empty).
  - Count `contextSwitches` across direct transitions between different non-`IDLE` PIDs (`previousProcess.clear()` on `"IDLE"`).
  - Compute `averageWaitingTime` and `averageTurnaroundTime` from `output.results`.
- Update `printGanttChart(const vector<Segment>& segments)` to read `segment.finish` instead of `segment.end`.
- Update `printResults(const ScheduleReport& report)` to read `row.pid`, `row.arrival`, `row.burst`, `row.completion`, `row.waiting`, `row.turnaround`.
- Note: decide whether to keep or remove the old `calculateResults()` / `#ifndef RESULTS_MODULE_NO_MAIN` test `main()`.

---

## Notable Behavior Changes
1. **Context switches across `IDLE` gaps:** `P1 → IDLE → P2` counts as **0** context switches in `buildReport()` (the old `runFCFS`/`runSJF` counted **1**).

---

## Verification Steps
1. Compile all `src/` files together:
   ```powershell
   g++ -std=c++17 -Wall -Wextra -DRESULTS_MODULE_NO_MAIN src/main.cpp src/Process.cpp src/ProcessManager.cpp src/Scheduler.cpp src/results_and_gantt.cpp -o scheduler_app.exe
   ```
2. Test all 5 algorithms (`runFCFS`, `runSJF`, `runSRTF`, `runPriorityNonPreemptive`, `runPriorityPreemptive`) including an `IDLE` gap case and an empty process list.
