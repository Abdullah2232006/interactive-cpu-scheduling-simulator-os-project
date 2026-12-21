#pragma once
#include <vector>
#include <algorithm>
#include "Process.h"
#include <climits>
#include <queue>

// قطعة تنفيذ واحدة. pid = 0 معناها إن الـ CPU idle
struct Segment { int pid; int start; int end; };

// بتدمج القطع المتجاورة لنفس العملية (هنحتاجها في SRTF وRR)
inline std::vector<Segment> mergeSegments(const std::vector<Segment>& in) {
    std::vector<Segment> out;
    for (const auto& s : in) {
        if (s.end <= s.start) continue;
        if (!out.empty() && out.back().pid == s.pid && out.back().end == s.start)
            out.back().end = s.end;
        else
            out.push_back(s);
    }
    return out;
}

// FCFS: بالترتيب حسب وقت الوصول، والتعادل بالـ ID
inline std::vector<Segment> fcfs(std::vector<Process> procs) {
    std::stable_sort(procs.begin(), procs.end(),
        [](const Process& a, const Process& b) { return a.arrival < b.arrival; });

    std::vector<Segment> g;
    int time = 0;
    for (const auto& p : procs) {
        if (time < p.arrival) {                 // CPU فاضي لحد ما العملية توصل
            g.push_back({0, time, p.arrival});
            time = p.arrival;
        }
        g.push_back({p.id, time, time + p.burst});
        time += p.burst;
    }
    return g;
}


// SJF: لما الـ CPU يفضى، يختار أقصر Burst من العمليات اللي وصلت. ومحدش بيقاطع.
inline std::vector<Segment> sjf(const std::vector<Process>& procs) {
    int n = procs.size();
    std::vector<bool> done(n, false);
    std::vector<Segment> g;
    int time = 0, finished = 0;

    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || procs[i].arrival > time) continue;
            if (best == -1 || procs[i].burst < procs[best].burst ||
               (procs[i].burst == procs[best].burst && procs[i].arrival < procs[best].arrival))
                best = i;
        }

        if (best == -1) {                       // محدش وصل: CPU idle لحد أقرب وصول
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i]) next = std::min(next, procs[i].arrival);
            g.push_back({0, time, next});
            time = next;
            continue;
        }

        g.push_back({procs[best].id, time, time + procs[best].burst});
        time += procs[best].burst;
        done[best] = true;
        finished++;
    }
    return g;
}

// SRTF: كل وحدة زمن نختار العملية اللي باقيلها أقل وقت. لو عملية جديدة أقصر، بتقاطع.
inline std::vector<Segment> srtf(const std::vector<Process>& procs) {
    int n = procs.size();
    std::vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].burst;

    std::vector<Segment> g;
    int time = 0, finished = 0, cur = -1;

    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (rem[i] <= 0 || procs[i].arrival > time) continue;
            if (best == -1 || rem[i] < rem[best]) best = i;
            else if (rem[i] == rem[best]) {
                if (i == cur) best = i;                         // التعادل: كمّل في اللي شغال
                else if (best != cur && procs[i].arrival < procs[best].arrival) best = i;
            }
        }

        if (best == -1) {                       // idle وحدة زمن
            g.push_back({0, time, time + 1});
            cur = -1; time++;
            continue;
        }

        g.push_back({procs[best].id, time, time + 1});
        rem[best]--; time++; cur = best;
        if (rem[best] == 0) { finished++; cur = -1; }
    }
    return mergeSegments(g);                    // ندمج القطع المتجاورة
}

// Priority: الرقم الأصغر = أولوية أعلى.
// preemptive = true  -> أي عملية أعلى أولوية بتقاطع الشغالة فورًا
// preemptive = false -> العملية الشغالة بتكمل لحد ما تخلص
inline std::vector<Segment> priorityScheduling(const std::vector<Process>& procs, bool preemptive) {
    int n = procs.size();
    std::vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].burst;

    std::vector<Segment> g;
    int time = 0, finished = 0, cur = -1;

    while (finished < n) {
        int best = -1;
        if (!preemptive && cur != -1) best = cur;           // non-preemptive: كمّل في الشغالة
        else {
            for (int i = 0; i < n; i++) {
                if (rem[i] <= 0 || procs[i].arrival > time) continue;
                if (best == -1 || procs[i].priority < procs[best].priority) best = i;
                else if (procs[i].priority == procs[best].priority) {
                    if (i == cur) best = i;                 // التعادل: كمّل في اللي شغال
                    else if (best != cur && procs[i].arrival < procs[best].arrival) best = i;
                }
            }
        }

        if (best == -1) {                                   // idle وحدة زمن
            g.push_back({0, time, time + 1});
            cur = -1; time++;
            continue;
        }

        g.push_back({procs[best].id, time, time + 1});
        rem[best]--; time++; cur = best;
        if (rem[best] == 0) { finished++; cur = -1; }
    }
    return mergeSegments(g);
}

// Round Robin: طابور FIFO، وكل عملية بتاخد الـ CPU لمدة quantum كحد أقصى
inline std::vector<Segment> roundRobin(std::vector<Process> procs, int q) {
    std::stable_sort(procs.begin(), procs.end(),
        [](const Process& a, const Process& b) { return a.arrival < b.arrival; });

    int n = procs.size();
    std::vector<int> rem(n);
    for (int i = 0; i < n; i++) rem[i] = procs[i].burst;

    std::queue<int> rq;
    std::vector<Segment> g;
    int time = 0, next = 0, finished = 0;

    // بتدخل الطابور أي عملية وصلت لحد الوقت الحالي
    auto admit = [&]() {
        while (next < n && procs[next].arrival <= time) rq.push(next++);
    };

    while (finished < n) {
        admit();
        if (rq.empty()) {                                   // idle لحد أقرب وصول
            int t = procs[next].arrival;
            g.push_back({0, time, t});
            time = t;
            continue;
        }

        int i = rq.front(); rq.pop();
        int run = std::min(q, rem[i]);
        g.push_back({procs[i].id, time, time + run});
        time += run; rem[i] -= run;

        admit();                                            // اللي وصل أثناء التنفيذ يدخل قبل العملية المقاطَعة
        if (rem[i] > 0) rq.push(i); else finished++;
    }
    return mergeSegments(g);
}