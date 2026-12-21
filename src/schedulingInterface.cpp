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
#include "Tui.h"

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

    cout << "  cls / clear                                  - Clear the screen\n";
    cout << "  help                                         - Show this help menu\n";
    cout << "  exit                                         - Return to main menu\n";
    cout << endl;
}


// =============================================================
// 3. Main Terminal Loop
// =============================================================
int runCLI() {
    ProcessManager manager;
    Scheduler scheduler;


    string line;

    tui::clearScreen();
    tui::printBanner("CPU-SIM: Process Scheduling",
                     "Type 'help' for commands | 'cls' to clear | 'exit' for menu");

    while (true) {
        cout << tui::BOLD << tui::CYAN << "CPU-SIM> " << tui::RESET;
        if (!getline(cin, line)) break;

        stringstream ss(line);
        string cmd;
        ss >> cmd;
        cmd = toLower(cmd);

        if (cmd == "") continue;

        if (cmd == "exit") {
            cout << tui::DIM << "Returning to main menu..." << tui::RESET << endl;
            break;
        }
        else if (cmd == "cls" || cmd == "clear") {
            tui::clearScreen();
            tui::printBanner("CPU-SIM: Process Scheduling",
                             "Type 'help' for commands | 'cls' to clear | 'exit' for menu");
        }
        else if (cmd == "help") {
            printHelp();
        }
        else if (cmd == "add") {
            string type;
            ss >> type;
            if (toLower(type) != "process") {
                tui::printError("Usage: add process <arrival_time> <burst_time> [priority]");
                continue;
            }
            int at, bt, prio = 0;
            if (!(ss >> at >> bt)) {
                tui::printError("Invalid input. Usage: add process <arrival_time> <burst_time> [priority]");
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
                tui::printError("Usage: delete process <process_id>");
                continue;
            }
            manager.deleteProcess(id);
        }
        else if (cmd == "modify") {
            string type, id;
            int at, bt, prio;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "" || !(ss >> at >> bt)) {
                tui::printError("Usage: modify process <process_id> <new_arrival> <new_burst> [new_priority]");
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
                tui::printError("Usage: display processes");
            }
        }
        else if (cmd == "run") {
            string algo;
            ss >> algo;
            algo = toLower(algo);

            if (algo == "") {
                tui::printError("Usage: run <FCFS|SJF|SRTF|Priority|RR> [options]");
                continue;
            }

            vector<Process> processes = manager.getProcesses();
            if (processes.empty()) {
                tui::printInfo("No processes available!");
                continue;
            }

            try {
                vector<Segment> timeline;
                if (algo == "fcfs") {
                    cout << "\n" << tui::BOLD << tui::CYAN << "--- FCFS ---" << tui::RESET << "\n";
                    timeline = scheduler.fcfs(processes);
                }
                else if (algo == "sjf") {
                    cout << "\n" << tui::BOLD << tui::CYAN << "--- SJF ---" << tui::RESET << "\n";
                    timeline = scheduler.sjf(processes);
                }
                else if (algo == "srtf") {
                    cout << "\n" << tui::BOLD << tui::CYAN << "--- SRTF ---" << tui::RESET << "\n";
                    timeline = scheduler.srtf(processes);
                }
                else if (algo == "priority") {
                    string mode;
                    ss >> mode;
                    mode = toLower(mode);
                    bool preemptive = (mode == "p" || mode == "preemptive");
                    if (mode != "" && !preemptive && mode != "np" && mode != "non-preemptive") {
                        tui::printError("Usage: run Priority [np|p]");
                        continue;
                    }
                    cout << "\n" << tui::BOLD << tui::CYAN
                         << "--- Priority (" << (preemptive ? "Preemptive" : "Non-Preemptive") << ") ---"
                         << tui::RESET << "\n";
                    timeline = scheduler.priorityScheduling(processes, preemptive);
                }
                else if (algo == "rr") {
                    int quantum;
                    if (!(ss >> quantum) || quantum <= 0) {
                        tui::printError("Usage: run RR <positive_quantum>");
                        continue;
                    }
                    cout << "\n" << tui::BOLD << tui::CYAN
                         << "--- Round Robin (q=" << quantum << ") ---"
                         << tui::RESET << "\n";
                    timeline = scheduler.roundRobin(processes, quantum);
                }
                else {
                    tui::printError("Unknown algorithm '" + algo + "'. Use: FCFS, SJF, SRTF, Priority, RR");
                    continue;
                }

                printGanttChart(timeline);
                printResults(calculateResults(processes, timeline));
            }
            catch (const exception& e) {
                tui::printError(e.what());
            }
        }
        else {
            tui::printError("Unknown command. Type 'help' to see valid commands.");
        }
    }
    return 0;
}
