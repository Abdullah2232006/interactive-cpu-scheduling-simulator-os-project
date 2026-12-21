#include <iostream>
#include <sstream>
#include <string>
#include <cctype>
#include "Memory.h"
#include "Tui.h"

// Helper: Convert string to lowercase (static to avoid colliding with schedulingInterface.cpp)
static std::string memToLower(std::string s) {
    for (size_t i = 0; i < s.length(); i++) {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

// Prints available commands for the Memory Allocation CLI
static void printMemoryHelp() {
    std::cout << std::endl;
    std::cout << "Memory Allocation Commands:" << std::endl;
    std::cout << "  add block <size>               - Add a memory block (partition)" << std::endl;
    std::cout << "  add request <size>             - Add a memory allocation request" << std::endl;
    std::cout << "  display memory                 - Show all blocks and requests" << std::endl;
    std::cout << "  run FirstFit                   - Run First Fit allocation" << std::endl;
    std::cout << "  run BestFit                    - Run Best Fit allocation" << std::endl;
    std::cout << "  run WorstFit                   - Run Worst Fit allocation" << std::endl;
    std::cout << "  compare                        - Compare First Fit, Best Fit, and Worst Fit" << std::endl;
    std::cout << "  clear                          - Clear all blocks and requests" << std::endl;
    std::cout << "  cls                            - Clear the screen" << std::endl;
    std::cout << "  help | back | exit             - Show help or return to main menu" << std::endl;
    std::cout << std::endl;
}

// Interactive terminal loop for Memory Allocation strategies
int runMemoryCLI() {
    MemoryManager mem;
    std::string line;

    tui::clearScreen();
    tui::printBanner("CPU-SIM: Memory Allocation",
                     "Type 'help' for commands | 'cls' to clear | 'back' for menu");

    while (true) {
        std::cout << tui::BOLD << tui::MAGENTA << "CPU-SIM [MEM]> " << tui::RESET;
        if (!std::getline(std::cin, line)) break;

        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;
        cmd = memToLower(cmd);

        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "back") {
            std::cout << tui::DIM << "Returning to main menu..." << tui::RESET << std::endl;
            break;
        }
        else if (cmd == "cls") {
            tui::clearScreen();
            tui::printBanner("CPU-SIM: Memory Allocation",
                             "Type 'help' for commands | 'cls' to clear | 'back' for menu");
        }
        else if (cmd == "help") {
            printMemoryHelp();
        }
        else if (cmd == "add") {
            std::string type;
            int size = 0;
            if (!(ss >> type >> size)) {
                tui::printError("Usage: add block <size> | add request <size>");
                continue;
            }
            type = memToLower(type);
            if (size <= 0) {
                tui::printError("Size must be positive.");
                continue;
            }

            if (type == "block") {
                int id = mem.nextBlock++;
                mem.blocks.push_back({id, size});
                tui::printOk("Block B" + std::to_string(id) + " added (Size=" + std::to_string(size) + ")");
            }
            else if (type == "request") {
                int id = mem.nextReq++;
                mem.reqs.push_back({id, size});
                tui::printOk("Request R" + std::to_string(id) + " added (Size=" + std::to_string(size) + ")");
            }
            else {
                tui::printError("Usage: add block <size> | add request <size>");
            }
        }
        else if (cmd == "display") {
            std::string type;
            ss >> type;
            if (memToLower(type) == "memory") {
                if (mem.blocks.empty() && mem.reqs.empty()) {
                    tui::printInfo("No memory blocks or requests registered.");
                } else {
                    printMemoryState(mem);
                }
            } else {
                tui::printError("Usage: display memory");
            }
        }
        else if (cmd == "run") {
            std::string stratArg;
            ss >> stratArg;
            stratArg = memToLower(stratArg);

            std::string strat;
            if (stratArg == "firstfit") strat = "FIRSTFIT";
            else if (stratArg == "bestfit") strat = "BESTFIT";
            else if (stratArg == "worstfit") strat = "WORSTFIT";
            else {
                tui::printError("Usage: run <FirstFit|BestFit|WorstFit>");
                continue;
            }

            if (mem.blocks.empty()) {
                tui::printInfo("No memory blocks available!");
                continue;
            }
            if (mem.reqs.empty()) {
                tui::printInfo("No memory requests available!");
                continue;
            }

            printMemResult(mem, allocate(mem, strat), strat);
        }
        else if (cmd == "compare") {
            if (mem.blocks.empty()) {
                tui::printInfo("No memory blocks available!");
                continue;
            }
            if (mem.reqs.empty()) {
                tui::printInfo("No memory requests available!");
                continue;
            }
            printMemCompare(mem);
        }
        else if (cmd == "clear") {
            mem = MemoryManager{};
            tui::printOk("Memory blocks and requests cleared.");
        }
        else {
            tui::printError("Unknown command. Type 'help' to see valid commands.");
        }
    }

    return 0;
}
