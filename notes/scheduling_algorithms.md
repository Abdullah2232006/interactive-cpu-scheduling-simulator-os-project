# CPU Scheduling Algorithms

Everything you need to understand and defend the 5 scheduling algorithms implemented in [Scheduler.cpp](../src/Scheduler.cpp).

---

## 1. Core Terms & Formulas

- **Arrival Time (`AT`):** When a process enters the ready queue.
- **Burst Time (`BT`):** Total CPU time the process needs to finish.
- **Priority:** Importance level. In this project, **smaller number = higher priority** (`1` beats `3`).
- **Time Quantum (`q`):** Maximum slice of CPU time a process gets in Round Robin.
- **Completion Time (`CT`):** Timestamp when the process finishes its last execution segment.
- **Turnaround Time (`TAT`):** Total time spent in the system → `TAT = CT - AT`.
- **Waiting Time (`WT`):** Total time spent waiting in the ready queue → `WT = TAT - BT`.
- **Makespan:** End time of the entire schedule (the last timestamp on the Gantt chart).
- **Context Switch:** In [results_and_gantt.cpp](../src/results_and_gantt.cpp), counted whenever the CPU switches directly from one process to a **different** process (`IDLE` gaps are not counted as a switch).
- **Preemptive vs. Non-Preemptive:**
  - **Non-Preemptive:** Once a process starts running, it keeps the CPU until it finishes.
  - **Preemptive:** The OS can pause a running process mid-way and give the CPU to another process.

### Shared Example Used Below
| Process | AT | BT | Priority |
| :--- | :--- | :--- | :--- |
| `P1` | `0` | `5` | `2` |
| `P2` | `1` | `3` | `1` |
| `P3` | `2` | `1` | `3` |

*(Round Robin uses `q = 2`.)*

---

## 2. Algorithms Used in This Project

### 1) FCFS — First-Come, First-Served
- **Type:** Non-preemptive.
- **Rule:** Runs processes in order of **Arrival Time (`AT`)**. Ties keep input order (`std::stable_sort`).
- **Worked Example:**
  - Timeline: `| P1 (0→5) | P2 (5→8) | P3 (8→9) |`
  - `P1`: CT=5, TAT=5, WT=0 · `P2`: CT=8, TAT=7, WT=4 · `P3`: CT=9, TAT=7, WT=6
  - **Avg WT = 3.33**, **Avg TAT = 6.33**, **Context switches = 2**
- **Pros:** Very simple, zero starvation.
- **Cons:** **Convoy effect** — one long process at the front delays all short processes behind it.

### 2) SJF — Shortest Job First
- **Type:** Non-preemptive.
- **Rule:** Whenever the CPU becomes free, pick the arrived, unfinished process with the **smallest Burst Time (`BT`)** (tie-breaker: earlier `AT`).
- **Worked Example:**
  - `t=0`: Only `P1` arrived → runs `P1 (0→5)`.
  - `t=5`: `P2 (BT=3)` and `P3 (BT=1)` are waiting → `P3` is shorter → `P3 (5→6)`.
  - `t=6`: `P2 (6→9)`.
  - **Avg WT = 2.67**, **Avg TAT = 5.67**, **Context switches = 2**
- **Pros:** Optimal average waiting time for non-preemptive scheduling.
- **Cons:** **Starvation** for long jobs; in real OSes, exact future burst time is unknown.

### 3) SRTF — Shortest Remaining Time First
- **Type:** Preemptive (preemptive version of SJF).
- **Rule:** Every single time unit, run the arrived process with the **smallest remaining burst time (`rem[i]`)**. If a newly arrived process has strictly less remaining time, it preempts the running process.
- **Tie-breaker in our code:** Keep running the **currently active** process to avoid pointless context switches; otherwise pick earlier `AT`.
- **Worked Example:**
  - Timeline: `| P1 (0→1) | P2 (1→2) | P3 (2→3) | P2 (3→5) | P1 (5→9) |`
  - `P1`: CT=9, TAT=9, WT=4 · `P2`: CT=5, TAT=4, WT=1 · `P3`: CT=3, TAT=1, WT=0
  - **Avg WT = 1.67**, **Avg TAT = 4.67**, **Context switches = 4**
- **Pros:** Lowest possible average waiting time overall.
- **Cons:** More context switches; **starvation** for long jobs.

