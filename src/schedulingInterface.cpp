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
// 1. Process Struct: Simple data container for a single process
// =============================================================
struct Process {
    string pid;             // Automatic Process ID (P1, P2, ...)
    int idNum;              // Numeric ID
    int arrivalTime;        // Arrival Time (AT)
    int burstTime;          // Burst Time (BT)
    int priority = 0;       // Priority (optional, default = 0)

    // Fields to be filled later by the Scheduling Algorithms team:
    int completionTime = 0;
    int turnaroundTime = 0;
    int waitingTime = 0;
};


// =============================================================
// 2. Global Vector & Simple Functions (No Class)
// =============================================================
vector<Process> processes;        // Dynamic vector to store processes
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
    cout << "Process Management Commands:" << endl;
    cout << "  add process <arrival> <burst> [priority]     - Add a new process" << endl;
    cout << "  delete process <id>                          - Delete a process (e.g., P1)" << endl;
    cout << "  modify process <id> <new_at> <new_bt> [prio] - Modify process attributes" << endl;
    cout << "  set priority <id> <priority>                 - Set process priority" << endl;
    cout << "  display processes                            - Show all processes" << endl;
    cout << "  help | exit                                  - Show help or exit" << endl;
    cout << endl;
}


// =============================================================
// 3. Main Terminal Loop
// =============================================================
int runCLI() {
    ProcessManager manager;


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
        else {
            cout << "[Error] Unknown command. Type 'help' to see valid commands." << endl;
        }
    }
system("pause");
    return 0;
}
