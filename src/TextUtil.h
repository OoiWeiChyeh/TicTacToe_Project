#pragma once

#include <cstddef>
#include <string>

// Small parsing helpers shared by the keyboard input and both file loaders.
// Everything arriving from outside the program goes through these.
namespace text {

std::string trim(const std::string& value);
std::string lower(const std::string& value);

// The whole string must be a number in [min, max]. Never throws.
bool parseInt(const std::string& value, int min, int max, int& result);

// Returns an empty string when the name is acceptable, else the reason it is not.
std::string nameProblem(const std::string& name);

// Writes to a temporary file, then swaps it in, so a crash halfway through
// should not leave a half-written file behind.
bool writeFileAtomically(const std::string& path, const std::string& content);

// Fails if the file is missing or larger than maxBytes.
bool readSmallFile(const std::string& path, std::size_t maxBytes, std::string& content);

}  // namespace text
