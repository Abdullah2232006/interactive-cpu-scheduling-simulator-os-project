

#include <iostream>

#include "ProcessManager.h"
#include "Scheduler.h"
#include "Results.h"
#include "schedulingInterface.cpp"

using namespace std;

void mainHelpCommand();

int main()
{
    runCLI();
    system("pause");
    return 0;
}

void mainHelpCommand() {
    cout << endl;
    cout << "=====================================================" << endl;
    cout << "   CPU-SIM: Main Menu                                " << endl;
    cout << "=====================================================" << endl;
    cout << "  1. Press 1 to go to scheduling" << endl;
    cout << "  2. Press 2 to go to memory allocation" << endl;
    cout << "  3. Press 3 to go to deadlock detection" << endl;
    cout << endl;
}