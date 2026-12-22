# Codebase Notes: `src/Memory.h`

Complete, line-by-line walkthrough of [Memory.h](file:///f:/Projects/College%20Projects/OS/interactive-cpu-scheduling-simulator-os-project/src/Memory.h) with every code block included, explained in plain English, plus C++ syntax notes (compared to Java where helpful).

---

## Big Picture (What This File Does)

`Memory.h` is a **header-only** module that simulates **dynamic contiguous memory allocation** with three strategies:
- **First Fit** — pick the first free block big enough.
- **Best Fit** — pick the smallest free block big enough.
- **Worst Fit** — pick the biggest free block available.

It is organized into 4 layers:
1. **Table formatting helpers:** `border()`, `row()`
2. **Data structures:** `MemBlock`, `MemRequest`, `MemoryManager`, `MemResult`, `MemStats`
3. **Core logic (no printing):** `allocate()`, `strategyTitle()`, `memStats()`
4. **Printing functions:** `printMemoryState()`, `printMemResult()`, `printMemCompare()`

---

## 1. Header Guard & Includes (Lines 1–5)

```cpp
#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
```

### Line-by-Line
- `#pragma once` — Tells the compiler: "Only include this file **once** per `.cpp` file, even if multiple headers `#include "Memory.h"`." Prevents duplicate definition errors.
- `#include <vector>` — Gives us `std::vector` (resizable array, like Java's `ArrayList`).
- `#include <string>` — Gives us `std::string` and `std::to_string()`.
- `#include <iostream>` — Gives us `std::cout` for printing.
- `#include <algorithm>` — Gives us `std::max()`.

### Syntax Note
- Everything in the C++ standard library lives in the `std` namespace, so we write `std::vector`, `std::string`, `std::cout`. (This file intentionally does **not** use `using namespace std;` at the top, which is good practice in header files.)

---

## 2. Table Drawing Helper: `border()` (Lines 7–12)

```cpp
// Builds a horizontal table border like "+---------+--------+"
inline std::string border(const std::vector<int>& widths) {
    std::string out = "+";
    for (int w : widths) out += std::string(w, '-') + "+";
    return out;
}
```

### Purpose
Creates a horizontal separator line for ASCII tables matching the exact width of each column.
Example: `border({9, 8})` returns `"+---------+--------+"`.

### Line-by-Line
- `inline std::string border(const std::vector<int>& widths)` — Declares a function returning a `std::string`.
- `std::string out = "+";` — Starts the line with the left corner `+`.
- `for (int w : widths) out += std::string(w, '-') + "+";` — For each column width `w`, adds `w` dashes followed by `+`.
- `return out;` — Returns the completed border string.

### Syntax Notes
- **`inline`** — Required when putting a full function body inside a `.h` file. It prevents "multiple definition" linker errors if two `.cpp` files both `#include "Memory.h"`.
- **`const std::vector<int>& widths`** — Pass by **const reference**:
  - `&` = don't copy the vector (faster).
  - `const` = promise not to modify the caller's vector.
- **`for (int w : widths)`** — Range-based `for` loop (same as Java's `for (int w : widths)`).
- **`std::string(w, '-')`** — String constructor that repeats the character `'-'` `w` times.

---

## 3. Table Drawing Helper: `row()` (Lines 14–26)

```cpp
// Formats one table row with left-aligned cells padded to each column width
inline std::string row(const std::vector<std::string>& cols, const std::vector<int>& widths) {
    std::string out = "|";
    for (size_t i = 0; i < cols.size() && i < widths.size(); i++) {
        std::string cell = " " + cols[i];
        if (static_cast<int>(cell.size()) < widths[i])
            cell += std::string(widths[i] - cell.size(), ' ');
        else
            cell = cell.substr(0, widths[i]);
        out += cell + "|";
    }
    return out;
}
```

### Purpose
Formats one row of an ASCII table so every cell lines up cleanly under `border()`.
Example: `row({"B1", "500"}, {9, 8})` returns `"| B1      | 500    |"`.

### Line-by-Line
- `std::string out = "|";` — Starts the row with the left border `|`.
- `for (size_t i = 0; i < cols.size() && i < widths.size(); i++)` — Loops through each column, stopping early if either vector runs out (prevents out-of-bounds access).
- `std::string cell = " " + cols[i];` — Adds 1 leading space for visual padding.
- `if (static_cast<int>(cell.size()) < widths[i])` — If the text is shorter than the column width...
- `    cell += std::string(widths[i] - cell.size(), ' ');` — ...pad the right side with spaces.
- `else` — Otherwise (text is equal to or longer than column width)...
- `    cell = cell.substr(0, widths[i]);` — ...truncate it so it doesn't break the table border.
- `out += cell + "|";` — Appends the cell and its closing `|`.
- `return out;` — Returns the finished row.

### Syntax Notes
- **`size_t`** — Unsigned integer type used for sizes and vector indexes (`.size()` returns `size_t`).
- **`static_cast<int>(cell.size())`** — Converts `size_t` (unsigned) to `int` (signed) to avoid compiler `-Wsign-compare` warnings when comparing with `widths[i]` (`int`).
- **`.substr(start, length)`** — Cuts a substring starting at index `0` with length `widths[i]`.

---

## 4. Data Structures (Lines 28–46)

```cpp
// Represents a single fixed-size memory block (partition)
struct MemBlock   { int id; int size; };

// Represents a single memory allocation request
struct MemRequest { int id; int size; };

// Holds all registered memory blocks, incoming requests, and auto-increment IDs
struct MemoryManager {
    std::vector<MemBlock> blocks;
    std::vector<MemRequest> reqs;
    int nextBlock = 1, nextReq = 1;
};

// Stores the outcome of running an allocation strategy
struct MemResult {
    std::vector<int> assignedBlockIndex;   // Assigned block index for each request (-1 if allocation failed)
    std::vector<int> remainingSpaceAfter;  // Remaining free space in the chosen block right after allocation
    std::vector<int> usedSpace;            // Total allocated space inside each block
};
```

### Purpose
Defines the plain data containers for blocks, requests, the manager holding user input, and the result of running a strategy.

### Line-by-Line
- `struct MemBlock { int id; int size; };` — One memory block (e.g., `B1` with size `100`).
- `struct MemRequest { int id; int size; };` — One incoming request (e.g., `R1` asking for `212`).
- `MemoryManager`:
  - `blocks` — All registered blocks in order.
  - `reqs` — All registered requests in order.
  - `nextBlock = 1, nextReq = 1;` — Counters for auto-generating IDs (`B1, B2, ...` and `R1, R2, ...`).
- `MemResult` (parallel vectors representing one run):
  - `assignedBlockIndex[reqIndex]` — Index into `memory.blocks` where request `reqIndex` was placed, or **`-1`** if it failed.
  - `remainingSpaceAfter[reqIndex]` — How much free space was left in that block **right after** placing that request.
  - `usedSpace[blockIndex]` — Total bytes used inside block `blockIndex` after all requests finish.

### Syntax Notes
- **`struct` vs `class` in C++:** Identical, except `struct` members are **`public` by default** (great for simple data holders).
- Notice the semicolon `;` at the end of every `struct` definition in C++ (unlike Java!).
- **Default member initializers** (`int nextBlock = 1`) — When you create `MemoryManager mem;`, `nextBlock` and `nextReq` automatically start at `1`.

---

## 5. Core Allocation Algorithm: `allocate()` (Lines 48–81)

```cpp
// Runs a memory allocation strategy ("FIRSTFIT", "BESTFIT", or "WORSTFIT")
// without mutating MemoryManager, and returns the allocation mapping and usage.
inline MemResult allocate(const MemoryManager& memory, const std::string& strategy) {
    int blockCount = memory.blocks.size();
    int requestCount = memory.reqs.size();
    MemResult result;
    result.assignedBlockIndex.assign(requestCount, -1);
    result.remainingSpaceAfter.assign(requestCount, 0);
    result.usedSpace.assign(blockCount, 0);

    // Try to place each request one by one using the selected strategy
    for (int reqIndex = 0; reqIndex < requestCount; reqIndex++) {
        int requestSize = memory.reqs[reqIndex].size;
        int chosenBlockIndex = -1;

        // Scan all blocks to find a suitable candidate
        for (int blockIndex = 0; blockIndex < blockCount; blockIndex++) {
            int availableSpace = memory.blocks[blockIndex].size - result.usedSpace[blockIndex];
            if (availableSpace < requestSize) continue;                            // Skip blocks without enough free space
            if (strategy == "FIRSTFIT") { chosenBlockIndex = blockIndex; break; }  // First Fit: take the first block that fits
            if (chosenBlockIndex == -1) { chosenBlockIndex = blockIndex; continue; }
            int chosenAvailableSpace = memory.blocks[chosenBlockIndex].size - result.usedSpace[chosenBlockIndex];
            if (strategy == "BESTFIT"  && availableSpace < chosenAvailableSpace) chosenBlockIndex = blockIndex;  // Best Fit: smallest sufficient hole
            if (strategy == "WORSTFIT" && availableSpace > chosenAvailableSpace) chosenBlockIndex = blockIndex;  // Worst Fit: largest sufficient hole
        }

        // Commit the request to the chosen block if one was found
        if (chosenBlockIndex != -1) {
            result.usedSpace[chosenBlockIndex] += requestSize;
            result.assignedBlockIndex[reqIndex] = chosenBlockIndex;
            result.remainingSpaceAfter[reqIndex] = memory.blocks[chosenBlockIndex].size - result.usedSpace[chosenBlockIndex];
        }
    }
    return result;
}
```

### Purpose
Simulates placing every request into the available blocks according to `"FIRSTFIT"`, `"BESTFIT"`, or `"WORSTFIT"`.
Because `memory` is `const`, running `allocate()` **never modifies** the original `MemoryManager`—so `compare` can run all three strategies fairly on the same input.

### Line-by-Line
- `int blockCount = memory.blocks.size();` / `requestCount` — Stores how many blocks and requests exist.
- `MemResult result;` — Creates an empty result object.
- `result.assignedBlockIndex.assign(requestCount, -1);` — Fills vector with `requestCount` copies of `-1` (assume every request fails until placed).
- `result.remainingSpaceAfter.assign(requestCount, 0);` — Fills with `0`s.
- `result.usedSpace.assign(blockCount, 0);` — Initially, `0` bytes are used in every block.
- **Outer loop** (`reqIndex`): Processes requests one by one in order.
  - `requestSize` — How much memory this request needs.
  - `chosenBlockIndex = -1;` — No block picked yet.
- **Inner loop** (`blockIndex`): Checks every block from `0` to `blockCount - 1`.
  - `availableSpace = memory.blocks[blockIndex].size - result.usedSpace[blockIndex];` — Free space left inside this block.
  - `if (availableSpace < requestSize) continue;` — Too small → skip to next block.
  - `if (strategy == "FIRSTFIT") { chosenBlockIndex = blockIndex; break; }` — **First Fit** picks the first block that fits and **stops searching immediately** (`break`).
  - `if (chosenBlockIndex == -1) { chosenBlockIndex = blockIndex; continue; }` — For Best/Worst Fit, remember the **first valid block** as the current best candidate.
  - `chosenAvailableSpace` — Free space of the current best candidate.
  - `BESTFIT`: If the new block's free space is **smaller** than the current candidate's, switch to it (tighter fit).
  - `WORSTFIT`: If the new block's free space is **larger** than the current candidate's, switch to it (biggest hole).
- **Commit step** (`if (chosenBlockIndex != -1)`):
  - `result.usedSpace[chosenBlockIndex] += requestSize;` — Deducts space by adding to `usedSpace`.
    *(Note: this lets multiple requests share the remaining space inside the same block—like dynamic partitioning!)*
  - `result.assignedBlockIndex[reqIndex] = chosenBlockIndex;` — Records which block this request got.
  - `result.remainingSpaceAfter[reqIndex] = ...;` — Saves remaining free space right after this placement.
- `return result;` — Returns the completed outcome.

### Syntax Notes
- **`.assign(count, value)`** — Resizes a vector to `count` elements and sets every element to `value`.
- **`continue`** — Skips the rest of the current loop iteration and jumps to the next iteration.
- **`break`** — Exits the inner `for` loop immediately (only used by `FIRSTFIT`).

---

## 6. Display Name Helper: `strategyTitle()` (Lines 83–88)

```cpp
// Converts an internal strategy key into a human-readable display title
inline std::string strategyTitle(const std::string& strategy) {
    if (strategy == "FIRSTFIT") return "First Fit";
    if (strategy == "BESTFIT")  return "Best Fit";
    return "Worst Fit";
}
```

### Purpose
Turns uppercase internal keys (`"FIRSTFIT"`, `"BESTFIT"`, `"WORSTFIT"`) into nice titles (`"First Fit"`, `"Best Fit"`, `"Worst Fit"`) for printing.

---

## 7. Summary Metrics: `MemStats` & `memStats()` (Lines 90–116)

```cpp
// Aggregated summary metrics for a single memory allocation run
struct MemStats {
    int allocatedCount = 0;
    int failedCount = 0;
    int totalFreeMemory = 0;
    int largestFreeHole = 0;
};

// Computes allocation counts, total remaining free memory, and largest free hole
inline MemStats memStats(const MemoryManager& memory, const MemResult& result) {
    MemStats stats;

    // Count succeeded vs. failed requests
    for (int assignedIndex : result.assignedBlockIndex) {
        if (assignedIndex >= 0) stats.allocatedCount++;
        else stats.failedCount++;
    }

    // Sum total free space across all blocks and track the largest single hole
    for (size_t blockIndex = 0; blockIndex < memory.blocks.size(); blockIndex++) {
        int freeSpace = memory.blocks[blockIndex].size - result.usedSpace[blockIndex];
        stats.totalFreeMemory += freeSpace;
        stats.largestFreeHole = std::max(stats.largestFreeHole, freeSpace);
    }
    return stats;
}
```

### Purpose
Computes 4 summary numbers from a `MemResult`:
- `allocatedCount` — How many requests succeeded.
- `failedCount` — How many requests failed.
- `totalFreeMemory` — Sum of free space across **all** blocks.
- `largestFreeHole` — Size of the **single biggest** remaining free hole.

*(OS concept: if `totalFreeMemory >= requestSize` but `largestFreeHole < requestSize`, the request failed because of **external fragmentation**!)*

### Syntax Notes
- **`std::max(a, b)`** — Returns the larger of `a` and `b` (from `<algorithm>`).

---

## 8. Print Input State: `printMemoryState()` (Lines 118–135)

```cpp
// Prints the current list of registered memory blocks and pending requests
inline void printMemoryState(const MemoryManager& memory) {
    std::vector<int> columnWidths = {9, 8};

    // Print Memory Blocks table
    std::cout << "\nMemory Blocks\n" << border(columnWidths) << "\n"
              << row({"Block", "Size"}, columnWidths) << "\n" << border(columnWidths) << "\n";
    for (const auto& block : memory.blocks)
        std::cout << row({"B" + std::to_string(block.id), std::to_string(block.size)}, columnWidths) << "\n";
    std::cout << border(columnWidths) << "\n";

    // Print Requests table
    std::cout << "\nRequests\n" << border(columnWidths) << "\n"
              << row({"Request", "Size"}, columnWidths) << "\n" << border(columnWidths) << "\n";
    for (const auto& request : memory.reqs)
        std::cout << row({"R" + std::to_string(request.id), std::to_string(request.size)}, columnWidths) << "\n";
    std::cout << border(columnWidths) << "\n";
}
```

### Purpose
Displays two tables for the `display memory` command: all registered blocks and all registered requests.

### Syntax Notes
- **`{9, 8}`** — Brace initialization (creates a `std::vector<int>` with 2 elements: `9` and `8`).
- **`const auto& block`** — Compiler deduces `block`'s type (`const MemBlock&`) automatically without copying.
- **`std::to_string(x)`** — Converts an `int` to a `std::string` so it can be concatenated with `"B"` or `"R"`.

---

## 9. Print One Strategy's Result: `printMemResult()` (Lines 137–192)

```cpp
// Prints full allocation results: per-request placement, per-block usage, and summary stats
inline void printMemResult(const MemoryManager& memory, const MemResult& result, const std::string& strategy) {
    std::cout << "\nMemory Allocation - " << strategyTitle(strategy) << "\n";

    // 1. Per-request allocation table (shows which block each request received or FAILED)
    std::vector<int> requestTableWidths = {9, 8, 8, 12};
    std::cout << border(requestTableWidths) << "\n"
              << row({"Request", "Size", "Block", "Free After"}, requestTableWidths) << "\n"
              << border(requestTableWidths) << "\n";
    for (size_t reqIndex = 0; reqIndex < memory.reqs.size(); reqIndex++) {
        bool isAllocated = result.assignedBlockIndex[reqIndex] >= 0;
        std::cout << row({"R" + std::to_string(memory.reqs[reqIndex].id),
                          std::to_string(memory.reqs[reqIndex].size),
                          isAllocated ? "B" + std::to_string(memory.blocks[result.assignedBlockIndex[reqIndex]].id) : "-",
                          isAllocated ? std::to_string(result.remainingSpaceAfter[reqIndex]) : "FAILED"},
                         requestTableWidths) << "\n";
    }
    std::cout << border(requestTableWidths) << "\n";

    // 2. Build comma-separated request lists for each block and size the last column dynamically
    std::vector<std::string> assignedRequestsPerBlock(memory.blocks.size());
    size_t maxRequestsColWidth = 8;
    for (size_t reqIndex = 0; reqIndex < memory.reqs.size(); reqIndex++)
        if (result.assignedBlockIndex[reqIndex] >= 0) {
            std::string& requestList = assignedRequestsPerBlock[result.assignedBlockIndex[reqIndex]];
            requestList += (requestList.empty() ? "" : ", ") + ("R" + std::to_string(memory.reqs[reqIndex].id));
        }
    for (auto& requestList : assignedRequestsPerBlock) {
        if (requestList.empty()) requestList = "-";
        maxRequestsColWidth = std::max(maxRequestsColWidth, requestList.size());
    }

    // 3. Per-block memory utilization table (Used, Free, and assigned Requests)
    std::vector<int> blockTableWidths = {8, 8, 8, 8, static_cast<int>(maxRequestsColWidth) + 2};
    std::cout << "\nMemory After Allocation\n" << border(blockTableWidths) << "\n"
              << row({"Block", "Size", "Used", "Free", "Requests"}, blockTableWidths) << "\n"
              << border(blockTableWidths) << "\n";
    for (size_t blockIndex = 0; blockIndex < memory.blocks.size(); blockIndex++)
        std::cout << row({"B" + std::to_string(memory.blocks[blockIndex].id),
                          std::to_string(memory.blocks[blockIndex].size),
                          std::to_string(result.usedSpace[blockIndex]),
                          std::to_string(memory.blocks[blockIndex].size - result.usedSpace[blockIndex]),
                          assignedRequestsPerBlock[blockIndex]},
                         blockTableWidths) << "\n";
    std::cout << border(blockTableWidths) << "\n";

    // 4. Overall allocation summary metrics
    MemStats stats = memStats(memory, result);
    std::vector<int> summaryTableWidths = {24, 10};
    std::cout << "\nSummary\n" << border(summaryTableWidths) << "\n"
              << row({"Allocated Requests", std::to_string(stats.allocatedCount)}, summaryTableWidths) << "\n"
              << row({"Failed Requests", std::to_string(stats.failedCount)}, summaryTableWidths) << "\n"
              << row({"Total Free Memory", std::to_string(stats.totalFreeMemory)}, summaryTableWidths) << "\n"
              << row({"Largest Free Hole", std::to_string(stats.largestFreeHole)}, summaryTableWidths) << "\n"
              << border(summaryTableWidths) << "\n";
}
```

### Purpose
Prints the full report for `run FirstFit|BestFit|WorstFit` in 4 parts:
1. **Per-request table:** Which block each request got (`B2`) or `-` / `FAILED`.
2. **Build request lists:** Groups requests by block (e.g., `"R1, R3"`) and measures the longest string so the last column never overflows.
3. **Per-block table:** Shows `Size`, `Used`, `Free`, and the list of `Requests` inside each block.
4. **Summary table:** Calls `memStats()` and prints the 4 overall metrics.

### Syntax Notes
- **Ternary operator:** `condition ? valueIfTrue : valueIfFalse`
  - Example: `requestList.empty() ? "" : ", "` avoids adding a leading comma before the first request (`"R1, R3"` instead of `", R1, R3"`).
- **Reference alias:** `std::string& requestList = assignedRequestsPerBlock[...];`
  - Creates a nickname pointing directly to the string **inside** the vector so `requestList += ...` modifies the vector element in place (no copy).
- **Note the `auto&` (without `const`)** in `for (auto& requestList : assignedRequestsPerBlock)` — because we modify empty lists to `"-"`.

---

## 10. Compare All 3 Strategies: `printMemCompare()` (Lines 194–222)

```cpp
// Runs First Fit, Best Fit, and Worst Fit on the same MemoryManager state
// and prints a side-by-side comparison table highlighting the best performer(s).
inline void printMemCompare(const MemoryManager& memory) {
    std::vector<std::string> strategies = {"FIRSTFIT", "BESTFIT", "WORSTFIT"};
    std::vector<int> columnWidths = {14, 11, 8, 11, 14};
    std::cout << "\nStrategy Comparison\n" << border(columnWidths) << "\n"
              << row({"Strategy", "Allocated", "Failed", "Free Left", "Largest Hole"}, columnWidths) << "\n"
              << border(columnWidths) << "\n";

    // Evaluate all three strategies and find the maximum number of allocated requests
    int maxAllocated = -1;
    std::string bestStrategyNames;
    std::vector<MemStats> allStats;
    for (const auto& strategy : strategies) allStats.push_back(memStats(memory, allocate(memory, strategy)));
    for (const auto& stats : allStats) maxAllocated = std::max(maxAllocated, stats.allocatedCount);

    // Print each strategy's row and collect all strategies that tied for best
    for (size_t index = 0; index < strategies.size(); index++) {
        std::cout << row({strategyTitle(strategies[index]),
                          std::to_string(allStats[index].allocatedCount),
                          std::to_string(allStats[index].failedCount),
                          std::to_string(allStats[index].totalFreeMemory),
                          std::to_string(allStats[index].largestFreeHole)},
                         columnWidths) << "\n";
        if (allStats[index].allocatedCount == maxAllocated)
            bestStrategyNames += (bestStrategyNames.empty() ? "" : ", ") + strategyTitle(strategies[index]);
    }
    std::cout << border(columnWidths) << "\nMost requests allocated: " << bestStrategyNames << "\n";
}
```

### Purpose
Runs `allocate()` + `memStats()` for all 3 strategies on the exact same `memory` input, prints a side-by-side table, and lists whichever strategy (or strategies, if tied) allocated the most requests.

### Line-by-Line
- `strategies` — Vector holding the 3 strategy keys.
- First loop: calls `memStats(memory, allocate(memory, strategy))` for each strategy and appends the result to `allStats`.
- Second loop: finds the highest `allocatedCount` (`maxAllocated`).
- Third loop: prints each strategy's row, and if it matched `maxAllocated`, adds its display name to `bestStrategyNames` (comma-separated in case of a tie).

---

## Quick Trace Example (To Verify You Get It)

Suppose:
- **Blocks:** `B1 = 100`, `B2 = 500`, `B3 = 200`
- **Requests:** `R1 = 212`, `R2 = 417`, `R3 = 112`

| Strategy | R1 (212) | R2 (417) | R3 (112) | Remaining Free (B1, B2, B3) | Total Free | Largest Hole |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **First Fit** | `B2` (leaves `288`) | `FAILED` | `B2` (leaves `176`) | `100, 176, 200` | `476` | `200` |
| **Best Fit** | `B2` (leaves `288`) | `FAILED` | `B3` (leaves `88`) | `100, 288, 88` | `476` | `288` |
| **Worst Fit** | `B2` (leaves `288`) | `FAILED` | `B2` (leaves `176`) | `100, 176, 200` | `476` | `200` |

**Why did `R2 (417)` fail in all three?**
Total free memory before `R2` was `100 + 288 + 200 = 588` (more than `417`), **but** no single hole was `>= 417`. That's **external fragmentation**!

---

[← Back to Index](code_base_notes.md)
