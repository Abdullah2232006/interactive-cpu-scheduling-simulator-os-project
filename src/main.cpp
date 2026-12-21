#include <iostream>

#include "ProcessManager.h"
#include "Scheduler.h"

using namespace std;

static void printTimeline(const string& label, const vector<Segment>& segs)
{
    cout << "\n" << label << ":\n";
    for (const auto& s : segs)
    {
        cout << "  [" << s.pid << ": " << s.start << " -> " << s.end << "]\n";
    }
}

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

    // // Create Scheduler
    // Scheduler scheduler;

    // vector<Process> processes = manager.getProcesses();

    // // Run Non-preemptive Priority
    // cout << "\nRunning Non-preemptive Priority...\n";

    // scheduler.runPriorityNonPreemptive(processes);

    // // Run Preemptive Priority
    // cout << "\nRunning Preemptive Priority...\n";

    // scheduler.runPriorityPreemptive(processes);

    return 0;
}
