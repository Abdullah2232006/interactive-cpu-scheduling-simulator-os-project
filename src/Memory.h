#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include "Tui.h"

// Builds a horizontal table border like "+---------+--------+"
inline std::string border(const std::vector<int>& widths) {
    std::string out = "+";
    for (int w : widths) out += std::string(w, '-') + "+";
    return out;
}

// Formats a single left-aligned cell padded to the given width (no ANSI inside)
inline std::string formatCell(const std::string& text, int width) {
    std::string cell = " " + text;
    if (static_cast<int>(cell.size()) < width)
        cell += std::string(width - cell.size(), ' ');
    else
        cell = cell.substr(0, width);
    return cell;
}

// Formats one table row with left-aligned cells padded to each column width
inline std::string row(const std::vector<std::string>& cols, const std::vector<int>& widths) {
    std::string out = "|";
    for (size_t i = 0; i < cols.size() && i < widths.size(); i++) {
        out += formatCell(cols[i], widths[i]) + "|";
    }
    return out;
}

// Renders a color-coded UTF-8 usage bar such as "[████████░░░░] 67%"
inline std::string usageBar(int used, int total, int barWidth = 12) {
    double ratio = (total > 0) ? static_cast<double>(used) / static_cast<double>(total) : 0.0;
    ratio = std::max(0.0, std::min(1.0, ratio));
    int filled = static_cast<int>(ratio * barWidth + 0.5);
    int pct = static_cast<int>(ratio * 100.0 + 0.5);

    const char* color = tui::GREEN;
    if (pct > 90) color = tui::RED;
    else if (pct >= 70) color = tui::YELLOW;

    std::string bar = std::string(tui::DIM) + "[" + tui::RESET + color;
    for (int i = 0; i < filled; ++i) bar += "\xE2\x96\x88"; // █
    bar += std::string(tui::DIM);
    for (int i = filled; i < barWidth; ++i) bar += "\xE2\x96\x91"; // ░
    bar += std::string(tui::RESET) + tui::DIM + "]" + tui::RESET + " " + color
           + std::to_string(pct) + "%" + tui::RESET;
    return bar;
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
    std::vector<int> assignedBlockIndex;   // Assigned block index for each request (-1 if allocation failed)
    std::vector<int> remainingSpaceAfter;  // Remaining free space in the chosen block right after allocation
    std::vector<int> usedSpace;            // Total allocated space inside each block
};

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

// Converts an internal strategy key into a human-readable display title
inline std::string strategyTitle(const std::string& strategy) {
    if (strategy == "FIRSTFIT") return "First Fit";
    if (strategy == "BESTFIT")  return "Best Fit";
    return "Worst Fit";
}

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

// Prints the current list of registered memory blocks and pending requests
inline void printMemoryState(const MemoryManager& memory) {
    std::vector<int> columnWidths = {9, 8};

    // Print Memory Blocks table
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Memory Blocks" << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n"
              << tui::BOLD << row({"Block", "Size"}, columnWidths) << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n";
    for (const auto& block : memory.blocks)
        std::cout << row({"B" + std::to_string(block.id), std::to_string(block.size)}, columnWidths) << "\n";
    std::cout << tui::DIM << border(columnWidths) << tui::RESET << "\n";

    // Print Requests table
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Requests" << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n"
              << tui::BOLD << row({"Request", "Size"}, columnWidths) << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n";
    for (const auto& request : memory.reqs)
        std::cout << row({"R" + std::to_string(request.id), std::to_string(request.size)}, columnWidths) << "\n";
    std::cout << tui::DIM << border(columnWidths) << tui::RESET << "\n";
}

