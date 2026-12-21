

#include <iostream>

#include "ProcessManager.h"
#include "Scheduler.h"
#include "results_and_gantt.cpp"

using namespace std;

int main()
{
    ProcessManager manager;

    // Add Processes
    manager.addProcess(0, 9, 4);  // P1
    manager.addProcess(4, 4, 2);  // P2
    manager.addProcess(8, 5, 1);  // P3
    manager.addProcess(5, 8, 5);  // P4
    manager.addProcess(1, 8, 3);  // P5

    // Display Processes
    cout << "\nAll Processes:\n";

    manager.displayProcesses();

    // Create Scheduler
    Scheduler scheduler;


    vector<Process> processes = manager.getProcesses();

    // Run Non-preemptive Priority
    cout << "\nRunning FCFS...\n";
    const vector<Segment> timeLine = scheduler.fcfs(processes);
    printGanttChart(timeLine);
    printResults(calculateResults(processes, timeLine));
system("pause");
    return 0;
}
