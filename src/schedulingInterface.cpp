#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>
#include "Scheduler.h"
#include "Process.h"
#include "Results.h"
#include "ProcessManager.h"

using namespace std;


// =============================================================
// 1. Global Vector & Simple Functions (No Class)
// =============================================================
int nextId = 1;                   // Counter for automatic IDs (P1, P2, ...)


// Helper: Convert string to lowercase (for case-insensitive commands)
string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
    return s;
}


void printHelp() {
    cout << endl;
    cout << "Welcome to the scheduling algorithm simulator." << endl;
    cout << "Process Management & Scheduling Algorithms Commands:" << endl;
    cout << "  add process <arrival> <burst> [priority]     - Add a new process" << endl;
    cout << "  delete process <id>                          - Delete a process (e.g., P1)" << endl;
    cout << "  modify process <id> <new_at> <new_bt> [prio] - Modify process attributes" << endl;
    cout << "  set priority <id> <priority>                 - Set process priority" << endl;
    cout << "  display processes                            - Show all processes" << endl;
    
    cout << "  run FCFS                                     - Run First-Come, First-Served scheduling" << endl;
    cout << "  run SJF                                      - Run Shortest Job First scheduling" << endl;
    cout << "  run SRTF                                     - Run Shortest Remaining Time First scheduling" << endl;
    cout << "  run Priority                                 - Run Priority scheduling" << endl;
    cout << "  run RR <quantum>                             - Run Round Robin scheduling with the specified quantum" << endl;

    cout << "help\n";
    cout << "exit\n";
    cout << endl;
}


// =============================================================
// 3. Main Terminal Loop
// =============================================================
int runCLI() {
    ProcessManager manager;
    Scheduler scheduler;


    string line;

    cout << "=====================================================" << endl;
    cout << "   CPU-SIM: Process Management                       " << endl;
    cout << "   Type 'help' to see available commands.            " << endl;
    cout << "=====================================================" << endl << endl;

    while (true) {
        cout << "CPU-SIM> ";
        if (!getline(cin, line)) break;

        stringstream ss(line);
        string cmd;
        ss >> cmd;
        cmd = toLower(cmd);

        if (cmd == "") continue;

        if (cmd == "exit") {
            cout << "Exiting..." << endl;
            break;
        }
        else if (cmd == "help") {
            printHelp();
        }
        else if (cmd == "add") {
            string type;
            ss >> type;
            if (toLower(type) != "process") {
                cout << "[Error] Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            int at, bt, prio = 0;
            if (!(ss >> at >> bt)) {
                cout << "[Error] Invalid input. Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            ss >> prio;
            // addProcess(at, bt, prio);
            manager.addProcess(at, bt, prio);
        }
        else if (cmd == "delete") {
            string type, id;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "") {
                cout << "[Error] Usage: delete process <process_id>" << endl;
                continue;
            }
            manager.deleteProcess(id);
        }
        else if (cmd == "modify") {
            string type, id;
            int at, bt, prio;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "" || !(ss >> at >> bt)) {
                cout << "[Error] Usage: modify process <process_id> <new_arrival> <new_burst> [new_priority]" << endl;
                continue;
            }
            prio = 0;
            ss >> prio;
            manager.modifyProcess(id, at, bt, prio);
        }
        else if (cmd == "display") {
            string type;
            ss >> type;
            if (toLower(type) == "processes") {
                manager.displayProcesses();
            } else {
                cout << "[Error] Usage: display processes" << endl;
            }
        }
        else if (cmd == "run") {
            string algo;
            ss >> algo;
            algo = toLower(algo);

            if (algo == "") {
                cout << "[Error] Usage: run <FCFS|SJF|SRTF|Priority|RR> [options]" << endl;
                continue;
            }

            vector<Process> processes = manager.getProcesses();
            if (processes.empty()) {
                cout << "[INFO] No processes available!" << endl;
                continue;
            }

            try {
                vector<Segment> timeline;
                if (algo == "fcfs") {
                    cout << "\n--- FCFS ---\n";
                    timeline = scheduler.fcfs(processes);
                }
                else if (algo == "sjf") {
                    cout << "\n--- SJF ---\n";
                    timeline = scheduler.sjf(processes);
                }
                else if (algo == "srtf") {
                    cout << "\n--- SRTF ---\n";
                    timeline = scheduler.srtf(processes);
                }
                else if (algo == "priority") {
                    string mode;
                    ss >> mode;
                    mode = toLower(mode);
                    bool preemptive = (mode == "p" || mode == "preemptive");
                    if (mode != "" && !preemptive && mode != "np" && mode != "non-preemptive") {
                        cout << "[Error] Usage: run Priority [np|p]" << endl;
                        continue;
                    }
                    cout << "\n--- Priority (" << (preemptive ? "Preemptive" : "Non-Preemptive") << ") ---\n";
                    timeline = scheduler.priorityScheduling(processes, preemptive);
                }
                else if (algo == "rr") {
                    int quantum;
                    if (!(ss >> quantum) || quantum <= 0) {
                        cout << "[Error] Usage: run RR <positive_quantum>" << endl;
                        continue;
                    }
                    cout << "\n--- Round Robin (q=" << quantum << ") ---\n";
                    timeline = scheduler.roundRobin(processes, quantum);
                }
                else {
                    cout << "[Error] Unknown algorithm '" << algo << "'. Use: FCFS, SJF, SRTF, Priority, RR" << endl;
                    continue;
                }

                printGanttChart(timeline);
                printResults(calculateResults(processes, timeline));
            }
            catch (const exception& e) {
                cout << "[Error] " << e.what() << endl;
            }
        }
        else {
            cout << "[Error] Unknown command. Type 'help' to see valid commands." << endl;
        }
    }
    system("pause");
    return 0;
}
