// =============================================================
// main.cpp — نقطة الدخول الموحدة للمشروع (CLI تفاعلي)
// بيربط الوحدات الموجودة في الريبو:
//   ProcessManager  -> إدارة العمليات (add/delete/modify/display)
//   Scheduler       -> خوارزميات الجدولة (fcfs/sjf/srtf/priority/rr)
//   results_and_gantt (عبر Results.h) -> حساب النتائج + رسم Gantt
// =============================================================
#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ProcessManager.h"
#include "Scheduler.h"
#include "Results.h"

using namespace std;

// Helper: Convert string to lowercase (for case-insensitive commands)
string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
    return s;
}

// Helper: تطبيع معرف العملية ("1" -> "P1" ، "p3" -> "P3") بنفس منطق findProcessIndex القديم
string normalizeId(string id) {
    if (!id.empty()) {
        if (isdigit((unsigned char)id[0])) {
            id = "P" + id;
        } else {
            id[0] = toupper((unsigned char)id[0]);
        }
    }
    return id;
}

// Helper: بيدور على العملية في نسخة الـ manager ويرجّع index (أو -1 لو مش موجود)
int findProcessIndex(ProcessManager& manager, const string& id) {
    const vector<Process> procs = manager.getProcesses();
    for (int i = 0; i < (int)procs.size(); i++) {
        if (procs[i].getPID() == id) {
            return i;
        }
    }
    return -1;
}

// بتشغّل الخوارزمية المطلوبة وبتطبع الـ Gantt chart + جدول النتائج
void runAndReport(ProcessManager& manager,
                  const string& title, const vector<Segment>& timeline) {
    cout << "\nRunning " << title << "...\n";
    try {
        printGanttChart(timeline);
        printResults(calculateResults(manager.getProcesses(), timeline));
    } catch (const invalid_argument& e) {
        cout << "[ERROR] " << e.what() << endl;
    }
}

void printHelp() {
    cout << endl;
    cout << "Process Management Commands:" << endl;
    cout << "  add process <arrival> <burst> [priority]     - Add a new process" << endl;
    cout << "  delete process <id>                          - Delete a process (e.g., P1)" << endl;
    cout << "  modify process <id> <new_at> <new_bt> [prio] - Modify process attributes" << endl;
    cout << "  set priority <id> <priority>                 - Set process priority" << endl;
    cout << "  display processes                            - Show all processes" << endl;
    cout << endl;
    cout << "Scheduling Commands:" << endl;
    cout << "  run fcfs                                     - First-Come, First-Served" << endl;
    cout << "  run sjf                                      - Shortest Job First" << endl;
    cout << "  run srtf                                     - Shortest Remaining Time First" << endl;
    cout << "  run prio                                     - Priority (Non-Preemptive)" << endl;
    cout << "  run priop                                    - Priority (Preemptive)" << endl;
    cout << "  run rr <quantum>                             - Round Robin (e.g., run rr 3)" << endl;
    cout << endl;
    cout << "  help | exit                                  - Show help or exit" << endl;
    cout << endl;
}

