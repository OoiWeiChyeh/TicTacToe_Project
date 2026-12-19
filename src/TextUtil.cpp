#include "TextUtil.h"

#include <cctype>
#include <cstdio>
#include <fstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace text {

const std::size_t MAX_NAME_LENGTH = 20;

std::string trim(const std::string& value) {
    const char* blanks = " \t\r\n";
    const std::size_t start = value.find_first_not_of(blanks);
    if (start == std::string::npos) return "";
    return value.substr(start, value.find_last_not_of(blanks) - start + 1);
}

std::string lower(const std::string& value) {
    std::string result = value;
    // The cast matters: tolower() on a negative char is undefined behaviour.
    for (char& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}

bool parseInt(const std::string& value, int min, int max, int& result) {
    if (value.empty() || value.size() > 9) return false;  // Nine digits fit an int.
    int parsed = 0;
    for (char c : value) {
        if (c < '0' || c > '9') return false;
        parsed = parsed * 10 + (c - '0');
    }
    if (parsed < min || parsed > max) return false;
    result = parsed;
    return true;
}

std::string nameProblem(const std::string& name) {
    if (name.empty()) return "Name cannot be empty.";
    if (name.size() > MAX_NAME_LENGTH) return "Name must be 20 characters or fewer.";
    bool hasLetter = false;
    for (char c : name) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        hasLetter = hasLetter || letter;
        // An allowlist. It also keeps escape codes, commas and line breaks out
        // of the terminal and the data files.
        if (!letter && c != ' ' && c != '\'' && c != '-' && c != '.' && c != '/') {
            return "Use only letters, spaces, apostrophes, hyphens, periods and slashes.";
        }
    }
    if (!hasLetter) return "Name must contain at least one letter.";
    if (trim(name) != name) return "Name cannot start or end with a space.";
    if (lower(name) == "ai") return "That name is reserved for the computer.";
    return "";
}

bool writeFileAtomically(const std::string& path, const std::string& content) {
    const std::string temporary = path + ".tmp";
    {
        std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
        file << content;
        file.close();
        if (!file) {
            std::remove(temporary.c_str());
            return false;
        }
    }
#ifdef _WIN32
    // std::rename refuses to replace an existing file on Windows.
    const bool moved = MoveFileExA(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    const bool moved = std::rename(temporary.c_str(), path.c_str()) == 0;
#endif
    if (!moved) std::remove(temporary.c_str());
    return moved;
}

bool readSmallFile(const std::string& path, std::size_t maxBytes, std::string& content) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) return false;
    std::string data(maxBytes + 1, '\0');
    file.read(&data[0], static_cast<std::streamsize>(data.size()));
    const std::size_t count = static_cast<std::size_t>(file.gcount());
    if (count > maxBytes) return false;
    data.resize(count);
    content = data;
    return true;
}

}  // namespace text
