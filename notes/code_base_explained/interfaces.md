# Codebase Notes: `src/schedulingInterface.cpp`

Complete, line-by-line walkthrough of all 200 lines of [schedulingInterface.cpp](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/schedulingInterface.cpp).

## Big Picture (What This File Does)
`schedulingInterface.cpp` is the **interactive command-line frontend** for CPU scheduling. It does **not** implement any scheduling math itself—it connects the user's typed commands to:
- **`ProcessManager`** (`add`, `delete`, `modify`, `display`)
- **`Scheduler`** (`run FCFS | SJF | SRTF | Priority | RR`)
- **`Results.h` / `results_and_gantt.cpp`** (`printGanttChart`, `calculateResults`, `printResults`)

---

## 1. Includes & Global Variable (Lines 1–19)

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>
#include "Scheduler.h"
#include "Process.h"
#include "Results.h"
#include "ProcessManager.h"

using namespace std;


// =============================================================
// 1. Global Vector & Simple Functions (No Class)
// =============================================================
int nextId = 1;                   // Counter for automatic IDs (P1, P2, ...)
```

### Line-by-Line
- `<iostream>` — `cin`, `cout`, `endl`.
- `<vector>`, `<string>` — `vector`, `string`.
- `<sstream>` — **`stringstream`**, used to split a typed command line word by word.
- `<iomanip>` — Formatting helpers (kept from earlier version).
- `<cctype>` — **`tolower()`** for converting characters to lowercase.
- `"Scheduler.h"`, `"Process.h"`, `"Results.h"`, `"ProcessManager.h"` — Connects all project modules together.
- `using namespace std;` — Avoids writing `std::`.
- `int nextId = 1;` — Unused leftover global from an earlier refactor (`ProcessManager` manages its own `nextId` privately).

---

## 2. Helper: `toLower()` (Lines 21–27)

```cpp
// Helper: Convert string to lowercase (for case-insensitive commands)
string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
    return s;
}
```

### Purpose
Makes commands **case-insensitive** so `RUN fcfs`, `Run FCFS`, and `run FCFS` all work the same way.

### Line-by-Line
- `string toLower(string s)` — Takes `s` **by value** (a copy), so the caller's original string is not changed.
- Loops over every character index `i` from `0` to `s.length() - 1`.
- `s[i] = tolower((unsigned char)s[i]);` — Converts character `s[i]` to lowercase.
- `return s;` — Returns the lowercased copy.

### Syntax Note
- **`(unsigned char)s[i]`** — C++ safety habit: `tolower()` has undefined behavior if given a negative signed `char`. Casting to `unsigned char` avoids that.
- **`(int)s.length()`** — C-style cast from unsigned `size_t` to signed `int` to avoid compiler warnings.

---

## 3. Helper: `printHelp()` (Lines 30–50)

```cpp
void printHelp() {
    cout << endl;
    cout << "Welcome to the scheduling algorithm simulator." << endl;
    cout << "Process Management & Scheduling Algorithms Commands:" << endl;
    cout << "  add process <arrival> <burst> [priority]     - Add a new process" << endl;
    cout << "  delete process <id>                          - Delete a process (e.g., P1)" << endl;
    cout << "  modify process <id> <new_at> <new_bt> [prio] - Modify process attributes" << endl;
    cout << "  set priority <id> <priority>                 - Set process priority" << endl;
    cout << "  display processes                            - Show all processes" << endl;
    
    cout << "  run FCFS                                     - Run First-Come, First-Served scheduling" << endl;
    cout << "  run SJF                                      - Run Shortest Job First scheduling" << endl;
    cout << "  run SRTF                                     - Run Shortest Remaining Time First scheduling" << endl;
    cout << "  run Priority                                 - Run Priority scheduling" << endl;
    cout << "  run RR <quantum>                             - Run Round Robin scheduling with the specified quantum" << endl;

    cout << "help\n";
    cout << "exit\n";
    cout << endl;
}
```

### Purpose
Prints the list of available commands when the user types `help`.
*(Note: `set priority` is listed here in the help text, though the command loop below doesn't have an `else if (cmd == "set")` handler yet — priority is set via `add process ... [priority]` or `modify process ... [new_priority]`.)*

---

## 4. `runCLI()` Setup & Input Parsing (Lines 52–83)

```cpp
// =============================================================
// 3. Main Terminal Loop
// =============================================================
int runCLI() {
    ProcessManager manager;
    Scheduler scheduler;


    string line;

    cout << "=====================================================" << endl;
    cout << "   CPU-SIM: Process Management                       " << endl;
    cout << "   Type 'help' to see available commands.            " << endl;
    cout << "=====================================================" << endl << endl;

    while (true) {
        cout << "CPU-SIM> ";
        if (!getline(cin, line)) break;

        stringstream ss(line);
        string cmd;
        ss >> cmd;
        cmd = toLower(cmd);

        if (cmd == "") continue;

        if (cmd == "exit") {
            cout << "Exiting..." << endl;
            break;
        }
        else if (cmd == "help") {
            printHelp();
        }
```

### Purpose
Creates the `ProcessManager` and `Scheduler` objects, prints the banner, and starts an infinite REPL (Read–Eval–Print Loop) that reads one line per command until the user types `exit` or input ends (EOF).

### Line-by-Line
- `ProcessManager manager; Scheduler scheduler;` — Local objects created once when entering Scheduling mode (they stay alive for the whole `while` loop, and reset when you exit back to the main menu).
- `if (!getline(cin, line)) break;` — Reads an **entire line** (including spaces!) into `line`. If input closes (EOF / Ctrl+Z), breaks out of the loop cleanly.
- `stringstream ss(line);` — Wraps `line` inside a stream so you can extract words/numbers using `>>` just like `cin`.
  - Example: if `line` is `"add process 0 5 2"`, then `ss >> cmd` reads `"add"`, the next `ss >> type` reads `"process"`, and `ss >> at >> bt` reads `0` and `5`, and `ss >> prio` reads `2`.
- `cmd = toLower(cmd);` — Normalizes the first word.
- `if (cmd == "") continue;` — Pressing Enter on a blank line just re-prompts.
- `if (cmd == "exit") ... break;` — Leaves the loop and returns to `main()`.

---

## 5. Process Management Commands: `add`, `delete`, `modify`, `display` (Lines 84–130)

```cpp
        else if (cmd == "add") {
            string type;
            ss >> type;
            if (toLower(type) != "process") {
                cout << "[Error] Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            int at, bt, prio = 0;
            if (!(ss >> at >> bt)) {
                cout << "[Error] Invalid input. Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            ss >> prio;
            // addProcess(at, bt, prio);
            manager.addProcess(at, bt, prio);
        }
        else if (cmd == "delete") {
            string type, id;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "") {
                cout << "[Error] Usage: delete process <process_id>" << endl;
                continue;
            }
            manager.deleteProcess(id);
        }
        else if (cmd == "modify") {
            string type, id;
            int at, bt, prio;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "" || !(ss >> at >> bt)) {
                cout << "[Error] Usage: modify process <process_id> <new_arrival> <new_burst> [new_priority]" << endl;
                continue;
            }
            prio = 0;
            ss >> prio;
            manager.modifyProcess(id, at, bt, prio);
        }
        else if (cmd == "display") {
            string type;
            ss >> type;
            if (toLower(type) == "processes") {
                manager.displayProcesses();
            } else {
                cout << "[Error] Usage: display processes" << endl;
            }
        }
```

### Purpose
Parses arguments for each process management command, validates them, and delegates the actual work to `manager`.

### Line-by-Line Highlights
- **`add`:**
  - Checks that the second word is `"process"`.
  - `int at, bt, prio = 0;` — Priority defaults to `0` if the user omits it.
  - `if (!(ss >> at >> bt))` — **`ss >> at >> bt` evaluates to `false`** if either number is missing or not a valid integer! Prints usage error and skips to next prompt (`continue`).
  - `ss >> prio;` — Tries to read an optional 3rd integer; if none is provided, `prio` stays `0`.
  - Calls `manager.addProcess(at, bt, prio);`.
- **`delete`:** Reads `type` and `id` (e.g., `P1`), verifies both are valid, calls `manager.deleteProcess(id);`.
- **`modify`:** Same pattern as `add`, plus requires `id`. Resets `prio = 0` before trying optional `ss >> prio;`, then calls `manager.modifyProcess(id, at, bt, prio);`.
- **`display`:** Checks second word is `"processes"`, then calls `manager.displayProcesses();`.

---

## 6. Running Scheduling Algorithms: `run` (Lines 131–200)

```cpp
        else if (cmd == "run") {
            string algo;
            ss >> algo;
            algo = toLower(algo);

            if (algo == "") {
                cout << "[Error] Usage: run <FCFS|SJF|SRTF|Priority|RR> [options]" << endl;
                continue;
            }

            vector<Process> processes = manager.getProcesses();
            if (processes.empty()) {
                cout << "[INFO] No processes available!" << endl;
                continue;
            }

            try {
                vector<Segment> timeline;
                if (algo == "fcfs") {
                    cout << "\n--- FCFS ---\n";
                    timeline = scheduler.fcfs(processes);
                }
                else if (algo == "sjf") {
                    cout << "\n--- SJF ---\n";
                    timeline = scheduler.sjf(processes);
                }
                else if (algo == "srtf") {
                    cout << "\n--- SRTF ---\n";
                    timeline = scheduler.srtf(processes);
                }
                else if (algo == "priority") {
                    string mode;
                    ss >> mode;
                    mode = toLower(mode);
                    bool preemptive = (mode == "p" || mode == "preemptive");
                    if (mode != "" && !preemptive && mode != "np" && mode != "non-preemptive") {
                        cout << "[Error] Usage: run Priority [np|p]" << endl;
                        continue;
                    }
                    cout << "\n--- Priority (" << (preemptive ? "Preemptive" : "Non-Preemptive") << ") ---\n";
                    timeline = scheduler.priorityScheduling(processes, preemptive);
                }
                else if (algo == "rr") {
                    int quantum;
                    if (!(ss >> quantum) || quantum <= 0) {
                        cout << "[Error] Usage: run RR <positive_quantum>" << endl;
                        continue;
                    }
                    cout << "\n--- Round Robin (q=" << quantum << ") ---\n";
                    timeline = scheduler.roundRobin(processes, quantum);
                }
                else {
                    cout << "[Error] Unknown algorithm '" << algo << "'. Use: FCFS, SJF, SRTF, Priority, RR" << endl;
                    continue;
                }

                printGanttChart(timeline);
                printResults(calculateResults(processes, timeline));
            }
            catch (const exception& e) {
                cout << "[Error] " << e.what() << endl;
            }
        }
        else {
            cout << "[Error] Unknown command. Type 'help' to see valid commands." << endl;
        }
    }
    system("pause");
    return 0;
}
```

### Purpose
Reads the algorithm name (and optional mode/quantum), runs the matching `Scheduler` method, draws the Gantt chart, and prints the results table—safely catching any exception thrown by `Scheduler` or `calculateResults`.

### Line-by-Line Highlights
- `algo = toLower(algo);` — Reads the algorithm name (`fcfs`, `sjf`, `srtf`, `priority`, `rr`).
- `vector<Process> processes = manager.getProcesses();` — Gets a copy of all currently stored processes.
- `if (processes.empty())` — Avoids running on an empty list.
- **`try { ... } catch (const exception& e) { ... }`**:
  - Wraps the scheduler + results calls so errors like `invalid_argument` print `[Error] ...` instead of crashing the program.
  - `e.what()` returns the error message string passed when `throw invalid_argument("...")` was called.
- **`priority` branch:**
  - Optional third word `mode`: defaults to **non-preemptive** (`false`) if omitted or `np` / `non-preemptive`; switches to **preemptive** (`true`) if `p` or `preemptive`.
  - Rejects anything else with a usage message.
- **`rr` branch:**
  - Requires a positive integer `quantum` (`!(ss >> quantum) || quantum <= 0`).
  - Calls `scheduler.roundRobin(processes, quantum)`.
- **Output pipeline (shared by all 5 algorithms!):**
  1. `printGanttChart(timeline);` — Draws the Gantt chart from `vector<Segment>`.
  2. `calculateResults(processes, timeline)` — Computes `CT`, `TAT`, `WT`, averages, makespan, and context switches, returning a `ScheduleReport`.
  3. `printResults(...)` — Prints the table and summary metrics.
- `system("pause");` *(Line 198 — pauses Windows console before returning to main menu.)*
- `return 0;` — Returns `0` to `main()`.

### Syntax Note: Why `schedulingInterface.cpp` Isn't Passed to `g++`
`main.cpp` directly does `#include "schedulingInterface.cpp"`, so the preprocessor pastes this entire file inside `main.cpp`. That's why compiling it separately in `g++` would cause "multiple definition" linker errors.

