

#include <iostream>
#include <vector>

#include "Tui.h"
#include "ProcessManager.h"
#include "Scheduler.h"
#include "Results.h"
#include "schedulingInterface.cpp"
#include "memoryInterface.cpp"

using namespace std;

int main()
{
    tui::enableAnsi();

    const vector<string> menuItems = {
        "CPU Scheduling Simulator",
        "Memory Allocation Simulator",
        "Deadlock Detection (Coming Soon)",
        "Exit"
    };

    while (true)
    {
        int choice = tui::selectMenu(
            "CPU-SIM: OS Simulator",
            "Interactive CPU Scheduling & Memory Allocation",
            menuItems
        );

        if (choice == 0) {
            runCLI();
        } else if (choice == 1) {
            runMemoryCLI();
        } else if (choice == 2) {
            tui::printInfo("Deadlock detection is not implemented yet.");
            tui::waitForKey();
        } else if (choice == 3 || choice == -1) {
            cout << "\n" << tui::CYAN << tui::BOLD << "Goodbye!" << tui::RESET << "\n";
            break;
        }
    }
    return 0;
}