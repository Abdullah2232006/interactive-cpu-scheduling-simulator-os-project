#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <conio.h>
#include <io.h>
#include <cstdio>
#else
#include <unistd.h>
#endif

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tui {

// ANSI escape code constants
inline constexpr const char* RESET         = "\033[0m";
inline constexpr const char* BOLD          = "\033[1m";
inline constexpr const char* DIM           = "\033[2m";
inline constexpr const char* RED           = "\033[31m";
inline constexpr const char* GREEN         = "\033[32m";
inline constexpr const char* YELLOW        = "\033[33m";
inline constexpr const char* BLUE          = "\033[34m";
inline constexpr const char* MAGENTA       = "\033[35m";
inline constexpr const char* CYAN          = "\033[36m";
inline constexpr const char* WHITE         = "\033[37m";
inline constexpr const char* BRIGHT_BLACK  = "\033[90m";
inline constexpr const char* BG_CYAN_BLACK = "\033[46;30;1m";

// Enables ANSI escape sequences and UTF-8 output on Windows consoles
inline void enableAnsi() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, mode);
        }
    }
    SetConsoleOutputCP(CP_UTF8);
#endif
}

// Returns true when stdin is attached to an interactive terminal (not piped)
inline bool isInteractive() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

// Clears the terminal screen when running interactively
inline void clearScreen() {
    if (isInteractive()) {
        std::cout << "\033[2J\033[H" << std::flush;
    }
}

// Deterministic color for a process ID ("IDLE" is dimmed gray)
inline const char* colorForPid(const std::string& pid) {
    if (pid == "IDLE") return BRIGHT_BLACK;

    static constexpr const char* palette[] = {
        CYAN, GREEN, YELLOW, MAGENTA, BLUE
    };
    constexpr size_t paletteSize = sizeof(palette) / sizeof(palette[0]);

    // Extract trailing digits if present (e.g., "P1" -> 0, "P2" -> 1, ...)
    size_t pos = pid.size();
    while (pos > 0 && std::isdigit(static_cast<unsigned char>(pid[pos - 1]))) {
        --pos;
    }
    if (pos < pid.size()) {
        size_t num = 0;
        for (size_t i = pos; i < pid.size(); ++i) {
            num = num * 10 + static_cast<size_t>(pid[i] - '0');
        }
        return palette[(num > 0 ? num - 1 : 0) % paletteSize];
    }

    // Fallback hash for non-numeric identifiers
    size_t hash = 0;
    for (unsigned char c : pid) {
        hash = hash * 31 + c;
    }
    return palette[hash % paletteSize];
}

// Prints a double-line UTF-8 framed banner (auto-widens to avoid truncating text)
inline void printBanner(const std::string& title, const std::string& subtitle = "") {
    const int needed = static_cast<int>(std::max(title.size(), subtitle.size())) + 4;
    const int innerWidth = std::max(58, needed);

    std::string horiz;
    for (int i = 0; i < innerWidth; ++i) {
        horiz += "\xE2\x95\x90"; // ═
    }

    auto formatLine = [](const std::string& text, int width) -> std::string {
        std::string out = "  " + text;
        if (static_cast<int>(out.size()) > width) {
            out = out.substr(0, static_cast<size_t>(width));
        } else {
            out += std::string(static_cast<size_t>(width - static_cast<int>(out.size())), ' ');
        }
        return out;
    };

    std::cout << CYAN << BOLD << "\xE2\x95\x94" << horiz << "\xE2\x95\x97" << RESET << "\n";
    std::cout << CYAN << BOLD << "\xE2\x95\x91" << RESET
              << BOLD << WHITE << formatLine(title, innerWidth) << RESET
              << CYAN << BOLD << "\xE2\x95\x91" << RESET << "\n";
    if (!subtitle.empty()) {
        std::cout << CYAN << BOLD << "\xE2\x95\x91" << RESET
                  << DIM << formatLine(subtitle, innerWidth) << RESET
                  << CYAN << BOLD << "\xE2\x95\x91" << RESET << "\n";
    }
    std::cout << CYAN << BOLD << "\xE2\x95\x9A" << horiz << "\xE2\x95\x9D" << RESET << "\n\n";
}

// Color-coded status messages
inline void printOk(const std::string& msg) {
    std::cout << GREEN << BOLD << "[OK] " << RESET << msg << "\n";
}

inline void printError(const std::string& msg) {
    std::cout << RED << BOLD << "[Error] " << RESET << msg << "\n";
}

inline void printInfo(const std::string& msg) {
    std::cout << YELLOW << BOLD << "[INFO] " << RESET << msg << "\n";
}

