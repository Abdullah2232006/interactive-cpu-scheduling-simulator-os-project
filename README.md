# Interactive CPU Scheduling Simulator

## Project Tree

```text
interactive-cpu-scheduling-simulator-os-project/
├── docs/
│   ├── cpu_scheduling_architecture_data_flow_1797862191685.jpg
│   └── project-requirements.pdf
├── src/
│   ├── main.cpp
│   ├── Process.h
│   ├── Process.cpp
│   ├── ProcessManager.h
│   ├── ProcessManager.cpp
│   ├── Scheduler.h
│   ├── Scheduler.cpp
│   └── results_and_gantt.cpp
├── .gitignore
├── os_project_part1_vector.cpp
├── README.md
```

## File Requirements & Tasks

### `Process` (`src/Process.h`, `src/Process.cpp`)
- Represent a single process data model.
- Store core attributes:
  - Process ID (`pid`)
  - Arrival Time (`arrivalTime`)
  - Burst Time (`burstTime`)
  - Priority (`priority`, default `0`)
- Provide getters for reading attributes (`getPID`, `getArrivalTime`, `getBurstTime`, `getPriority`).
- Provide setters for updating mutable attributes (`setArrivalTime`, `setBurstTime`, `setPriority`).

### `ProcessManager` (`src/ProcessManager.h`, `src/ProcessManager.cpp`)
- Manage the collection of processes using `vector<Process>`.
- Auto-generate unique sequential process IDs (`P1`, `P2`, ...) via `nextId`.
- Validate input data (`arrival >= 0`, `burst > 0`, `priority >= 0`).
- Support core CRUD operations:
  - `addProcess(arrival, burst, priority)` — validate and append a new process.
  - `deleteProcess(id)` — remove a process by PID.
  - `modifyProcess(id, newArrival, newBurst, newPriority)` — validate and update an existing process.
  - `displayProcesses()` — print all registered processes in a formatted table.
  - `getProcesses()` — return the list of processes for the scheduler.

### `Scheduler` (`src/Scheduler.h`, `src/Scheduler.cpp`)
- Accept a `vector<Process>` (by value, without mutating the caller's list) and handle empty input gracefully.
- Implement the 5 CPU scheduling algorithms:
  - `runFCFS` — First-Come, First-Served (non-preemptive, `stable_sort` by arrival time).
  - `runSJF` — Shortest Job First (non-preemptive, shortest burst time among ready processes, tie-break by arrival time).
  - `runSRTF` — Shortest Remaining Time First (preemptive, 1-unit tick, shortest remaining time among ready processes).
  - `runPriorityNonPreemptive` — Priority Scheduling (non-preemptive, lower priority number = higher priority, tie-break by arrival time).
  - `runPriorityPreemptive` — Priority Scheduling (preemptive, 1-unit tick, lower priority number = higher priority, tie-break by arrival time).
- Record execution timelines (`Segment` entries, including `"IDLE"` gaps) and compute per-process `CT`, `TAT`, and `WT`.
- *(Planned per [ScedulerRefactoring.md](ScedulerRefactoring.md))* Remove console printing from `Scheduler` and return `ScheduleOutput { segments, results }` to `results_and_gantt`.

### `results_and_gantt` (`src/results_and_gantt.cpp`)
- Render an ASCII **Gantt chart** from the execution timeline (`Segment` list, including `"IDLE"` gaps), sizing each block proportionally to its duration.
- Calculate and/or aggregate scheduling metrics:
  - Per-process Completion Time (`CT`), Turnaround Time (`TAT`), and Waiting Time (`WT`).
  - Summary metrics: Average `WT`, Average `TAT`, `Makespan`, and `Context Switches` (direct transitions between different non-`IDLE` processes).
- Validate timeline integrity (non-negative non-overlapping segments, valid PIDs, no execution before arrival, total executed time matches burst time) when computing from raw timeline.
- Print the formatted **results table** (`PID`, `AT`, `BT`, `CT`, `WT`, `TAT`) and summary metrics.

### `cli` (`os_project_part1_vector.cpp` / planned integration in `src/main.cpp`)
- Provide an interactive terminal loop (`CPU-SIM>`) reading user commands line-by-line (case-insensitive).
- Parse commands and arguments using `stringstream` and route them to `ProcessManager` (and later `Scheduler` / `results_and_gantt`):
  - `add process <arrival> <burst> [priority]` — add a new process.
  - `delete process <id>` — delete a process by ID.
  - `modify process <id> <new_at> <new_bt> [priority]` — update process attributes.
  - `set priority <id> <priority>` — update a process's priority.
  - `display processes` — show all registered processes.
  - `help` / `exit` — show command usage or terminate the simulator.
- Print clear error/usage messages for invalid commands or malformed inputs.
