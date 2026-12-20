#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

const int MAX_PROCESSES = 100; // Maximum number of processes in the array

// Helper: Convert string to lowercase (for case-insensitive commands)
string toLower(string s) {
    for (int i = 0; i < s.length(); i++) {
        s[i] = tolower(s[i]);
    }
    return s;
}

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
// 2. Global Array & Simple Functions (No Class, No Vector)
// =============================================================
Process processes[MAX_PROCESSES]; // Normal fixed-size array
int processCount = 0;             // Current number of active processes
int nextId = 1;                   // Counter for automatic IDs (P1, P2, ...)

// Helper: Find process index in the array (returns -1 if not found)
int findProcessIndex(string id) {
    if (id != "") {
        if (isdigit(id[0])) {
            id = "P" + id;
        } else {
            id[0] = toupper(id[0]);
        }
    }
    for (int i = 0; i < processCount; i++) {
        if (processes[i].pid == id) {
            return i;
        }
    }
    return -1;
}

// 1. Add Process
void addProcess(int at, int bt, int prio = 0) {
    if (processCount >= MAX_PROCESSES) {
        cout << "[Error] Maximum process limit (" << MAX_PROCESSES << ") reached." << endl;
        return;
    }
    if (at < 0 || bt <= 0) {
        cout << "[Error] Arrival Time must be >= 0 and Burst Time must be > 0." << endl;
        return;
    }

    Process p;
    p.idNum = nextId++;
    p.pid = "P" + to_string(p.idNum);
    p.arrivalTime = at;
    p.burstTime = bt;
    p.priority = prio;

    processes[processCount] = p;
    processCount++;

    cout << "[OK] Process " << p.pid
         << " added (AT=" << at << ", BT=" << bt
         << ", Priority=" << prio << ")" << endl;
}

// 2. Delete Process (using array shifting instead of vector.erase)
void deleteProcess(string id) {
    int idx = findProcessIndex(id);
    if (idx == -1) {
        cout << "[Error] Process " << id << " not found." << endl;
        return;
    }

    string removedPid = processes[idx].pid;

    // Shift all elements after 'idx' one step to the left
    for (int i = idx; i < processCount - 1; i++) {
        processes[i] = processes[i + 1];
    }
    processCount--;

    cout << "[OK] Process " << removedPid << " deleted." << endl;
}

// 3. Modify Process
void modifyProcess(string id, int newAt, int newBt, bool hasPrio = false, int newPrio = 0) {
    if (newAt < 0 || newBt <= 0) {
        cout << "[Error] Arrival Time must be >= 0 and Burst Time must be > 0." << endl;
        return;
    }

    int idx = findProcessIndex(id);
    if (idx == -1) {
        cout << "[Error] Process " << id << " not found." << endl;
        return;
    }

    processes[idx].arrivalTime = newAt;
    processes[idx].burstTime = newBt;
    if (hasPrio) {
        processes[idx].priority = newPrio;
    }

    cout << "[OK] Process " << processes[idx].pid << " updated (AT=" << newAt
         << ", BT=" << newBt << ", Priority=" << processes[idx].priority << ")" << endl;
}

// Set Priority separately
void setPriority(string id, int prio) {
    int idx = findProcessIndex(id);
    if (idx == -1) {
        cout << "[Error] Process " << id << " not found." << endl;
        return;
    }

    processes[idx].priority = prio;
    cout << "[OK] Priority of " << processes[idx].pid << " set to " << prio << "." << endl;
}

// 4. Display Processes
void displayProcesses() {
    if (processCount == 0) {
        cout << "No processes registered." << endl;
        return;
    }

    cout << endl;
    cout << left << setw(12) << "Process"
         << setw(15) << "Arrival Time"
         << setw(15) << "Burst Time"
         << setw(10) << "Priority" << endl;
    cout << "----------------------------------------------------" << endl;

    for (int i = 0; i < processCount; i++) {
        cout << left << setw(12) << processes[i].pid
             << setw(15) << processes[i].arrivalTime
             << setw(15) << processes[i].burstTime
             << setw(10) << processes[i].priority << endl;
    }
    cout << endl;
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
int main() {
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
            addProcess(at, bt, prio);
        }
        else if (cmd == "delete") {
            string type, id;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "") {
                cout << "[Error] Usage: delete process <process_id>" << endl;
                continue;
            }
            deleteProcess(id);
        }
        else if (cmd == "modify") {
            string type, id;
            int at, bt, prio;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "" || !(ss >> at >> bt)) {
                cout << "[Error] Usage: modify process <process_id> <new_arrival> <new_burst> [new_priority]" << endl;
                continue;
            }
            if (ss >> prio) {
                modifyProcess(id, at, bt, true, prio);
            } else {
                modifyProcess(id, at, bt, false);
            }
        }
        else if (cmd == "set") {
            string type, id;
            int prio;
            ss >> type >> id >> prio;
            if (toLower(type) != "priority" || id == "" || ss.fail()) {
                cout << "[Error] Usage: set priority <process_id> <priority>" << endl;
                continue;
            }
            setPriority(id, prio);
        }
        else if (cmd == "display") {
            string type;
            ss >> type;
            if (toLower(type) == "processes") {
                displayProcesses();
            } else {
                cout << "[Error] Usage: display processes" << endl;
            }
        }
        else {
            cout << "[Error] Unknown command. Type 'help' to see valid commands." << endl;
        }
    }

    return 0;
}