---
---

# Codebase Notes: `src/memoryInterface.cpp`

Complete, line-by-line walkthrough of all 145 lines of [memoryInterface.cpp](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/memoryInterface.cpp).

## Big Picture (What This File Does)
`memoryInterface.cpp` is the **interactive command-line frontend** for Memory Allocation—the mirror image of `schedulingInterface.cpp`. It does **not** implement any allocation math itself; it parses user commands and passes them to the functions in [Memory.h](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/Memory.h):
- `add block <size>` / `add request <size>` → pushes into `mem.blocks` / `mem.reqs`
- `display memory` → `printMemoryState(mem)`
- `run FirstFit|BestFit|WorstFit` → `printMemResult(mem, allocate(mem, strat), strat)`
- `compare` → `printMemCompare(mem)`
- `clear` → resets `mem` to a fresh `MemoryManager{}`

---

## 1. Includes & `memToLower()` (Lines 1–13)

```cpp
#include <iostream>
#include <sstream>
#include <string>
#include <cctype>
#include "Memory.h"

// Helper: Convert string to lowercase (static to avoid colliding with schedulingInterface.cpp)
static std::string memToLower(std::string s) {
    for (size_t i = 0; i < s.length(); i++) {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}
```

### Line-by-Line
- `#include <iostream>`, `<sstream>`, `<string>`, `<cctype>` — Needed for `cin`/`cout`, `stringstream`, `string`, and `tolower`.
- `#include "Memory.h"` — Pulls in `MemoryManager`, `allocate()`, `printMemoryState()`, `printMemResult()`, and `printMemCompare()`.
- `static std::string memToLower(std::string s)` — Lowercases a copy of `s` so commands like `ADD BLOCK 100`, `Run firstfit`, and `run FirstFit` all work.

