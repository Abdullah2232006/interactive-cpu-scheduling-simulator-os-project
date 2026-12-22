# Codebase Notes: `src/Scheduler.h`

Complete walkthrough of the active class declaration in [Scheduler.h](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/Scheduler.h) (lines 211–237). *(Lines 1–209 are just the old commented-out header-only version of the same functions now living in `Scheduler.cpp`.)*

## Active Code (Lines 211–237)

```cpp
#ifndef SCHEDULER_H
#define SCHEDULER_H

#pragma once
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>
#include "Process.h"

using namespace std;

struct Segment { string pid; int start; int end; };

class Scheduler {
    public:
        vector<Segment> mergeSegments(const vector<Segment>& in);
        void validateBursts(vector<Process>& procs);
        vector<Segment> fcfs(vector<Process> procs);
        vector<Segment> sjf(vector<Process>& procs);
        vector<Segment> srtf(vector<Process>& procs);
        vector<Segment> priorityScheduling(vector<Process>& procs, bool preemptive);
        vector<Segment> roundRobin(vector<Process> procs, int q);
};

#endif
```

### Purpose
`Scheduler.h` is the **contract (blueprint)** that tells other files (like `schedulingInterface.cpp` and `results_and_gantt.cpp`) what `Segment` looks like and what methods `class Scheduler` provides. The actual method bodies live in `Scheduler.cpp`.

### Line-by-Line
- `#ifndef SCHEDULER_H` / `#define SCHEDULER_H` / `#endif` — Classic **include guard**: if `SCHEDULER_H` isn't defined yet, define it and read the file; otherwise skip the whole file.
- `#pragma once` — Modern shorthand for the same thing (having both is harmless, just redundant).
- `#include <queue>`, `<stdexcept>`, `<string>`, `<vector>`, `"Process.h"` — Standard libraries and the `Process` class needed for the declarations below.
- `using namespace std;` — Lets us write `string`, `vector`, `queue` without `std::`.
- `struct Segment { string pid; int start; int end; };` — One contiguous slice of CPU execution on the Gantt chart (e.g., `{"P1", 0, 5}` means `P1` ran from `t = 0` to `t = 5`; `pid == "IDLE"` means the CPU was empty).
- `class Scheduler { public: ... };` — Declares 7 public methods (no body `{}` here — just `;` because the bodies are defined in `Scheduler.cpp`).

### Syntax Note: Why Some Methods Take `vector<Process>` vs `vector<Process>&`
- **`fcfs(vector<Process> procs)` & `roundRobin(vector<Process> procs, int q)`** — Pass **by value (makes a copy)**. Why? Because both functions call `stable_sort` on `procs`, and copying ensures the caller's original vector order is not scrambled.
- **`sjf(vector<Process>& procs)`, `srtf(...)`, `priorityScheduling(...)`, `validateBursts(...)`** — Pass **by reference (`&`, no copy)** because they never reorder `procs`.
- **`mergeSegments(const vector<Segment>& in)`** — Pass **by const reference** (no copy, and promises not to edit `in`).

---
---

# Codebase Notes: `src/Scheduler.cpp`

Complete, line-by-line walkthrough of all 208 lines of [Scheduler.cpp](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/Scheduler.cpp).

## Big Picture (What Every Algorithm Returns)
Every scheduling method in `Scheduler.cpp` takes a list of `Process` objects and returns a **`vector<Segment>`** timeline.
- **Helpers:** `mergeSegments()`, `validateBursts()`
- **Non-preemptive (never interrupts a running process):** `fcfs()`, `sjf()`, `priorityScheduling(..., false)`
- **Preemptive (can interrupt):** `srtf()`, `priorityScheduling(..., true)`, `roundRobin()`

*(Note: `srtf` and `priorityScheduling` simulate **1 time unit at a time**, pushing segments like `{"P1",0,1}, {"P1",1,2}`, and then call `mergeSegments()` at the end to merge them into `{"P1",0,2}`!)*

---

## 1. Includes (Lines 1–8)

```cpp
#include "Scheduler.h"
#include "Process.h"
#include <algorithm>
#include <climits>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>
```

