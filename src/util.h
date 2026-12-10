#pragma once

#include <string>
#include <vector>

namespace music::util {

std::string FormatDuration(int seconds);

std::string Trim(const std::string& text);

std::string ToLower(const std::string& text);

bool ContainsIgnoreCase(const std::string& text, const std::string& part);

bool TryParseInt(const std::string& text, int& value);

std::string Escape(const std::string& text);
std::string Unescape(const std::string& text);

std::vector<std::string> Split(const std::string& text, char separator);

}