### Syntax Notes
- **`static` on a free function:** Restricts the function's visibility to **this file (translation unit)** only, preventing name collisions with functions in other files (since `main.cpp` includes both `schedulingInterface.cpp` and `memoryInterface.cpp`!).
- **`static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])))`** — Safe C++ version of `tolower`:
  1. Casts `char` → `unsigned char` (avoids undefined behavior on negative chars).
  2. `std::tolower` returns an `int`.
  3. Casts `int` → `char` cleanly.

---

## 2. Helper: `printMemoryHelp()` (Lines 15–29)

```cpp
// Prints available commands for the Memory Allocation CLI
static void printMemoryHelp() {
    std::cout << std::endl;
    std::cout << "Memory Allocation Commands:" << std::endl;
    std::cout << "  add block <size>               - Add a memory block (partition)" << std::endl;
    std::cout << "  add request <size>             - Add a memory allocation request" << std::endl;
    std::cout << "  display memory                 - Show all blocks and requests" << std::endl;
    std::cout << "  run FirstFit                   - Run First Fit allocation" << std::endl;
    std::cout << "  run BestFit                    - Run Best Fit allocation" << std::endl;
    std::cout << "  run WorstFit                   - Run Worst Fit allocation" << std::endl;
    std::cout << "  compare                        - Compare First Fit, Best Fit, and Worst Fit" << std::endl;
    std::cout << "  clear                          - Clear all blocks and requests" << std::endl;
    std::cout << "  help | back | exit             - Show help or return to main menu" << std::endl;
    std::cout << std::endl;
}
```

