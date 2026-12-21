#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>

// Builds a horizontal table border like "+---------+--------+"
inline std::string border(const std::vector<int>& widths) {
    std::string out = "+";
    for (int w : widths) out += std::string(w, '-') + "+";
    return out;
}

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
    std::vector<int> blockOf;     // Assigned block index for each request (-1 if allocation failed)
    std::vector<int> leftAfter;   // Remaining free space in the chosen block right after allocation
    std::vector<int> used;        // Total allocated space inside each block
};

// Runs a memory allocation strategy ("FIRSTFIT", "BESTFIT", or "WORSTFIT")
// without mutating MemoryManager, and returns the allocation mapping and usage.
inline MemResult allocate(const MemoryManager& m, const std::string& strat) {
    int nb = m.blocks.size(), nr = m.reqs.size();
    MemResult r;
    r.blockOf.assign(nr, -1);
    r.leftAfter.assign(nr, 0);
    r.used.assign(nb, 0);

    // Try to place each request one by one using the selected strategy
    for (int i = 0; i < nr; i++) {
        int sz = m.reqs[i].size, pick = -1;

        // Scan all blocks to find a suitable candidate
        for (int j = 0; j < nb; j++) {
            int freeSp = m.blocks[j].size - r.used[j];
            if (freeSp < sz) continue;                        // Skip blocks without enough free space
            if (strat == "FIRSTFIT") { pick = j; break; }     // First Fit: take the first block that fits
            if (pick == -1) { pick = j; continue; }
            int pickFree = m.blocks[pick].size - r.used[pick];
            if (strat == "BESTFIT"  && freeSp < pickFree) pick = j;   // Best Fit: smallest sufficient hole
            if (strat == "WORSTFIT" && freeSp > pickFree) pick = j;   // Worst Fit: largest sufficient hole
        }

        // Commit the request to the chosen block if one was found
        if (pick != -1) {
            r.used[pick] += sz;
            r.blockOf[i] = pick;
            r.leftAfter[i] = m.blocks[pick].size - r.used[pick];
        }
    }
    return r;
}

// Converts an internal strategy key into a human-readable display title
inline std::string strategyTitle(const std::string& s) {
    if (s == "FIRSTFIT") return "First Fit";
    if (s == "BESTFIT")  return "Best Fit";
    return "Worst Fit";
}

// Aggregated summary metrics for a single memory allocation run
struct MemStats { int allocated = 0, failed = 0, totalFree = 0, largest = 0; };

// Computes allocation counts, total remaining free memory, and largest free hole
inline MemStats memStats(const MemoryManager& m, const MemResult& r) {
    MemStats s;

    // Count succeeded vs. failed requests
    for (int b : r.blockOf) { if (b >= 0) s.allocated++; else s.failed++; }

    // Sum total free space across all blocks and track the largest single hole
    for (size_t j = 0; j < m.blocks.size(); j++) {
        int f = m.blocks[j].size - r.used[j];
        s.totalFree += f;
        s.largest = std::max(s.largest, f);
    }
    return s;
}

// Prints the current list of registered memory blocks and pending requests
inline void printMemoryState(const MemoryManager& m) {
    std::vector<int> w = {9, 8};

    // Print Memory Blocks table
    std::cout << "\nMemory Blocks\n" << border(w) << "\n" << row({"Block", "Size"}, w) << "\n" << border(w) << "\n";
    for (const auto& b : m.blocks)
        std::cout << row({"B" + std::to_string(b.id), std::to_string(b.size)}, w) << "\n";
    std::cout << border(w) << "\n";

    // Print Requests table
    std::cout << "\nRequests\n" << border(w) << "\n" << row({"Request", "Size"}, w) << "\n" << border(w) << "\n";
    for (const auto& q : m.reqs)
        std::cout << row({"R" + std::to_string(q.id), std::to_string(q.size)}, w) << "\n";
    std::cout << border(w) << "\n";
}

