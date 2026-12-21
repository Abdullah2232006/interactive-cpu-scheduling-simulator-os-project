// Process: declaration and implementation combined in one file.
#pragma once

#include <string>
using namespace std;
// ===== Class declaration (formerly the .h file) =====
#ifndef PROCESS_H
#define PROCESS_H

using namespace std;

class Process
{
private:
    string pid;
    int arrivalTime;
    int burstTime;
    int priority;

public:
    Process(string id, int arrival, int burst,
            int processPriority = 0);

    string getPID();

    int getArrivalTime();

    int getBurstTime();

    int getPriority();

    void setArrivalTime(int arrival);

    void setBurstTime(int burst);

    void setPriority(int processPriority);
};

#endif

// ===== Method implementations (formerly the .cpp file) =====
Process::Process(string id, int arrival, int burst,
                 int processPriority)
{
    pid = id;
    arrivalTime = arrival;
    burstTime = burst;
    priority = processPriority;
}

string Process::getPID()
{
    return pid;
}

int Process::getArrivalTime()
{
    return arrivalTime;
}

int Process::getBurstTime()
{
    return burstTime;
}

int Process::getPriority()
{
    return priority;
}

void Process::setArrivalTime(int arrival)
{
    arrivalTime = arrival;
}

void Process::setBurstTime(int burst)
{
    burstTime = burst;
}

void Process::setPriority(int processPriority)
{
    priority = processPriority;
}