### Line-by-Line
- `#include "Scheduler.h"` — Pulls in `Segment` and the `class Scheduler` declaration.
- `#include "Process.h"` — Pulls in the `Process` class.
- `<algorithm>` — Provides `stable_sort` and `min`.
- `<climits>` — Provides `INT_MAX` (used in `sjf()` to find the earliest arrival time).
- `<queue>` — Provides `std::queue` (FIFO queue for Round Robin).
- `<stdexcept>` — Provides `invalid_argument` for throwing errors.
- `<string>`, `<vector>` — Standard containers.

---

## 2. Helper: `mergeSegments()` (Lines 10–21)

```cpp
// بتدمج القطع المتجاورة لنفس العملية (هنحتاجها في SRTF وRR)
vector<Segment> Scheduler::mergeSegments(const vector<Segment>& in) {
    vector<Segment> out;
    for (const auto& s : in) {
        if (s.end <= s.start) continue;
        if (!out.empty() && out.back().pid == s.pid && out.back().end == s.start)
            out.back().end = s.end;
        else
            out.push_back(s);
    }
    return out;
}
```

### Purpose
Merges back-to-back segments belonging to the same process (or `IDLE`).
Example: `{"P1", 0, 1}, {"P1", 1, 2}, {"P1", 2, 3}` → `{"P1", 0, 3}`.

### Line-by-Line
- `vector<Segment> Scheduler::mergeSegments(...)` — The `Scheduler::` prefix means "this function belongs to `class Scheduler` declared in `Scheduler.h`."
- `vector<Segment> out;` — Output timeline we are building.
- `for (const auto& s : in)` — Loop through each segment without copying.
- `if (s.end <= s.start) continue;` — Skip empty or invalid zero-length segments.
- `if (!out.empty() && out.back().pid == s.pid && out.back().end == s.start)` — If there is already a previous segment, **and** it has the **same PID**, **and** it ends right where `s` starts...
- `    out.back().end = s.end;` — ...just extend the previous segment's end time instead of adding a duplicate!
- `else out.push_back(s);` — Otherwise append `s` as a brand-new segment.
- `return out;` — Return the merged timeline.

### Syntax Note
- **`out.back()`** — Returns a reference to the **last** element in the vector (`out[out.size() - 1]`). Always check `!out.empty()` before calling `.back()`.

---

## 3. Helper: `validateBursts()` (Lines 23–29)

```cpp
// Helper: validate that every process has burst > 0
void Scheduler::validateBursts(vector<Process>& procs) {
    for (auto& p : procs) {
        if (p.getBurstTime() <= 0)
            throw invalid_argument("Burst time must be positive for process " + p.getPID());
    }
}
```

### Purpose
Safety check run at the start of every algorithm to guarantee no process has a zero or negative burst time (which would cause infinite loops or invalid schedules).

