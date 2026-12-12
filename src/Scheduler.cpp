

//MARWAN ALAA 

#include "Scheduler.h"

#include <iostream>
#include <algorithm>
#include <iomanip>
#include <string>

using namespace std; 

// Store one execution segment
struct Segment
{
    string pid;
    int start;
    int finish;
};

// Store process performance results
struct ProcessResult
{
    string pid;
    int arrival;
    int burst;
    int completion;
    int waiting;
    int turnaround;
};

// Center text inside a Gantt block
string centerText(string text, int width)
{
    int spaces = width - text.length();

    int leftSpaces = spaces / 2;
    int rightSpaces = spaces - leftSpaces;

    return string(leftSpaces, ' ') + text +
           string(rightSpaces, ' ');
}

// FCFS Algorithm
void Scheduler::runFCFS(vector<Process> processes)
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    // Step 1: Sort by Arrival Time
    stable_sort(processes.begin(), processes.end(),
        [](Process a, Process b)
        {
            return a.getArrivalTime() < b.getArrivalTime();
        });

    vector<Segment> segments;
    vector<ProcessResult> results;

    int currentTime = 0;
    int contextSwitches = 0;

    string lastProcess = "";

    double totalWaiting = 0;
    double totalTurnaround = 0;

    // Step 2: Execute processes
    for (int i = 0; i < processes.size(); i++)
    {
        string pid = processes[i].getPID();

        int arrival = processes[i].getArrivalTime();
        int burst = processes[i].getBurstTime();

        // Check CPU idle time
        if (currentTime < arrival)
        {
            segments.push_back(
                {"IDLE", currentTime, arrival}
            );

            currentTime = arrival;
        }

        // Start execution
        int startTime = currentTime;

        // Calculate Completion Time
        int completionTime = startTime + burst;

        // Calculate Turnaround Time
        int turnaroundTime = completionTime - arrival;

        // Calculate Waiting Time
        int waitingTime = turnaroundTime - burst;

        // Store execution segment
        segments.push_back(
            {pid, startTime, completionTime}
        );

        // Count process-to-process switches
        if (lastProcess != "")
        {
            contextSwitches++;
        }

        lastProcess = pid;

        // Store results
        results.push_back(
            {
                pid,
                arrival,
                burst,
                completionTime,
                waitingTime,
                turnaroundTime
            }
        );

        totalWaiting += waitingTime;
        totalTurnaround += turnaroundTime;

        currentTime = completionTime;
    }

    // Step 3: Print Gantt Chart
    cout << "\n========== FCFS GANTT CHART ==========\n";

    vector<int> widths;

    for (int i = 0; i < segments.size(); i++)
    {
        int duration = segments[i].finish - segments[i].start;

        int width = max(7, (int)segments[i].pid.length() + 2);

        width = max(width, duration * 3);

        widths.push_back(width);
    }

    // Top border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }
    cout << "+" << endl;

    // Process names
    for (int i = 0; i < segments.size(); i++)
    {
        cout << "|" << centerText(segments[i].pid, widths[i]);
    }
    cout << "|" << endl;

    // Bottom border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }
    cout << "+" << endl;

    // Timeline
    for (int i = 0; i < segments.size(); i++)
    {
        cout << left << setw(widths[i] + 1)
             << segments[i].start;
    }

    cout << currentTime << endl;

    // Step 4: Print Results Table
    cout << "\n========== SCHEDULING RESULTS ==========\n";

    cout << left
         << setw(10) << "PID"
         << setw(10) << "AT"
         << setw(10) << "BT"
         << setw(10) << "CT"
         << setw(10) << "WT"
         << setw(10) << "TAT"
         << endl;

    cout << string(60, '-') << endl;

    for (int i = 0; i < results.size(); i++)
    {
        cout << left
             << setw(10) << results[i].pid
             << setw(10) << results[i].arrival
             << setw(10) << results[i].burst
             << setw(10) << results[i].completion
             << setw(10) << results[i].waiting
             << setw(10) << results[i].turnaround
             << endl;
    }

    // Step 5: Calculate averages
    double averageWaiting =
        totalWaiting / results.size();

    double averageTurnaround =
        totalTurnaround / results.size();

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << averageWaiting << endl;

    cout << "Average Turnaround Time = "
         << averageTurnaround << endl;

    cout << "Makespan = " << currentTime << endl;

    cout << "Context Switches = "
         << contextSwitches << endl;
}