// Prints full allocation results: per-request placement, per-block usage, and summary stats
inline void printMemResult(const MemoryManager& memory, const MemResult& result, const std::string& strategy) {
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Memory Allocation - " << strategyTitle(strategy) << tui::RESET << "\n";

    // 1. Per-request allocation table (shows which block each request received or FAILED)
    std::vector<int> requestTableWidths = {9, 8, 8, 12};
    std::cout << tui::DIM << border(requestTableWidths) << tui::RESET << "\n"
              << tui::BOLD << row({"Request", "Size", "Block", "Free After"}, requestTableWidths) << tui::RESET << "\n"
              << tui::DIM << border(requestTableWidths) << tui::RESET << "\n";
    for (size_t reqIndex = 0; reqIndex < memory.reqs.size(); reqIndex++) {
        bool isAllocated = result.assignedBlockIndex[reqIndex] >= 0;
        std::string reqStr   = "R" + std::to_string(memory.reqs[reqIndex].id);
        std::string sizeStr  = std::to_string(memory.reqs[reqIndex].size);
        std::string blockStr = isAllocated ? "B" + std::to_string(memory.blocks[result.assignedBlockIndex[reqIndex]].id) : "-";
        std::string freeStr  = isAllocated ? std::to_string(result.remainingSpaceAfter[reqIndex]) : "FAILED";

        std::cout << tui::DIM << "|" << tui::RESET << formatCell(reqStr, requestTableWidths[0])
                  << tui::DIM << "|" << tui::RESET << formatCell(sizeStr, requestTableWidths[1])
                  << tui::DIM << "|" << tui::RESET
                  << (isAllocated ? tui::GREEN : tui::DIM) << formatCell(blockStr, requestTableWidths[2]) << tui::RESET
                  << tui::DIM << "|" << tui::RESET
                  << (isAllocated ? "" : std::string(tui::RED) + tui::BOLD) << formatCell(freeStr, requestTableWidths[3]) << tui::RESET
                  << tui::DIM << "|" << tui::RESET << "\n";
    }
    std::cout << tui::DIM << border(requestTableWidths) << tui::RESET << "\n";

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

    // 3. Per-block memory utilization table (Used, Free, and assigned Requests) + usage bar
    std::vector<int> blockTableWidths = {8, 8, 8, 8, static_cast<int>(maxRequestsColWidth) + 2};
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Memory After Allocation" << tui::RESET << "\n"
              << tui::DIM << border(blockTableWidths) << tui::RESET << "\n"
              << tui::BOLD << row({"Block", "Size", "Used", "Free", "Requests"}, blockTableWidths) << tui::RESET << "\n"
              << tui::DIM << border(blockTableWidths) << tui::RESET << "\n";
    for (size_t blockIndex = 0; blockIndex < memory.blocks.size(); blockIndex++) {
        std::cout << row({"B" + std::to_string(memory.blocks[blockIndex].id),
                          std::to_string(memory.blocks[blockIndex].size),
                          std::to_string(result.usedSpace[blockIndex]),
                          std::to_string(memory.blocks[blockIndex].size - result.usedSpace[blockIndex]),
                          assignedRequestsPerBlock[blockIndex]},
                         blockTableWidths)
                  << "  " << usageBar(result.usedSpace[blockIndex], memory.blocks[blockIndex].size) << "\n";
    }
    std::cout << tui::DIM << border(blockTableWidths) << tui::RESET << "\n";

    // 4. Overall allocation summary metrics
    MemStats stats = memStats(memory, result);
    std::vector<int> summaryTableWidths = {24, 10};
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Summary" << tui::RESET << "\n"
              << tui::DIM << border(summaryTableWidths) << tui::RESET << "\n"
              << row({"Allocated Requests", std::to_string(stats.allocatedCount)}, summaryTableWidths) << "\n"
              << row({"Failed Requests", std::to_string(stats.failedCount)}, summaryTableWidths) << "\n"
              << row({"Total Free Memory", std::to_string(stats.totalFreeMemory)}, summaryTableWidths) << "\n"
              << row({"Largest Free Hole", std::to_string(stats.largestFreeHole)}, summaryTableWidths) << "\n"
              << tui::DIM << border(summaryTableWidths) << tui::RESET << "\n";
}

// Runs First Fit, Best Fit, and Worst Fit on the same MemoryManager state
// and prints a side-by-side comparison table highlighting the best performer(s).
inline void printMemCompare(const MemoryManager& memory) {
    std::vector<std::string> strategies = {"FIRSTFIT", "BESTFIT", "WORSTFIT"};
    std::vector<int> columnWidths = {14, 11, 8, 11, 14};
    std::cout << "\n" << tui::BOLD << tui::CYAN << "Strategy Comparison" << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n"
              << tui::BOLD << row({"Strategy", "Allocated", "Failed", "Free Left", "Largest Hole"}, columnWidths) << tui::RESET << "\n"
              << tui::DIM << border(columnWidths) << tui::RESET << "\n";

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
    std::cout << tui::DIM << border(columnWidths) << tui::RESET << "\n"
              << tui::GREEN << tui::BOLD << "Most requests allocated: " << bestStrategyNames << tui::RESET << "\n";
}