### Purpose
Prints every valid command when the user types `help` inside Memory mode. Also marked `static` for the same collision-safety reason as `memToLower()`.

---

## 3. `runMemoryCLI()` Setup & Loop Start (Lines 31–58)

```cpp
// Interactive terminal loop for Memory Allocation strategies
int runMemoryCLI() {
    MemoryManager mem;
    std::string line;

    std::cout << "=====================================================" << std::endl;
    std::cout << "   CPU-SIM: Memory Allocation                        " << std::endl;
    std::cout << "   Type 'help' to see available commands.            " << std::endl;
    std::cout << "=====================================================" << std::endl << std::endl;

    while (true) {
        std::cout << "CPU-SIM [MEM]> ";
        if (!std::getline(std::cin, line)) break;

        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;
        cmd = memToLower(cmd);

        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "back") {
            std::cout << "Returning to main menu..." << std::endl;
            break;
        }
        else if (cmd == "help") {
            printMemoryHelp();
        }
```

### Purpose
Creates a `MemoryManager` holding blocks and requests, prints the banner, and runs the REPL loop until the user types `exit`, `back`, or closes input (EOF).

### Line-by-Line
- `MemoryManager mem;` — Starts with empty `blocks` and `reqs` vectors, `nextBlock = 1`, `nextReq = 1`.
- `if (!std::getline(std::cin, line)) break;` — Reads a full line; exits cleanly on EOF.
- `std::stringstream ss(line);` — Wraps `line` so `>>` extracts space-separated tokens.
- `ss >> cmd; cmd = memToLower(cmd);` — Reads the first word and lowercases it.
- `if (cmd.empty()) continue;` — Ignores blank lines.
- `exit` or `back` — Breaks out of the loop and returns to `main()`.

