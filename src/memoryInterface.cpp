#include <iostream>
#include <sstream>
#include <string>
#include <cctype>
#include "Memory.h"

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
    std::cout << "  help | back | exit             - Show help or return to main menu" << std::endl;
    std::cout << std::endl;
}

// Interactive terminal loop for Memory Allocation strategies
int runMemoryCLI() {
    MemoryManager mem;
    std::string line;

    std::cout << "=====================================================" << std::endl;
    std::cout << "   CPU-SIM: Memory Allocation                        " << std::endl;
    std::cout << "   Type 'help' to see available commands.            " << std::endl;
    std::cout << "=====================================================" << std::endl << std::endl;

    while (true) {
        std::cout << "CPU-SIM [MEM]> ";
        if (!std::getline(std::cin, line)) break;

        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;
        cmd = memToLower(cmd);

        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "back") {
            std::cout << "Returning to main menu..." << std::endl;
            break;
        }
        else if (cmd == "help") {
            printMemoryHelp();
        }
        else if (cmd == "add") {
            std::string type;
            int size = 0;
            if (!(ss >> type >> size)) {
                std::cout << "[Error] Usage: add block <size> | add request <size>" << std::endl;
                continue;
            }
            type = memToLower(type);
            if (size <= 0) {
                std::cout << "[Error] Size must be positive." << std::endl;
                continue;
            }

            if (type == "block") {
                int id = mem.nextBlock++;
                mem.blocks.push_back({id, size});
                std::cout << "[OK] Block B" << id << " added (Size=" << size << ")" << std::endl;
            }
            else if (type == "request") {
                int id = mem.nextReq++;
                mem.reqs.push_back({id, size});
                std::cout << "[OK] Request R" << id << " added (Size=" << size << ")" << std::endl;
            }
            else {
                std::cout << "[Error] Usage: add block <size> | add request <size>" << std::endl;
            }
        }
        else if (cmd == "display") {
            std::string type;
            ss >> type;
            if (memToLower(type) == "memory") {
                if (mem.blocks.empty() && mem.reqs.empty()) {
                    std::cout << "[INFO] No memory blocks or requests registered." << std::endl;
                } else {
                    printMemoryState(mem);
                }
            } else {
                std::cout << "[Error] Usage: display memory" << std::endl;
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
                std::cout << "[Error] Usage: run <FirstFit|BestFit|WorstFit>" << std::endl;
                continue;
            }

            if (mem.blocks.empty()) {
                std::cout << "[INFO] No memory blocks available!" << std::endl;
                continue;
            }
            if (mem.reqs.empty()) {
                std::cout << "[INFO] No memory requests available!" << std::endl;
                continue;
            }

            printMemResult(mem, allocate(mem, strat), strat);
        }
        else if (cmd == "compare") {
            if (mem.blocks.empty()) {
                std::cout << "[INFO] No memory blocks available!" << std::endl;
                continue;
            }
            if (mem.reqs.empty()) {
                std::cout << "[INFO] No memory requests available!" << std::endl;
                continue;
            }
            printMemCompare(mem);
        }
        else if (cmd == "clear") {
            mem = MemoryManager{};
            std::cout << "[OK] Memory blocks and requests cleared." << std::endl;
        }
        else {
            std::cout << "[Error] Unknown command. Type 'help' to see valid commands." << std::endl;
        }
    }

    return 0;
}