// SJF Algorithm - Non Preemptive
void Scheduler::runSJF(vector<Process> processes)
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    int n = processes.size();

    // Track completed processes
    vector<bool> completed(n, false);

    vector<Segment> segments;
    vector<ProcessResult> results;

    int currentTime = 0;
    int completedCount = 0;
    int contextSwitches = 0;

    string lastProcess = "";

    double totalWaiting = 0;
    double totalTurnaround = 0;

    // Execute until all processes finish
    while (completedCount < n)
    {
        int selected = -1;

        // Find shortest available process
        for (int i = 0; i < n; i++)
        {
            if (!completed[i] &&
                processes[i].getArrivalTime() <= currentTime)
            {
                if (selected == -1 ||
                    processes[i].getBurstTime() <
                    processes[selected].getBurstTime())
                {
                    selected = i;
                }
                else if (
                    processes[i].getBurstTime() ==
                    processes[selected].getBurstTime() &&
                    processes[i].getArrivalTime() <
                    processes[selected].getArrivalTime())
                {
                    selected = i;
                }
            }
        }

        // If no process is available, CPU is idle
        if (selected == -1)
        {
            int nextArrival = -1;

            for (int i = 0; i < n; i++)
            {
                if (!completed[i])
                {
                    if (nextArrival == -1 ||
                        processes[i].getArrivalTime() <
                        nextArrival)
                    {
                        nextArrival = processes[i].getArrivalTime();
                    }
                }
            }

            segments.push_back(
                {"IDLE", currentTime, nextArrival}
            );

            currentTime = nextArrival;

            continue;
        }

        // Get selected process data
        string pid = processes[selected].getPID();

        int arrival = processes[selected].getArrivalTime();
        int burst = processes[selected].getBurstTime();

        // Calculate execution times
        int startTime = currentTime;

        int completionTime = startTime + burst;

        int turnaroundTime = completionTime - arrival;

        int waitingTime = turnaroundTime - burst;

        // Store Gantt Chart segment
        segments.push_back(
            {pid, startTime, completionTime}
        );

        // Count context switches
        if (lastProcess != "")
        {
            contextSwitches++;
        }

        lastProcess = pid;

        // Store process results
        results.push_back(
            {
                pid,
                arrival,
                burst,
                completionTime,
                waitingTime,
                turnaroundTime
            }
        );

        totalWaiting += waitingTime;
        totalTurnaround += turnaroundTime;

        // Update process status
        completed[selected] = true;

        completedCount++;

        currentTime = completionTime;
    }

    // Print Gantt Chart
    cout << "\n========== SJF GANTT CHART ==========\n";

    vector<int> widths;

    for (int i = 0; i < segments.size(); i++)
    {
        int duration = segments[i].finish - segments[i].start;

        int width = max(7, (int)segments[i].pid.length() + 2);

        width = max(width, duration * 3);

        widths.push_back(width);
    }

    // Top border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }

    cout << "+" << endl;

    // Process names
    for (int i = 0; i < segments.size(); i++)
    {
        cout << "|" << centerText(segments[i].pid, widths[i]);
    }

    cout << "|" << endl;

    // Bottom border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }

    cout << "+" << endl;

    // Timeline
    for (int i = 0; i < segments.size(); i++)
    {
        cout << left << setw(widths[i] + 1)
             << segments[i].start;
    }

    cout << currentTime << endl;

    // Print Results
    cout << "\n========== SJF SCHEDULING RESULTS ==========\n";

    cout << left
         << setw(10) << "PID"
         << setw(10) << "AT"
         << setw(10) << "BT"
         << setw(10) << "CT"
         << setw(10) << "WT"
         << setw(10) << "TAT"
         << endl;

    cout << string(60, '-') << endl;

    for (int i = 0; i < results.size(); i++)
    {
        cout << left
             << setw(10) << results[i].pid
             << setw(10) << results[i].arrival
             << setw(10) << results[i].burst
             << setw(10) << results[i].completion
             << setw(10) << results[i].waiting
             << setw(10) << results[i].turnaround
             << endl;
    }

    // Calculate averages
    double averageWaiting = totalWaiting / n;

    double averageTurnaround = totalTurnaround / n;

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << averageWaiting << endl;

    cout << "Average Turnaround Time = "
         << averageTurnaround << endl;

    cout << "Makespan = " << currentTime << endl;

    cout << "Context Switches = "
         << contextSwitches << endl;
}