---

## 4. `add` & `display` Commands (Lines 59–99)

```cpp
        else if (cmd == "add") {
            std::string type;
            int size = 0;
            if (!(ss >> type >> size)) {
                std::cout << "[Error] Usage: add block <size> | add request <size>" << std::endl;
                continue;
            }
            type = memToLower(type);
            if (size <= 0) {
                std::cout << "[Error] Size must be positive." << std::endl;
                continue;
            }

            if (type == "block") {
                int id = mem.nextBlock++;
                mem.blocks.push_back({id, size});
                std::cout << "[OK] Block B" << id << " added (Size=" << size << ")" << std::endl;
            }
            else if (type == "request") {
                int id = mem.nextReq++;
                mem.reqs.push_back({id, size});
                std::cout << "[OK] Request R" << id << " added (Size=" << size << ")" << std::endl;
            }
            else {
                std::cout << "[Error] Usage: add block <size> | add request <size>" << std::endl;
            }
        }
        else if (cmd == "display") {
            std::string type;
            ss >> type;
            if (memToLower(type) == "memory") {
                if (mem.blocks.empty() && mem.reqs.empty()) {
                    std::cout << "[INFO] No memory blocks or requests registered." << std::endl;
                } else {
                    printMemoryState(mem);
                }
            } else {
                std::cout << "[Error] Usage: display memory" << std::endl;
            }
        }
```

