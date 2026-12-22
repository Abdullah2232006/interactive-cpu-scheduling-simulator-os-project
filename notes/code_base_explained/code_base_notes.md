# Codebase Notes Index

Quick navigation index for the line-by-line code explanations and C++ syntax notes.

| Module | Notes File | Source Files | Key Functions / Structs |
| :--- | :--- | :--- | :--- |
| **Memory Allocation** | [memory_code.md](memory_code.md) | [Memory.h](../../src/Memory.h) | `border`, `row`, `MemBlock`, `MemRequest`, `MemoryManager`, `MemResult`, `allocate`, `strategyTitle`, `MemStats`, `memStats`, `printMemoryState`, `printMemResult`, `printMemCompare` |
| **CPU Scheduler** | [scheduler.md](scheduler.md) | [Scheduler.h](../../src/Scheduler.h), [Scheduler.cpp](../../src/Scheduler.cpp) | `Segment`, `Scheduler`, `mergeSegments`, `validateBursts`, `fcfs`, `sjf`, `srtf`, `priorityScheduling`, `roundRobin` |
| **CLI Interfaces** | [interfaces.md](interfaces.md) | [schedulingInterface.cpp](../../src/schedulingInterface.cpp), [memoryInterface.cpp](../../src/memoryInterface.cpp) | `toLower`, `printHelp`, `runCLI`, `memToLower`, `printMemoryHelp`, `runMemoryCLI` |
| **Results & Gantt** | [results.md](results.md) | [Results.h](../../src/Results.h), [results_and_gantt.cpp](../../src/results_and_gantt.cpp) | `ProcessResult`, `ScheduleReport`, `calculateResults`, `printGanttChart`, `printResults` |

---

## Navigation Tips
- **VS Code:** Press **`Ctrl+Shift+O`** inside any note to jump straight to any heading or function.
- Each module file ends with a **`← Back to Index`** link to return here.
- Your existing OS concept notes in [memory.md](memory.md) were left untouched.
