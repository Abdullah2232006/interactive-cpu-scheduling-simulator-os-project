// #pragma once
// #include <algorithm>
// #include <climits>
// #include <queue>
// #include <stdexcept>
// #include <string>
// #include <vector>
// #include "Process.h"

// // قطعة تنفيذ واحدة. pid = "IDLE" معناها إن الـ CPU idle
// struct Segment { string pid; int start; int end; };

// // بتدمج القطع المتجاورة لنفس العملية (هنحتاجها في SRTF وRR)
// inline vector<Segment> mergeSegments(const vector<Segment>& in) {
//     vector<Segment> out;
//     for (const auto& s : in) {
//         if (s.end <= s.start) continue;
//         if (!out.empty() && out.back().pid == s.pid && out.back().end == s.start)
//             out.back().end = s.end;
//         else
//             out.push_back(s);
//     }
//     return out;
// }

// // Helper: validate that every process has burst > 0
// inline void validateBursts(vector<Process>& procs) {
//     for (auto& p : procs) {
//         if (p.getBurstTime() <= 0)
//             throw invalid_argument("Burst time must be positive for process " + p.getPID());
//     }
// }

// // FCFS: بالترتيب حسب وقت الوصول، والتعادل بيحافظ على ترتيب الإدخال
// inline vector<Segment> fcfs(vector<Process> procs) {
//     if (procs.empty()) return {};
//     validateBursts(procs);

//     stable_sort(procs.begin(), procs.end(),
//         [](Process a, Process b) { return a.getArrivalTime() < b.getArrivalTime(); });

//     vector<Segment> g;
//     int time = 0;
//     for (auto& p : procs) {
//         if (time < p.getArrivalTime()) {                 // CPU فاضي لحد ما العملية توصل
//             g.push_back({"IDLE", time, p.getArrivalTime()});
//             time = p.getArrivalTime();
//         }
//         g.push_back({p.getPID(), time, time + p.getBurstTime()});
//         time += p.getBurstTime();
//     }
//     return mergeSegments(g);
// }


// // SJF: لما الـ CPU يفضى، يختار أقصر Burst من العمليات اللي وصلت. ومحدش بيقاطع.
// inline vector<Segment> sjf(vector<Process>& procs) {
//     if (procs.empty()) return {};
//     validateBursts(procs);

//     int n = static_cast<int>(procs.size());
//     vector<bool> done(n, false);
//     vector<Segment> g;
//     int time = 0, finished = 0;

//     while (finished < n) {
//         int best = -1;
//         for (int i = 0; i < n; i++) {
//             if (done[i] || procs[i].getArrivalTime() > time) continue;
//             if (best == -1 || procs[i].getBurstTime() < procs[best].getBurstTime() ||
//                (procs[i].getBurstTime() == procs[best].getBurstTime() && procs[i].getArrivalTime() < procs[best].getArrivalTime()))
//                 best = i;
//         }

//         if (best == -1) {                       // محدش وصل: CPU idle لحد أقرب وصول
//             int next = INT_MAX;
//             for (int i = 0; i < n; i++)
//                 if (!done[i]) next = min(next, procs[i].getArrivalTime());
//             g.push_back({"IDLE", time, next});
//             time = next;
//             continue;
//         }

//         g.push_back({procs[best].getPID(), time, time + procs[best].getBurstTime()});
//         time += procs[best].getBurstTime();
//         done[best] = true;
//         finished++;
//     }
//     return mergeSegments(g);
// }

// // SRTF: كل وحدة زمن نختار العملية اللي باقيلها أقل وقت. لو عملية جديدة أقصر، بتقاطع.
// inline vector<Segment> srtf(vector<Process>& procs) {
//     if (procs.empty()) return {};
//     validateBursts(procs);

//     int n = static_cast<int>(procs.size());
//     vector<int> rem(n);
//     for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

//     vector<Segment> g;
//     int time = 0, finished = 0, cur = -1;

