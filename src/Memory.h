// #pragma once
// #include <vector>
// #include <string>
// #include <iostream>
// #include <algorithm>
// #include "Printer.h"      // فيه border و row و fmt2

// struct MemBlock   { int id; int size; };
// struct MemRequest { int id; int size; };

// struct MemoryManager {
//     std::vector<MemBlock> blocks;
//     std::vector<MemRequest> reqs;
//     int nextBlock = 1, nextReq = 1;
// };

// struct MemResult {
//     std::vector<int> blockOf;     // رقم الـ block لكل طلب (-1 = فشل)
//     std::vector<int> leftAfter;   // المساحة الباقية في الـ block بعد التخصيص
//     std::vector<int> used;        // المساحة المستخدمة في كل block
// };

// // strat = "FIRSTFIT" أو "BESTFIT" أو "WORSTFIT"
// inline MemResult allocate(const MemoryManager& m, const std::string& strat) {
//     int nb = m.blocks.size(), nr = m.reqs.size();
//     MemResult r;
//     r.blockOf.assign(nr, -1);
//     r.leftAfter.assign(nr, 0);
//     r.used.assign(nb, 0);

//     for (int i = 0; i < nr; i++) {
//         int sz = m.reqs[i].size, pick = -1;
//         for (int j = 0; j < nb; j++) {
//             int freeSp = m.blocks[j].size - r.used[j];
//             if (freeSp < sz) continue;                        // مش كفاية
//             if (strat == "FIRSTFIT") { pick = j; break; }     // أول واحدة تكفي
//             if (pick == -1) { pick = j; continue; }
//             int pickFree = m.blocks[pick].size - r.used[pick];
//             if (strat == "BESTFIT"  && freeSp < pickFree) pick = j;   // أصغر مساحة تكفي
//             if (strat == "WORSTFIT" && freeSp > pickFree) pick = j;   // أكبر مساحة
//         }
//         if (pick != -1) {
//             r.used[pick] += sz;
//             r.blockOf[i] = pick;
//             r.leftAfter[i] = m.blocks[pick].size - r.used[pick];
//         }
//     }
//     return r;
// }

// inline std::string strategyTitle(const std::string& s) {
//     if (s == "FIRSTFIT") return "First Fit";
//     if (s == "BESTFIT")  return "Best Fit";
//     return "Worst Fit";
// }

// struct MemStats { int allocated = 0, failed = 0, totalFree = 0, largest = 0; };

// inline MemStats memStats(const MemoryManager& m, const MemResult& r) {
//     MemStats s;
//     for (int b : r.blockOf) { if (b >= 0) s.allocated++; else s.failed++; }
//     for (size_t j = 0; j < m.blocks.size(); j++) {
//         int f = m.blocks[j].size - r.used[j];
//         s.totalFree += f;
//         s.largest = std::max(s.largest, f);
//     }
//     return s;
// }

// inline void printMemoryState(const MemoryManager& m) {
//     std::vector<int> w = {9, 8};
//     std::cout << "\nMemory Blocks\n" << border(w) << "\n" << row({"Block", "Size"}, w) << "\n" << border(w) << "\n";
//     for (const auto& b : m.blocks)
//         std::cout << row({"B" + std::to_string(b.id), std::to_string(b.size)}, w) << "\n";
//     std::cout << border(w) << "\n";

//     std::cout << "\nRequests\n" << border(w) << "\n" << row({"Request", "Size"}, w) << "\n" << border(w) << "\n";
//     for (const auto& q : m.reqs)
//         std::cout << row({"R" + std::to_string(q.id), std::to_string(q.size)}, w) << "\n";
//     std::cout << border(w) << "\n";
// }

// inline void printMemResult(const MemoryManager& m, const MemResult& r, const std::string& strat) {
//     std::cout << "\nMemory Allocation - " << strategyTitle(strat) << "\n";

//     // جدول الطلبات
//     std::vector<int> w1 = {9, 8, 8, 12};
//     std::cout << border(w1) << "\n" << row({"Request", "Size", "Block", "Free After"}, w1) << "\n" << border(w1) << "\n";
//     for (size_t i = 0; i < m.reqs.size(); i++) {
//         bool ok = r.blockOf[i] >= 0;
//         std::cout << row({"R" + std::to_string(m.reqs[i].id), std::to_string(m.reqs[i].size),
//                           ok ? "B" + std::to_string(m.blocks[r.blockOf[i]].id) : "-",
//                           ok ? std::to_string(r.leftAfter[i]) : "FAILED"}, w1) << "\n";
//     }
//     std::cout << border(w1) << "\n";

//     // جدول الـ blocks بعد التخصيص
//     std::vector<std::string> lists(m.blocks.size());
//     size_t maxLen = 8;
//     for (size_t i = 0; i < m.reqs.size(); i++)
//         if (r.blockOf[i] >= 0) {
//             std::string& l = lists[r.blockOf[i]];
//             l += (l.empty() ? "" : ", ") + ("R" + std::to_string(m.reqs[i].id));
//         }
//     for (auto& l : lists) { if (l.empty()) l = "-"; maxLen = std::max(maxLen, l.size()); }

//     std::vector<int> w2 = {8, 8, 8, 8, (int)maxLen + 2};
//     std::cout << "\nMemory After Allocation\n" << border(w2) << "\n"
//               << row({"Block", "Size", "Used", "Free", "Requests"}, w2) << "\n" << border(w2) << "\n";
//     for (size_t j = 0; j < m.blocks.size(); j++)
//         std::cout << row({"B" + std::to_string(m.blocks[j].id), std::to_string(m.blocks[j].size),
//                           std::to_string(r.used[j]), std::to_string(m.blocks[j].size - r.used[j]), lists[j]}, w2) << "\n";
//     std::cout << border(w2) << "\n";

//     // الملخص
//     MemStats s = memStats(m, r);
//     std::vector<int> w3 = {24, 10};
//     std::cout << "\nSummary\n" << border(w3) << "\n"
//               << row({"Allocated Requests", std::to_string(s.allocated)}, w3) << "\n"
//               << row({"Failed Requests", std::to_string(s.failed)}, w3) << "\n"
//               << row({"Total Free Memory", std::to_string(s.totalFree)}, w3) << "\n"
//               << row({"Largest Free Hole", std::to_string(s.largest)}, w3) << "\n"
//               << border(w3) << "\n";
// }

// inline void printMemCompare(const MemoryManager& m) {
//     std::vector<std::string> strats = {"FIRSTFIT", "BESTFIT", "WORSTFIT"};
//     std::vector<int> w = {14, 11, 8, 11, 14};
//     std::cout << "\nStrategy Comparison\n" << border(w) << "\n"
//               << row({"Strategy", "Allocated", "Failed", "Free Left", "Largest Hole"}, w) << "\n" << border(w) << "\n";
//     int best = -1; std::string names;
//     std::vector<MemStats> all;
//     for (const auto& st : strats) all.push_back(memStats(m, allocate(m, st)));
//     for (const auto& s : all) best = std::max(best, s.allocated);
//     for (size_t i = 0; i < strats.size(); i++) {
//         std::cout << row({strategyTitle(strats[i]), std::to_string(all[i].allocated), std::to_string(all[i].failed),
//                           std::to_string(all[i].totalFree), std::to_string(all[i].largest)}, w) << "\n";
//         if (all[i].allocated == best) names += (names.empty() ? "" : ", ") + strategyTitle(strats[i]);
//     }
//     std::cout << border(w) << "\nMost requests allocated: " << names << "\n";
// }