### 4) Priority Scheduling (Non-Preemptive & Preemptive)
- **Type:** Both supported via `priorityScheduling(procs, preemptive)`.
- **Rule:** Always pick the arrived process with the **highest priority** (in this project, **smallest priority number**).
  - **Non-Preemptive (`false`):** Running process finishes before the next highest-priority process starts.
  - **Preemptive (`true`):** A newly arrived higher-priority process immediately interrupts the running one.
- **Tie-breaker in our code:** Keep running the current process if tied; otherwise earlier `AT`.
- **Worked Example (Non-Preemptive):**
  - Timeline: `| P1 (0→5) | P2 (5→8) | P3 (8→9) |` → **Avg WT = 3.33**, **Avg TAT = 6.33**, **CS = 2**
- **Worked Example (Preemptive):**
  - Timeline: `| P1 (0→1) | P2 (1→4) | P1 (4→8) | P3 (8→9) |`
  - `P1`: CT=8, TAT=8, WT=3 · `P2`: CT=4, TAT=3, WT=0 · `P3`: CT=9, TAT=7, WT=6
  - **Avg WT = 3.00**, **Avg TAT = 6.00**, **CS = 3**
- **Pros:** Important/urgent jobs run first.
- **Cons:** **Starvation** for low-priority jobs (classic fix: **aging** — gradually boosting priority the longer a process waits).

### 5) Round Robin (`RR`)
- **Type:** Preemptive.
- **Rule:** Uses a **FIFO ready queue**. Each process runs for at most `q` (time quantum) units; if unfinished, it goes to the back of the queue.
- **Crucial detail in our code:** New arrivals during a slice are admitted (`admit()`) **before** the preempted process is pushed back into the queue.
- **Worked Example (`q = 2`):**
  - Timeline: `| P1 (0→2) | P2 (2→4) | P3 (4→5) | P1 (5→7) | P2 (7→8) | P1 (8→9) |`
  - `P1`: CT=9, TAT=9, WT=4 · `P2`: CT=8, TAT=7, WT=4 · `P3`: CT=5, TAT=3, WT=2
  - **Avg WT = 3.33**, **Avg TAT = 6.33**, **Context switches = 5**
- **Pros:** Fair, great **response time** for interactive systems, no starvation.
- **Cons:**
  - If `q` is **too small** → too many context switches (high overhead).
  - If `q` is **too large** → behaves just like FCFS.

---

## 3. Side-by-Side Comparison

| Algorithm | Preemptive? | Starvation? | Best For | Main Weakness |
| :--- | :--- | :--- | :--- | :--- |
| **FCFS** | No | No | Simple batch jobs | Convoy effect |
| **SJF** | No | Yes (long jobs) | Low avg WT without preemption | Needs burst prediction |
| **SRTF** | Yes | Yes (long jobs) | Minimum possible avg WT | Higher context switch overhead |
| **Priority** | Both | Yes (low priority) | Urgent/critical tasks | Starvation (needs aging) |
| **Round Robin** | Yes | No | Interactive / time-sharing | Sensitive to quantum `q` size |

---

## 4. Top Professor Questions & Short Answers

1. **Q: Why does `fcfs()` use `stable_sort` instead of `sort`?**
   **A:** To preserve the original input order when two processes have the same arrival time (`P1` before `P2`).

2. **Q: In Round Robin, when `P1` finishes its quantum at `t = 2` and `P3` also arrives at `t = 2`, who goes into the queue first?**
   **A:** **`P3` goes first.** Calling `admit()` *before* re-queueing `P1` ensures newly arrived processes don't get stuck behind the process that just ran.

3. **Q: What happens in Round Robin if `q` is very large vs. very small?**
   **A:** Very large `q` → behaves like **FCFS**. Very small `q` → feels responsive, **but** spends excessive overhead on context switches.

4. **Q: Which algorithm causes starvation, and how do real OSes fix it?**
   **A:** **SJF, SRTF, and Priority** can starve long or low-priority jobs. The classic fix is **aging** (gradually raising the priority of processes that wait a long time).

5. **Q: Why do `srtf()` and `priorityScheduling()` call `mergeSegments()` at the end?**
   **A:** Because they simulate **1 time unit at a time** (pushing `{"P1",0,1}, {"P1",1,2}`), and `mergeSegments()` combines consecutive slices of the same process into one clean Gantt segment (`{"P1",0,2}`).

6. **Q: Are `IDLE` periods counted as context switches in this project?**
   **A:** **No.** `calculateResults()` clears `previousProcess` during `IDLE`, so only direct transitions between two different processes increment `contextSwitches`.
