

#include <iostream>

#include "ProcessManager.h"
#include "Scheduler.h"
#include "Results.h"
#include "schedulingInterface.cpp"
#include "memoryInterface.cpp"

using namespace std;

void mainHelpCommand();

int main()
{
    string choice;
    while (true)
    {
        mainHelpCommand();
        cout << "Select an option: ";
        if (!getline(cin, choice)) break;

        if (choice == "1") {
            runCLI();
        } else if (choice == "2") {
            runMemoryCLI();
        } else if (choice == "3") {
            cout << "[INFO] Deadlock detection is not implemented yet.\n";
        } else if (choice == "0" || choice == "exit") {
            cout << "Goodbye!\n";
            break;
        } else {
            cout << "[Error] Invalid choice. Enter 1, 2, 3, or 0.\n";
        }
    }
    return 0;
}

void mainHelpCommand() {
    cout << endl;
    cout << "=====================================================" << endl;
    cout << "   CPU-SIM: Main Menu                                " << endl;
    cout << "=====================================================" << endl;
    cout << "  1. Press 1 to go to scheduling" << endl;
    cout << "  2. Press 2 to go to memory allocation" << endl;
    cout << "  0. Press 0 to exit" << endl;
    cout << endl;
}