


#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include "Process.h"
#include <vector>

using namespace std;

class ProcessManager
{
private:
    vector<Process> processes;
    int nextId;

public:
    ProcessManager();

    void addProcess(int arrival, int burst,
                    int priority = 0);

    void deleteProcess(string id);

    void modifyProcess(string id, int newArrival,
                       int newBurst, int newPriority = 0);

    void displayProcesses();

    vector<Process> getProcesses() const;
};

#endif