// Prints full allocation results: per-request placement, per-block usage, and summary stats
inline void printMemResult(const MemoryManager& m, const MemResult& r, const std::string& strat) {
    std::cout << "\nMemory Allocation - " << strategyTitle(strat) << "\n";

    // 1. Per-request allocation table (shows which block each request received or FAILED)
    std::vector<int> w1 = {9, 8, 8, 12};
    std::cout << border(w1) << "\n" << row({"Request", "Size", "Block", "Free After"}, w1) << "\n" << border(w1) << "\n";
    for (size_t i = 0; i < m.reqs.size(); i++) {
        bool ok = r.blockOf[i] >= 0;
        std::cout << row({"R" + std::to_string(m.reqs[i].id), std::to_string(m.reqs[i].size),
                          ok ? "B" + std::to_string(m.blocks[r.blockOf[i]].id) : "-",
                          ok ? std::to_string(r.leftAfter[i]) : "FAILED"}, w1) << "\n";
    }
    std::cout << border(w1) << "\n";

    // 2. Build comma-separated request lists for each block and size the last column dynamically
    std::vector<std::string> lists(m.blocks.size());
    size_t maxLen = 8;
    for (size_t i = 0; i < m.reqs.size(); i++)
        if (r.blockOf[i] >= 0) {
            std::string& l = lists[r.blockOf[i]];
            l += (l.empty() ? "" : ", ") + ("R" + std::to_string(m.reqs[i].id));
        }
    for (auto& l : lists) { if (l.empty()) l = "-"; maxLen = std::max(maxLen, l.size()); }

    // 3. Per-block memory utilization table (Used, Free, and assigned Requests)
    std::vector<int> w2 = {8, 8, 8, 8, (int)maxLen + 2};
    std::cout << "\nMemory After Allocation\n" << border(w2) << "\n"
              << row({"Block", "Size", "Used", "Free", "Requests"}, w2) << "\n" << border(w2) << "\n";
    for (size_t j = 0; j < m.blocks.size(); j++)
        std::cout << row({"B" + std::to_string(m.blocks[j].id), std::to_string(m.blocks[j].size),
                          std::to_string(r.used[j]), std::to_string(m.blocks[j].size - r.used[j]), lists[j]}, w2) << "\n";
    std::cout << border(w2) << "\n";

    // 4. Overall allocation summary metrics
    MemStats s = memStats(m, r);
    std::vector<int> w3 = {24, 10};
    std::cout << "\nSummary\n" << border(w3) << "\n"
              << row({"Allocated Requests", std::to_string(s.allocated)}, w3) << "\n"
              << row({"Failed Requests", std::to_string(s.failed)}, w3) << "\n"
              << row({"Total Free Memory", std::to_string(s.totalFree)}, w3) << "\n"
              << row({"Largest Free Hole", std::to_string(s.largest)}, w3) << "\n"
              << border(w3) << "\n";
}

// Runs First Fit, Best Fit, and Worst Fit on the same MemoryManager state
// and prints a side-by-side comparison table highlighting the best performer(s).
inline void printMemCompare(const MemoryManager& m) {
    std::vector<std::string> strats = {"FIRSTFIT", "BESTFIT", "WORSTFIT"};
    std::vector<int> w = {14, 11, 8, 11, 14};
    std::cout << "\nStrategy Comparison\n" << border(w) << "\n"
              << row({"Strategy", "Allocated", "Failed", "Free Left", "Largest Hole"}, w) << "\n" << border(w) << "\n";

    // Evaluate all three strategies and find the maximum number of allocated requests
    int best = -1; std::string names;
    std::vector<MemStats> all;
    for (const auto& st : strats) all.push_back(memStats(m, allocate(m, st)));
    for (const auto& s : all) best = std::max(best, s.allocated);

    // Print each strategy's row and collect all strategies that tied for best
    for (size_t i = 0; i < strats.size(); i++) {
        std::cout << row({strategyTitle(strats[i]), std::to_string(all[i].allocated), std::to_string(all[i].failed),
                          std::to_string(all[i].totalFree), std::to_string(all[i].largest)}, w) << "\n";
        if (all[i].allocated == best) names += (names.empty() ? "" : ", ") + strategyTitle(strats[i]);
    }
    std::cout << border(w) << "\nMost requests allocated: " << names << "\n";
}
