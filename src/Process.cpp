
#include "Process.h"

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
