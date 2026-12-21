// ProcessManager: declaration and implementation combined in one file.
#pragma once

#include "Process.cpp"
#include <vector>
#include <iostream>
#include <iomanip>
using namespace std;
// ===== Class declaration (formerly the .h file) =====
#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H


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

// ===== Method implementations (formerly the .cpp file) =====
// Constructor
ProcessManager::ProcessManager()
{
    nextId = 1;
}

// Add Process

void ProcessManager::addProcess(int arrival, int burst,
                                int priority)
{
    if (arrival < 0 || burst <= 0 || priority < 0)
    {
        cout << "[ERROR] Invalid process data!" << endl;
        return;
    }

    string id = "P" + to_string(nextId);

    Process p(id, arrival, burst, priority);

    processes.push_back(p);

    nextId++;

    cout << "[OK] Process " << id << " added!" << endl;
}


// Delete Process
void ProcessManager::deleteProcess(string id)
{
    for (int i = 0; i < processes.size(); i++)
    {
        if (processes[i].getPID() == id)
        {
            processes.erase(processes.begin() + i);

            cout << "[OK] Process " << id << " deleted!" << endl;
            return;
        }
    }

    cout << "[ERROR] Process not found!" << endl;
}

// Modify Process

void ProcessManager::modifyProcess(string id,
                                   int newArrival,
                                   int newBurst,
                                   int newPriority)
{
    if (newArrival < 0 || newBurst <= 0 ||
        newPriority < 0)
    {
        cout << "[ERROR] Invalid process data!" << endl;
        return;
    }

    for (int i = 0; i < processes.size(); i++)
    {
        if (processes[i].getPID() == id)
        {
            processes[i].setArrivalTime(newArrival);
            processes[i].setBurstTime(newBurst);
            processes[i].setPriority(newPriority);

            cout << "[OK] Process " << id
                 << " modified!" << endl;

            return;
        }
    }

    cout << "[ERROR] Process not found!" << endl;
}


// Display Processes

void ProcessManager::displayProcesses()
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    cout << endl;

    cout << left
         << setw(12) << "Process"
         << setw(18) << "Arrival Time"
         << setw(15) << "Burst Time"
         << setw(12) << "Priority"
         << endl;

    cout << "---------------------------------------------------------"
         << endl;

    for (int i = 0; i < processes.size(); i++)
    {
        cout << left
             << setw(12) << processes[i].getPID()
             << setw(18) << processes[i].getArrivalTime()
             << setw(15) << processes[i].getBurstTime()
             << setw(12) << processes[i].getPriority()
             << endl;
    }

    cout << "---------------------------------------------------------"
         << endl;
}


vector<Process> ProcessManager::getProcesses() const
{
    return processes;
}