// SRTF Algorithm - Preemptive
void Scheduler::runSRTF(vector<Process> processes)
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    int n = processes.size();

    // Remaining time for each process
    vector<int> remainingTime(n);

    // Check completed processes
    vector<bool> completed(n, false);

    // Store execution segments
    vector<Segment> segments;

    // Store final results
    vector<ProcessResult> results(n);

    int currentTime = 0;
    int completedCount = 0;

    double totalWaiting = 0;
    double totalTurnaround = 0;

    // Initialize remaining times
    for (int i = 0; i < n; i++)
    {
        remainingTime[i] = processes[i].getBurstTime();
    }

    // Execute until all processes finish
    while (completedCount < n)
    {
        int selected = -1;

        // Find process with shortest remaining time
        for (int i = 0; i < n; i++)
        {
            if (!completed[i] &&
                processes[i].getArrivalTime() <= currentTime)
            {
                if (selected == -1 ||
                    remainingTime[i] < remainingTime[selected])
                {
                    selected = i;
                }
            }
        }

        // CPU Idle
        if (selected == -1)
        {
            if (!segments.empty() &&
                segments.back().pid == "IDLE")
            {
                segments.back().finish++;
            }
            else
            {
                segments.push_back(
                    {"IDLE", currentTime, currentTime + 1}
                );
            }

            currentTime++;

            continue;
        }

        // Execute selected process for one time unit
        string pid = processes[selected].getPID();

        if (!segments.empty() &&
            segments.back().pid == pid)
        {
            segments.back().finish++;
        }
        else
        {
            segments.push_back(
                {pid, currentTime, currentTime + 1}
            );
        }

        remainingTime[selected]--;

        currentTime++;

        // Check if process finished
        if (remainingTime[selected] == 0)
        {
            completed[selected] = true;

            completedCount++;

            int arrival = processes[selected].getArrivalTime();

            int burst = processes[selected].getBurstTime();

            int completionTime = currentTime;

            int turnaroundTime = completionTime - arrival;

            int waitingTime = turnaroundTime - burst;

            results[selected] =
            {
                pid,
                arrival,
                burst,
                completionTime,
                waitingTime,
                turnaroundTime
            };

            totalWaiting += waitingTime;

            totalTurnaround += turnaroundTime;
        }
    }

    // Print Gantt Chart
    cout << "\n========== SRTF GANTT CHART ==========\n";

    vector<int> widths;

    for (int i = 0; i < segments.size(); i++)
    {
        int duration = segments[i].finish - segments[i].start;

        int width = max(7, (int)segments[i].pid.length() + 2);

        width = max(width, duration * 3);

        widths.push_back(width);
    }

    // Top border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }

    cout << "+" << endl;

    // Process names
    for (int i = 0; i < segments.size(); i++)
    {
        cout << "|" << centerText(segments[i].pid, widths[i]);
    }

    cout << "|" << endl;

    // Bottom border
    for (int width : widths)
    {
        cout << "+" << string(width, '-');
    }

    cout << "+" << endl;

    // Timeline
    for (int i = 0; i < segments.size(); i++)
    {
        cout << left << setw(widths[i] + 1)
             << segments[i].start;
    }

    cout << currentTime << endl;

    // Print Results
    cout << "\n========== SRTF SCHEDULING RESULTS ==========\n";

    cout << left
         << setw(10) << "PID"
         << setw(10) << "AT"
         << setw(10) << "BT"
         << setw(10) << "CT"
         << setw(10) << "WT"
         << setw(10) << "TAT"
         << endl;

    cout << string(60, '-') << endl;

    for (int i = 0; i < n; i++)
    {
        cout << left
             << setw(10) << results[i].pid
             << setw(10) << results[i].arrival
             << setw(10) << results[i].burst
             << setw(10) << results[i].completion
             << setw(10) << results[i].waiting
             << setw(10) << results[i].turnaround
             << endl;
    }

    // Calculate averages
    double averageWaiting = totalWaiting / n;

    double averageTurnaround = totalTurnaround / n;

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << averageWaiting << endl;

    cout << "Average Turnaround Time = "
         << averageTurnaround << endl;

    cout << "Makespan = " << currentTime << endl;
}


