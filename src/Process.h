
#ifndef PROCESS_H
#define PROCESS_H

#include <string>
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
