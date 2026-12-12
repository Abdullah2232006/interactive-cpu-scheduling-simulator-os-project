


#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Process.h"
#include <vector>

using namespace std;

class Scheduler
{
public:
    void runFCFS(vector<Process> processes);

    void runSJF(vector<Process> processes);

    void runSRTF(vector<Process> processes);

    void runPriorityNonPreemptive(vector<Process> processes);

    void runPriorityPreemptive(vector<Process> processes);
};

#endif
