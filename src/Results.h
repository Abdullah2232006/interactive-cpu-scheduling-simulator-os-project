// Results.h — واجهة وحدة النتائج على نفس أنواع الريبو (Process.h + Scheduler.h)
// دي الواجهة المشتركة اللي بيربط الـ CLI بوحدة الحساب والرسم بدون أي تعارض أنواع.
#ifndef RESULTS_H
#define RESULTS_H

#include "Process.h"
#include "Scheduler.h"
#include <vector>

using namespace std;

// نتيجة عملية واحدة: نفس العملية + الأزمنة المحسوبة من الـ timeline
struct ProcessResult {
    Process process;
    int completionTime;      // CT
    int turnaroundTime;      // TAT = CT - AT
    int waitingTime;         // WT  = TAT - BT
};

// تقرير جدولة كامل: جدول النتائج + المتوسطات + طول الجدولة + عدد المقاطعات
struct ScheduleReport {
    vector<ProcessResult> results;
    double averageWaitingTime = 0.0;
    double averageTurnaroundTime = 0.0;
    int makespan = 0;
    int contextSwitches = 0;
};

// بيحسب CT/TAT/WT من الـ timeline مع التحقق من سلامة الجدولة (بيرمي exception لو في تضارب)
ScheduleReport calculateResults(const vector<Process>& processes,
                                const vector<Segment>& timeline);

// بيرسم الـ Gantt chart النصي (عرض المربع متناسب مع مدة القطعة)
void printGanttChart(const vector<Segment>& timeline);

// بيطبع جدول النتائج + المتوسطات + Makespan + Context switches
void printResults(const ScheduleReport& report, bool showFinalResults = true);

// الاختبارات المدمجة (مثال FCFS من دليل المشروع + حالة IDLE)
// void runTests();

#endif