### Syntax Note
- **`throw invalid_argument(...)`** — Throws an exception (just like Java's `throw new IllegalArgumentException(...)`, except no `new` keyword in C++!). `schedulingInterface.cpp` catches it with `catch (const exception& e)`.

---

## 4. `fcfs()` — First-Come, First-Served (Lines 31–50)

```cpp
// FCFS: بالترتيب حسب وقت الوصول، والتعادل بيحافظ على ترتيب الإدخال
vector<Segment> Scheduler::fcfs(vector<Process> procs) {
    if (procs.empty()) return {};
    validateBursts(procs);

    stable_sort(procs.begin(), procs.end(),
        [](Process a, Process b) { return a.getArrivalTime() < b.getArrivalTime(); });

    vector<Segment> g;
    int time = 0;
    for (auto& p : procs) {
        if (time < p.getArrivalTime()) {                 // CPU فاضي لحد ما العملية توصل
            g.push_back({"IDLE", time, p.getArrivalTime()});
            time = p.getArrivalTime();
        }
        g.push_back({p.getPID(), time, time + p.getBurstTime()});
        time += p.getBurstTime();
    }
    return mergeSegments(g);
}
```

### Purpose
Runs processes strictly in order of arrival time. Ties preserve input order. Non-preemptive.

### Line-by-Line
- `if (procs.empty()) return {};` — If no processes, return an empty vector (`{}`).
- `validateBursts(procs);` — Ensures all bursts `> 0`.
- `stable_sort(...)` — Sorts `procs` by `arrivalTime` ascending. Uses `stable_sort` (not `sort`) so tied arrival times keep their original input order.
- `vector<Segment> g; int time = 0;` — Timeline `g` and simulation clock `time`.
- `for (auto& p : procs)` — Run each process in sorted order:
  - `if (time < p.getArrivalTime())` — If the CPU is ready before the next process has arrived, push an `"IDLE"` segment and fast-forward `time` to that arrival time.
  - `g.push_back({p.getPID(), time, time + p.getBurstTime()});` — Run `p` to completion.
  - `time += p.getBurstTime();` — Advance clock.
- `return mergeSegments(g);` — Clean up and return timeline.

### Syntax Note: Lambda Comparator
```cpp
[](Process a, Process b) { return a.getArrivalTime() < b.getArrivalTime(); }
```
- This is an **anonymous inline function (lambda)**:
  - `[]` — Capture list (empty = doesn't use any outside variables).
  - `(Process a, Process b)` — Two elements being compared.
  - `{ return ...; }` — Returns `true` if `a` should come **before** `b`.

---

## 5. `sjf()` — Shortest Job First, Non-Preemptive (Lines 52–86)

```cpp
// SJF: لما الـ CPU يفضى، يختار أقصر Burst من العمليات اللي وصلت. ومحدش بيقاطع.
vector<Segment> Scheduler::sjf(vector<Process>& procs) {
    if (procs.empty()) return {};
    validateBursts(procs);

    int n = static_cast<int>(procs.size());
    vector<bool> done(n, false);
    vector<Segment> g;
    int time = 0, finished = 0;

    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || procs[i].getArrivalTime() > time) continue;
            if (best == -1 || procs[i].getBurstTime() < procs[best].getBurstTime() ||
               (procs[i].getBurstTime() == procs[best].getBurstTime() && procs[i].getArrivalTime() < procs[best].getArrivalTime()))
                best = i;
        }

        if (best == -1) {                       // محدش وصل: CPU idle لحد أقرب وصول
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i]) next = min(next, procs[i].getArrivalTime());
            g.push_back({"IDLE", time, next});
            time = next;
            continue;
        }

        g.push_back({procs[best].getPID(), time, time + procs[best].getBurstTime()});
        time += procs[best].getBurstTime();
        done[best] = true;
        finished++;
    }
    return mergeSegments(g);
}
```

### Purpose
Whenever the CPU becomes free, picks the **arrived, unfinished** process with the **shortest burst time** (tie-breaker: earlier arrival time) and runs it to completion without interruption.

### Line-by-Line
- `vector<bool> done(n, false);` — Tracks which processes have already finished.
- `while (finished < n)` — Keep looping until all `n` processes are done.
- Inner `for` loop finds `best`:
  - `if (done[i] || procs[i].getArrivalTime() > time) continue;` — Skip finished processes and processes that haven't arrived yet.
  - Picks `i` if: no candidate yet (`best == -1`), **or** smaller burst time, **or** same burst time and earlier arrival.
- `if (best == -1)` — Nobody has arrived yet:
  - Scans unfinished processes to find the smallest arrival time (`next`, initialized to `INT_MAX`).
  - Records an `"IDLE"` segment from `time` to `next`, jumps `time = next`, and retries (`continue`).
- Otherwise runs `procs[best]` to completion, advances `time`, marks `done[best] = true`, increments `finished`.

### Syntax Note
- **`INT_MAX`** — Largest possible `int` (~2.14 billion), from `<climits>`. Used as the starting value when searching for a minimum.

---

## 6. `srtf()` — Shortest Remaining Time First, Preemptive (Lines 88–122)

```cpp
// SRTF: كل وحدة زمن نختار العملية اللي باقيلها أقل وقت. لو عملية جديدة أقصر، بتقاطع.
vector<Segment> Scheduler::srtf(vector<Process>& procs) {
    if (procs.empty()) return {};
    validateBursts(procs);

    int n = static_cast<int>(procs.size());
    vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

    vector<Segment> g;
    int time = 0, finished = 0, cur = -1;

    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (rem[i] <= 0 || procs[i].getArrivalTime() > time) continue;
            if (best == -1 || rem[i] < rem[best]) best = i;
            else if (rem[i] == rem[best]) {
                if (i == cur) best = i;                         // التعادل: كمّل في اللي شغال
                else if (best != cur && procs[i].getArrivalTime() < procs[best].getArrivalTime()) best = i;
            }
        }

        if (best == -1) {                       // idle وحدة زمن
            g.push_back({"IDLE", time, time + 1});
            cur = -1; time++;
            continue;
        }

        g.push_back({procs[best].getPID(), time, time + 1});
        rem[best]--; time++; cur = best;
        if (rem[best] == 0) { finished++; cur = -1; }
    }
    return mergeSegments(g);                    // ندمج القطع المتجاورة
}
```

### Purpose
Preemptive version of SJF. **Every single time unit**, checks which arrived, unfinished process has the **smallest remaining time (`rem[i]`)**. If a newly arrived process has strictly less remaining time, it preempts the running process.

### Line-by-Line
- `vector<int> rem(n);` — Remaining burst time for each process (starts equal to `getBurstTime()`).
- `cur = -1;` — Index of the process that ran during the **previous** tick (`-1` if CPU was idle).
- Inner `for` loop finds `best`:
  - Skips finished (`rem[i] <= 0`) or not-yet-arrived processes.
  - Strictly smaller `rem[i]` wins immediately.
  - **Tie-breaker:** Keep running `cur` if it's tied (avoids pointless context switches!); otherwise prefer earlier arrival time.
- If `best == -1`: pushes a 1-unit `"IDLE"` segment, clears `cur = -1`, advances `time++`.
- Otherwise: runs `best` for **1 unit** (`time` to `time + 1`), decrements `rem[best]--`, advances `time++`, updates `cur = best`.
- If `rem[best] == 0`: increments `finished` and clears `cur = -1`.
- `mergeSegments(g)` glues consecutive 1-unit slices of the same process back together (e.g., three `P1` ticks → one segment of length 3).

---

## 7. `priorityScheduling()` — Priority (Preemptive & Non-Preemptive) (Lines 124–163)

```cpp
// Priority: الرقم الأصغر = أولوية أعلى.
// preemptive = true  -> أي عملية أعلى أولوية بتقاطع الشغالة فورًا
// preemptive = false -> العملية الشغالة بتكمل لحد ما تخلص
vector<Segment> Scheduler::priorityScheduling(vector<Process>& procs, bool preemptive) {
    if (procs.empty()) return {};
    validateBursts(procs);

    int n = static_cast<int>(procs.size());
    vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

    vector<Segment> g;
    int time = 0, finished = 0, cur = -1;

    while (finished < n) {
        int best = -1;
        if (!preemptive && cur != -1) best = cur;           // non-preemptive: كمّل في الشغالة
        else {
            for (int i = 0; i < n; i++) {
                if (rem[i] <= 0 || procs[i].getArrivalTime() > time) continue;
                if (best == -1 || procs[i].getPriority() < procs[best].getPriority()) best = i;
                else if (procs[i].getPriority() == procs[best].getPriority()) {
                    if (i == cur) best = i;                 // التعادل: كمّل في اللي شغال
                    else if (best != cur && procs[i].getArrivalTime() < procs[best].getArrivalTime()) best = i;
                }
            }
        }

        if (best == -1) {                                   // idle وحدة زمن
            g.push_back({"IDLE", time, time + 1});
            cur = -1; time++;
            continue;
        }

        g.push_back({procs[best].getPID(), time, time + 1});
        rem[best]--; time++; cur = best;
        if (rem[best] == 0) { finished++; cur = -1; }
    }
    return mergeSegments(g);
}
```

### Purpose
Handles **both** Non-Preemptive (`preemptive = false`) and Preemptive (`preemptive = true`) priority scheduling in one function. **Smaller priority number = higher priority** (e.g., `1` beats `3`).

### Key Difference from `srtf()`
Only **two** things changed compared to `srtf()`:
1. `if (!preemptive && cur != -1) best = cur;` — In **non-preemptive** mode, if a process is already running (`cur != -1`), keep running it and skip the search loop entirely.
2. Compares `getPriority()` instead of `rem[i]`.

---

## 8. `roundRobin()` — Round Robin (Lines 165–208)

```cpp
// Round Robin: طابور FIFO، وكل عملية بتاخد الـ CPU لمدة quantum كحد أقصى
vector<Segment> Scheduler::roundRobin(vector<Process> procs, int q) {
    if (procs.empty()) return {};
    if (q <= 0)
        throw invalid_argument("Time quantum must be positive.");
    validateBursts(procs);

    stable_sort(procs.begin(), procs.end(),
        [](Process a, Process b) { return a.getArrivalTime() < b.getArrivalTime(); });

    int n = static_cast<int>(procs.size());
    vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

    queue<int> rq;
    vector<Segment> g;
    int time = 0, next = 0, finished = 0;

    // بتدخل الطابور أي عملية وصلت لحد الوقت الحالي
    auto admit = [&]() {
        while (next < n && procs[next].getArrivalTime() <= time) rq.push(next++);
    };

    while (finished < n) {
        admit();
        if (rq.empty()) {                                   // idle لحد أقرب وصول
            if (next >= n) break;                           // حماية إضافية: مفيش حد في الطابور ومفيش وصل
            int t = procs[next].getArrivalTime();
            g.push_back({"IDLE", time, t});
            time = t;
            continue;
        }

        int i = rq.front(); rq.pop();
        int run = min(q, rem[i]);
        g.push_back({procs[i].getPID(), time, time + run});
        time += run; rem[i] -= run;

        admit();                                            // اللي وصل أثناء التنفيذ يدخل قبل العملية المقاطَعة
        if (rem[i] > 0) rq.push(i); else finished++;
    }
    system("pause");
    return mergeSegments(g);
}
```

### Purpose
Uses a **FIFO ready queue (`rq`)**. Every process gets the CPU for at most `q` (time quantum) units. If it isn't finished, it goes to the back of the queue.

### Line-by-Line
- `if (q <= 0) throw invalid_argument(...)` — Rejects invalid time quantum.
- `stable_sort(...)` — Sorts `procs` by arrival time (preserving input order for ties).
- `queue<int> rq;` — Ready queue holding **indexes** into `procs` (not full `Process` copies).
- `next = 0;` — Index of the next process that hasn't entered `rq` yet.
- `auto admit = [&]() { ... };` — Local helper lambda that pushes every newly arrived process (`arrivalTime <= time`) into `rq`.
- Main loop `while (finished < n)`:
  1. `admit();` — Add anyone who has arrived by `time`.
  2. `if (rq.empty())` — Nobody ready:
     - `if (next >= n) break;` — Safety guard if no processes remain at all.
     - Push `"IDLE"` from `time` until `procs[next].getArrivalTime()`, jump `time`, and loop again.
  3. `int i = rq.front(); rq.pop();` — Pop the first process in line.
  4. `int run = min(q, rem[i]);` — Run for either `q` units, or less if it finishes earlier.
  5. Push `{PID, time, time + run}`, update `time += run` and `rem[i] -= run`.
  6. **`admit();` BEFORE re-queueing `i`!** — Crucial OS detail: any process that arrived *while* `i` was running enters the queue **ahead of** the preempted `i`.
  7. `if (rem[i] > 0) rq.push(i); else finished++;` — If unfinished, send `i` to the back; otherwise mark finished.
- `system("pause");` *(Line 206 — stray leftover pause! Safe to delete if you don't want it to pause after `run RR`.)*
- `return mergeSegments(g);` — Return the final merged timeline.

### Syntax Notes
- **`auto admit = [&]() { ... };`** — Local lambda function:
  - `[&]` = **capture everything by reference**, meaning `admit` can read and modify `next`, `n`, `procs`, `time`, and `rq` from `roundRobin()`.
  - `()` = takes no parameters.
- **`std::queue` operations:**
  - `rq.push(x)` — Add `x` to the back.
  - `rq.front()` — Peek at the front element (**does not remove it**).
  - `rq.pop()` — Remove the front element (**returns `void`**, unlike Java's `poll()`!).
- **`next++`** — Post-increment: passes the current value of `next` to `rq.push(...)`, *then* adds `1` to `next`.

---

[← Back to Index](code_base_notes.md)