// Non-preemptive Priority Scheduling
void Scheduler::runPriorityNonPreemptive(vector<Process> processes)
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    int n = processes.size();

    vector<bool> completed(n, false);

    vector<Segment> segments;

    vector<ProcessResult> results;

    int currentTime = 0;
    int completedCount = 0;

    double totalWaiting = 0;
    double totalTurnaround = 0;

    while (completedCount < n)
    {
        int selected = -1;

        // Find highest priority among ready processes
        for (int i = 0; i < n; i++)
        {
            if (!completed[i] &&
                processes[i].getArrivalTime() <= currentTime)
            {
                if (selected == -1 ||
                    processes[i].getPriority() <
                    processes[selected].getPriority())
                {
                    selected = i;
                }
                else if (
                    processes[i].getPriority() ==
                    processes[selected].getPriority() &&
                    processes[i].getArrivalTime() <
                    processes[selected].getArrivalTime())
                {
                    selected = i;
                }
            }
        }

        // CPU Idle
        if (selected == -1)
        {
            int nextArrival = -1;

            for (int i = 0; i < n; i++)
            {
                if (!completed[i])
                {
                    if (nextArrival == -1 ||
                        processes[i].getArrivalTime() < nextArrival)
                    {
                        nextArrival = processes[i].getArrivalTime();
                    }
                }
            }

            segments.push_back(
                {"IDLE", currentTime, nextArrival}
            );

            currentTime = nextArrival;

            continue;
        }

        // Get process information
        string pid = processes[selected].getPID();

        int arrival = processes[selected].getArrivalTime();

        int burst = processes[selected].getBurstTime();

        // Execute process completely
        int startTime = currentTime;

        int completionTime = startTime + burst;

        int turnaroundTime = completionTime - arrival;

        int waitingTime = turnaroundTime - burst;

        // Store Gantt segment
        segments.push_back(
            {pid, startTime, completionTime}
        );

        // Store results
        results.push_back(
            {
                pid,
                arrival,
                burst,
                completionTime,
                waitingTime,
                turnaroundTime
            }
        );

        totalWaiting += waitingTime;

        totalTurnaround += turnaroundTime;

        completed[selected] = true;

        completedCount++;

        currentTime = completionTime;
    }

    // Print Gantt Chart
    cout << "\n===== NON-PREEMPTIVE PRIORITY GANTT =====\n";

    vector<int> widths;

    for (int i = 0; i < segments.size(); i++)
    {
        int duration = segments[i].finish - segments[i].start;

        int width = max(7, (int)segments[i].pid.length() + 2);

        width = max(width, duration * 3);

        widths.push_back(width);
    }

    for (int width : widths)
        cout << "+" << string(width, '-');

    cout << "+" << endl;

    for (int i = 0; i < segments.size(); i++)
        cout << "|" << centerText(segments[i].pid, widths[i]);

    cout << "|" << endl;

    for (int width : widths)
        cout << "+" << string(width, '-');

    cout << "+" << endl;

    for (int i = 0; i < segments.size(); i++)
    {
        cout << left << setw(widths[i] + 1)
             << segments[i].start;
    }

    cout << currentTime << endl;

    // Print Results
    cout << "\n===== NON-PREEMPTIVE PRIORITY RESULTS =====\n";

    cout << left
         << setw(10) << "PID"
         << setw(10) << "AT"
         << setw(10) << "BT"
         << setw(10) << "Priority"
         << setw(10) << "CT"
         << setw(10) << "WT"
         << setw(10) << "TAT"
         << endl;

    cout << string(70, '-') << endl;

    for (int i = 0; i < results.size(); i++)
    {
        int priority = 0;

        for (int j = 0; j < n; j++)
        {
            if (processes[j].getPID() == results[i].pid)
            {
                priority = processes[j].getPriority();
                break;
            }
        }

        cout << left
             << setw(10) << results[i].pid
             << setw(10) << results[i].arrival
             << setw(10) << results[i].burst
             << setw(10) << priority
             << setw(10) << results[i].completion
             << setw(10) << results[i].waiting
             << setw(10) << results[i].turnaround
             << endl;
    }

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << totalWaiting / n << endl;

    cout << "Average Turnaround Time = "
         << totalTurnaround / n << endl;

    cout << "Makespan = " << currentTime << endl;
}