### Purpose
Adds validated blocks or requests to `mem`, and displays the current memory state.

### Line-by-Line Highlights
- `if (!(ss >> type >> size))` — Fails if either the type (`block`/`request`) or a valid integer `size` is missing.
- `if (size <= 0)` — Rejects zero or negative sizes.
- `int id = mem.nextBlock++;` — Assigns current ID (`1`, `2`, ...) and increments the counter for next time (**post-increment**).
- `mem.blocks.push_back({id, size});` — Constructs a `MemBlock` using brace initialization `{id, size}` and appends it to the vector. Same pattern for `mem.reqs` (`MemRequest`).
- `display memory`: Prints an `[INFO]` message if both vectors are empty; otherwise calls `printMemoryState(mem)`.

---

## 5. `run`, `compare`, `clear`, & Unknown Commands (Lines 100–145)

```cpp
        else if (cmd == "run") {
            std::string stratArg;
            ss >> stratArg;
            stratArg = memToLower(stratArg);

            std::string strat;
            if (stratArg == "firstfit") strat = "FIRSTFIT";
            else if (stratArg == "bestfit") strat = "BESTFIT";
            else if (stratArg == "worstfit") strat = "WORSTFIT";
            else {
                std::cout << "[Error] Usage: run <FirstFit|BestFit|WorstFit>" << std::endl;
                continue;
            }

            if (mem.blocks.empty()) {
                std::cout << "[INFO] No memory blocks available!" << std::endl;
                continue;
            }
            if (mem.reqs.empty()) {
                std::cout << "[INFO] No memory requests available!" << std::endl;
                continue;
            }

            printMemResult(mem, allocate(mem, strat), strat);
        }
        else if (cmd == "compare") {
            if (mem.blocks.empty()) {
                std::cout << "[INFO] No memory blocks available!" << std::endl;
                continue;
            }
            if (mem.reqs.empty()) {
                std::cout << "[INFO] No memory requests available!" << std::endl;
                continue;
            }
            printMemCompare(mem);
        }
        else if (cmd == "clear") {
            mem = MemoryManager{};
            std::cout << "[OK] Memory blocks and requests cleared." << std::endl;
        }
        else {
            std::cout << "[Error] Unknown command. Type 'help' to see valid commands." << std::endl;
        }
    }

    return 0;
}
```

### Purpose
Validates strategy names and non-empty state, then invokes the matching function from `Memory.h`.

### Line-by-Line Highlights
- **`run`:**
  - Maps the lowercased user input (`"firstfit"`, `"bestfit"`, `"worstfit"`) to the uppercase key expected by `Memory.h` (`"FIRSTFIT"`, `"BESTFIT"`, `"WORSTFIT"`).
  - Checks that both `mem.blocks` and `mem.reqs` are non-empty.
  - `printMemResult(mem, allocate(mem, strat), strat);` — Runs `allocate()` first, passes the returned `MemResult` directly into `printMemResult()`. Notice `mem` is untouched!
- **`compare`:** Same non-empty checks, then calls `printMemCompare(mem)`.
- **`clear`:**
  - `mem = MemoryManager{};` — **Value-initializes** a brand-new empty `MemoryManager` (empty vectors, `nextBlock = 1`, `nextReq = 1`) and assigns it over `mem`. One-line full reset!
- **`else`:** Handles any unrecognized command gracefully.
- `return 0;` — Returns `0` to `main()` when leaving Memory mode.

### Syntax Note: Why `memoryInterface.cpp` Isn't Passed to `g++`
Just like `schedulingInterface.cpp`, `main.cpp` directly does `#include "memoryInterface.cpp"`. Compiling it separately in `g++` would cause a multiple-definition error for `runMemoryCLI()`.

---

[← Back to Index](code_base_notes.md)