// Waits for a single keypress when interactive (no-op when stdin is piped)
inline void waitForKey(const std::string& prompt = "Press any key to continue...") {
    if (!isInteractive()) return;
    std::cout << "\n" << DIM << prompt << RESET << std::flush;
#ifdef _WIN32
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        (void)_getch();
    }
#else
    (void)std::cin.get();
#endif
    std::cout << "\n";
}

// Interactive arrow-key menu with automatic fallback to getline when piped.
// Returns the 0-based index of the selected item, or -1 on Esc/Q/EOF.
inline int selectMenu(const std::string& title,
                      const std::string& subtitle,
                      const std::vector<std::string>& items) {
    if (items.empty()) return -1;

    const int n = static_cast<int>(items.size());

    // Non-interactive (piped) fallback
    if (!isInteractive()) {
        while (true) {
            printBanner(title, subtitle);
            for (int i = 0; i < n; ++i) {
                if (i == n - 1 && (items[i] == "Exit" || items[i] == "exit")) {
                    std::cout << "  0. " << items[i] << "\n";
                } else {
                    std::cout << "  " << (i + 1) << ". " << items[i] << "\n";
                }
            }
            std::cout << "\nSelect an option: ";
            std::string line;
            if (!std::getline(std::cin, line)) return -1;

            // Trim whitespace
            size_t first = line.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) continue;
            size_t last = line.find_last_not_of(" \t\r\n");
            std::string trimmed = line.substr(first, last - first + 1);

            std::string lower = trimmed;
            for (char& c : lower) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }

            if (trimmed == "0" || lower == "exit" || lower == "q") {
                return n - 1;
            }

            bool allDigits = true;
            for (unsigned char c : trimmed) {
                if (!std::isdigit(c)) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int choice = 0;
                std::istringstream iss(trimmed);
                if (iss >> choice && choice >= 1 && choice <= n) {
                    return choice - 1;
                }
            }

            printError("Invalid choice. Enter 1-" + std::to_string(n) + " or 0 to exit.");
        }
    }

#ifdef _WIN32
    int selected = 0;
    size_t maxLabelLen = 0;
    for (const auto& item : items) {
        maxLabelLen = std::max(maxLabelLen, item.size());
    }

    while (true) {
        clearScreen();
        printBanner(title, subtitle);

        for (int i = 0; i < n; ++i) {
            std::string label = std::to_string(i + 1) + ". " + items[i];
            size_t targetLen = maxLabelLen + 4;
            if (label.size() < targetLen) {
                label += std::string(targetLen - label.size(), ' ');
            }

            if (i == selected) {
                std::cout << "  " << BG_CYAN_BLACK << " > " << label << " " << RESET << "\n";
            } else {
                std::cout << "     " << DIM << (i + 1) << ". " << RESET << items[i] << "\n";
            }
        }

        std::cout << "\n" << DIM
                  << "Up/Down (or W/S): Navigate  |  Enter: Select  |  1-"
                  << n << ": Quick Pick  |  Esc/Q: Exit"
                  << RESET << std::flush;

        int key = _getch();
        if (key == 224 || key == 0) {
            int arrow = _getch();
            if (arrow == 72) { // Up
                selected = (selected - 1 + n) % n;
            } else if (arrow == 80) { // Down
                selected = (selected + 1) % n;
            }
        } else if (key == 'w' || key == 'W' || key == 'k' || key == 'K') {
            selected = (selected - 1 + n) % n;
        } else if (key == 's' || key == 'S' || key == 'j' || key == 'J') {
            selected = (selected + 1) % n;
        } else if (key == 13) { // Enter
            return selected;
        } else if (key == 27 || key == 'q' || key == 'Q') { // Esc or Q
            return -1;
        } else if (key == '0') {
            return n - 1;
        } else if (key >= '1' && key <= '9') {
            int idx = key - '1';
            if (idx < n) {
                return idx;
            }
        }
    }
#else
    // POSIX interactive fallback (numbered prompt)
    while (true) {
        clearScreen();
        printBanner(title, subtitle);
        for (int i = 0; i < n; ++i) {
            std::cout << "  " << DIM << (i + 1) << ". " << RESET << items[i] << "\n";
        }
        std::cout << "\nSelect an option (0 to exit): ";
        std::string line;
        if (!std::getline(std::cin, line)) return -1;
        if (line == "0" || line == "q" || line == "Q") return -1;
        std::istringstream iss(line);
        int choice = 0;
        if (iss >> choice && choice >= 1 && choice <= n) {
            return choice - 1;
        }
        printError("Invalid choice.");
    }
#endif
}

} // namespace tui