// Preemptive Priority Scheduling
void Scheduler::runPriorityPreemptive(vector<Process> processes)
{
    if (processes.empty())
    {
        cout << "[INFO] No processes available!" << endl;
        return;
    }

    int n = processes.size();

    vector<int> remainingTime(n);

    vector<bool> completed(n, false);

    vector<Segment> segments;

    vector<ProcessResult> results(n);

    int currentTime = 0;
    int completedCount = 0;

    double totalWaiting = 0;
    double totalTurnaround = 0;

    // Initialize remaining time
    for (int i = 0; i < n; i++)
    {
        remainingTime[i] = processes[i].getBurstTime();
    }

    while (completedCount < n)
    {
        int selected = -1;

        // Find highest priority ready process
        for (int i = 0; i < n; i++)
        {
            if (!completed[i] &&
                processes[i].getArrivalTime() <= currentTime)
            {
                if (selected == -1 ||
                    processes[i].getPriority() <
                    processes[selected].getPriority())
                {
                    selected = i;
                }
                else if (
                    processes[i].getPriority() ==
                    processes[selected].getPriority() &&
                    processes[i].getArrivalTime() <
                    processes[selected].getArrivalTime())
                {
                    selected = i;
                }
            }
        }

        // CPU Idle
        if (selected == -1)
        {
            if (!segments.empty() &&
                segments.back().pid == "IDLE")
            {
                segments.back().finish++;
            }
            else
            {
                segments.push_back(
                    {"IDLE", currentTime, currentTime + 1}
                );
            }

            currentTime++;

            continue;
        }

        string pid = processes[selected].getPID();

        // Record execution segment
        if (!segments.empty() &&
            segments.back().pid == pid)
        {
            segments.back().finish++;
        }
        else
        {
            segments.push_back(
                {pid, currentTime, currentTime + 1}
            );
        }

        // Execute one time unit
        remainingTime[selected]--;

        currentTime++;

        // Check process completion
        if (remainingTime[selected] == 0)
        {
            completed[selected] = true;

            completedCount++;

            int arrival = processes[selected].getArrivalTime();

            int burst = processes[selected].getBurstTime();

            int completionTime = currentTime;

            int turnaroundTime = completionTime - arrival;

            int waitingTime = turnaroundTime - burst;

            results[selected] =
            {
                pid,
                arrival,
                burst,
                completionTime,
                waitingTime,
                turnaroundTime
            };

            totalWaiting += waitingTime;

            totalTurnaround += turnaroundTime;
        }
    }

    // Print Gantt Chart
    cout << "\n===== PREEMPTIVE PRIORITY GANTT =====\n";

    vector<int> widths;

    for (int i = 0; i < segments.size(); i++)
    {
        int duration = segments[i].finish - segments[i].start;

        int width = max(7, (int)segments[i].pid.length() + 2);

        width = max(width, duration * 3);

        widths.push_back(width);
    }

    for (int width : widths)
        cout << "+" << string(width, '-');

    cout << "+" << endl;

    for (int i = 0; i < segments.size(); i++)
        cout << "|" << centerText(segments[i].pid, widths[i]);

    cout << "|" << endl;

    for (int width : widths)
        cout << "+" << string(width, '-');

    cout << "+" << endl;

    for (int i = 0; i < segments.size(); i++)
    {
        cout << left << setw(widths[i] + 1)
             << segments[i].start;
    }

    cout << currentTime << endl;

    // Print Results
    cout << "\n===== PREEMPTIVE PRIORITY RESULTS =====\n";

    cout << left
         << setw(10) << "PID"
         << setw(10) << "AT"
         << setw(10) << "BT"
         << setw(10) << "Priority"
         << setw(10) << "CT"
         << setw(10) << "WT"
         << setw(10) << "TAT"
         << endl;

    cout << string(70, '-') << endl;

    for (int i = 0; i < n; i++)
    {
        cout << left
             << setw(10) << results[i].pid
             << setw(10) << results[i].arrival
             << setw(10) << results[i].burst
             << setw(10) << processes[i].getPriority()
             << setw(10) << results[i].completion
             << setw(10) << results[i].waiting
             << setw(10) << results[i].turnaround
             << endl;
    }

    cout << fixed << setprecision(2);

    cout << "\nAverage Waiting Time = "
         << totalWaiting / n << endl;

    cout << "Average Turnaround Time = "
         << totalTurnaround / n << endl;

    cout << "Makespan = " << currentTime << endl;
}