// =============================================================
// Main Terminal Loop
// =============================================================
int main() {
    ProcessManager manager;   // نفس كلاس الريبو — مفيش global vector
    Scheduler scheduler;
    string line;

    cout << "=====================================================" << endl;
    cout << "   CPU-SIM: Interactive CPU Scheduling Simulator     " << endl;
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
                cout << "[ERROR] Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            int at, bt, prio = 0;
            if (!(ss >> at >> bt)) {
                cout << "[ERROR] Invalid input. Usage: add process <arrival_time> <burst_time> [priority]" << endl;
                continue;
            }
            ss >> prio;
            // ملاحظة: ProcessManager::addProcess هو اللي بيطبع رسالة التأكيد والتحقق
            manager.addProcess(at, bt, prio);
        }
        else if (cmd == "delete") {
            string type, id;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "") {
                cout << "[ERROR] Usage: delete process <process_id>" << endl;
                continue;
            }
            manager.deleteProcess(normalizeId(id));
        }
        else if (cmd == "modify") {
            string type, id;
            int at, bt, prio;
            ss >> type >> id;
            if (toLower(type) != "process" || id == "" || !(ss >> at >> bt)) {
                cout << "[ERROR] Usage: modify process <process_id> <new_arrival> <new_burst> [new_priority]" << endl;
                continue;
            }
            id = normalizeId(id);

            // ProcessManager::modifyProcess بيحدّث كل الحقول، فلو الأولوية مش مذكورة
            // بنحافظ على القيمة الحالية بدل ما نصفّرها
            int idx = findProcessIndex(manager, id);
            if (idx == -1) {
                cout << "[ERROR] Process not found!" << endl;
                continue;
            }
            if (ss >> prio) {
                manager.modifyProcess(id, at, bt, prio);
            } else {
                int curPrio = manager.getProcesses()[idx].getPriority();
                manager.modifyProcess(id, at, bt, curPrio);
            }
        }
        else if (cmd == "set") {
            string type, id;
            int prio;
            ss >> type >> id >> prio;
            if (toLower(type) != "priority" || id == "" || ss.fail()) {
                cout << "[ERROR] Usage: set priority <process_id> <priority>" << endl;
                continue;
            }
            id = normalizeId(id);

            // مفيش setPriority في ProcessManager، فبنستخدم modifyProcess
            // مع الحفاظ على AT و BT الحاليين
            int idx = findProcessIndex(manager, id);
            if (idx == -1) {
                cout << "[ERROR] Process not found!" << endl;
                continue;
            }
            const vector<Process> procs = manager.getProcesses();
            manager.modifyProcess(id, procs[idx].getArrivalTime(),
                                  procs[idx].getBurstTime(), prio);
            cout << "[OK] Priority of " << id << " set to " << prio << "." << endl;
        }
        else if (cmd == "display") {
            string type;
            ss >> type;
            if (toLower(type) == "processes") {
                manager.displayProcesses();
            } else {
                cout << "[ERROR] Usage: display processes" << endl;
            }
        }
        else if (cmd == "run") {
            string algo;
            ss >> algo;
            algo = toLower(algo);

            if (manager.getProcesses().empty()) {
                cout << "[ERROR] No processes registered. Add processes first." << endl;
                continue;
            }

            vector<Process> procs = manager.getProcesses();   // نسخة مستقلة للجدولة
            try {
                if (algo == "fcfs") {
                    runAndReport(manager, "FCFS", scheduler.fcfs(procs));
                } else if (algo == "sjf") {
                    runAndReport(manager, "SJF", scheduler.sjf(procs));
                } else if (algo == "srtf") {
                    runAndReport(manager, "SRTF", scheduler.srtf(procs));
                } else if (algo == "prio") {
                    runAndReport(manager, "Priority (Non-Preemptive)",
                                 scheduler.priorityScheduling(procs, false));
                } else if (algo == "priop") {
                    runAndReport(manager, "Priority (Preemptive)",
                                 scheduler.priorityScheduling(procs, true));
                } else if (algo == "rr") {
                    int q;
                    if (!(ss >> q)) {
                        cout << "[ERROR] Usage: run rr <quantum> (e.g., run rr 3)" << endl;
                        continue;
                    }
                    runAndReport(manager, "Round Robin (q=" + to_string(q) + ")",
                                 scheduler.roundRobin(procs, q));
                } else {
                    cout << "[ERROR] Unknown algorithm. Try: fcfs, sjf, srtf, prio, priop, rr <quantum>" << endl;
                }
            } catch (const invalid_argument& e) {
                cout << "[ERROR] " << e.what() << endl;
            }
        }
        else {
            cout << "[ERROR] Unknown command. Type 'help' to see valid commands." << endl;
        }
    }

    return 0;
}