//     while (finished < n) {
//         int best = -1;
//         for (int i = 0; i < n; i++) {
//             if (rem[i] <= 0 || procs[i].getArrivalTime() > time) continue;
//             if (best == -1 || rem[i] < rem[best]) best = i;
//             else if (rem[i] == rem[best]) {
//                 if (i == cur) best = i;                         // التعادل: كمّل في اللي شغال
//                 else if (best != cur && procs[i].getArrivalTime() < procs[best].getArrivalTime()) best = i;
//             }
//         }

//         if (best == -1) {                       // idle وحدة زمن
//             g.push_back({"IDLE", time, time + 1});
//             cur = -1; time++;
//             continue;
//         }

//         g.push_back({procs[best].getPID(), time, time + 1});
//         rem[best]--; time++; cur = best;
//         if (rem[best] == 0) { finished++; cur = -1; }
//     }
//     return mergeSegments(g);                    // ندمج القطع المتجاورة
// }

// // Priority: الرقم الأصغر = أولوية أعلى.
// // preemptive = true  -> أي عملية أعلى أولوية بتقاطع الشغالة فورًا
// // preemptive = false -> العملية الشغالة بتكمل لحد ما تخلص
// inline vector<Segment> priorityScheduling(vector<Process>& procs, bool preemptive) {
//     if (procs.empty()) return {};
//     validateBursts(procs);

//     int n = static_cast<int>(procs.size());
//     vector<int> rem(n);
//     for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

//     vector<Segment> g;
//     int time = 0, finished = 0, cur = -1;

//     while (finished < n) {
//         int best = -1;
//         if (!preemptive && cur != -1) best = cur;           // non-preemptive: كمّل في الشغالة
//         else {
//             for (int i = 0; i < n; i++) {
//                 if (rem[i] <= 0 || procs[i].getArrivalTime() > time) continue;
//                 if (best == -1 || procs[i].getPriority() < procs[best].getPriority()) best = i;
//                 else if (procs[i].getPriority() == procs[best].getPriority()) {
//                     if (i == cur) best = i;                 // التعادل: كمّل في اللي شغال
//                     else if (best != cur && procs[i].getArrivalTime() < procs[best].getArrivalTime()) best = i;
//                 }
//             }
//         }

//         if (best == -1) {                                   // idle وحدة زمن
//             g.push_back({"IDLE", time, time + 1});
//             cur = -1; time++;
//             continue;
//         }

//         g.push_back({procs[best].getPID(), time, time + 1});
//         rem[best]--; time++; cur = best;
//         if (rem[best] == 0) { finished++; cur = -1; }
//     }
//     return mergeSegments(g);
// }

// // Round Robin: طابور FIFO، وكل عملية بتاخد الـ CPU لمدة quantum كحد أقصى
// inline vector<Segment> roundRobin(vector<Process> procs, int q) {
//     if (procs.empty()) return {};
//     if (q <= 0)
//         throw invalid_argument("Time quantum must be positive.");
//     validateBursts(procs);

//     stable_sort(procs.begin(), procs.end(),
//         [](Process a, Process b) { return a.getArrivalTime() < b.getArrivalTime(); });

//     int n = static_cast<int>(procs.size());
//     vector<int> rem(n);
//     for (int i = 0; i < n; i++) rem[i] = procs[i].getBurstTime();

//     queue<int> rq;
//     vector<Segment> g;
//     int time = 0, next = 0, finished = 0;

//     // بتدخل الطابور أي عملية وصلت لحد الوقت الحالي
//     auto admit = [&]() {
//         while (next < n && procs[next].getArrivalTime() <= time) rq.push(next++);
//     };

//     while (finished < n) {
//         admit();
//         if (rq.empty()) {                                   // idle لحد أقرب وصول
//             int t = procs[next].getArrivalTime();
//             g.push_back({"IDLE", time, t});
//             time = t;
//             continue;
//         }

//         int i = rq.front(); rq.pop();
//         int run = min(q, rem[i]);
//         g.push_back({procs[i].getPID(), time, time + run});
//         time += run; rem[i] -= run;

//         admit();                                            // اللي وصل أثناء التنفيذ يدخل قبل العملية المقاطَعة
//         if (rem[i] > 0) rq.push(i); else finished++;
//     }
//     return mergeSegments(g);
// }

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