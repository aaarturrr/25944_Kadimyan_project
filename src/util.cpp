#include "util.h"

#include <cctype>
#include <exception>

namespace music::util {

namespace {

// Число в две цифры: 5 -> 05
std::string TwoDigits(int value) {
    return (value < 10 ? "0" : "") + std::to_string(value);
}

}

// Секунды в вид 3:25 или 1:02:05
std::string FormatDuration(int seconds) {
    if (seconds < 0) {
        seconds = 0;
    }
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;
    if (hours > 0) {
        return std::to_string(hours) + ":" + TwoDigits(minutes) + ":" + TwoDigits(secs);
    }
    return std::to_string(minutes) + ":" + TwoDigits(secs);
}

// Убираем пробелы по краям
std::string Trim(const std::string& text) {
    const char* whitespace = " \t\r\n";
    std::size_t begin = text.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(whitespace);
    return text.substr(begin, end - begin + 1);
}

// В нижний регистр (только латиница)
std::string ToLower(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        unsigned char u = static_cast<unsigned char>(c);
        if (u < 128) {
            c = static_cast<char>(std::tolower(u));
        }
    }
    return result;
}

// Поиск подстроки без учёта регистра
bool ContainsIgnoreCase(const std::string& text, const std::string& part) {
    return ToLower(text).find(ToLower(part)) != std::string::npos;
}

// Пробуем перевести строку в число
bool TryParseInt(const std::string& text, int& value) {
    std::string trimmed = Trim(text);
    if (trimmed.empty()) {
        return false;
    }
    try {
        std::size_t used = 0;
        int parsed = std::stoi(trimmed, &used);
        if (used != trimmed.size()) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Прячем спецсимволы перед записью в файл
std::string Escape(const std::string& text) {
    std::string result;
    for (char c : text) {
        switch (c) {
            case '\\': result += "\\\\"; break;
            case '|': result += "\\|"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            default: result += c; break;
        }
    }
    return result;
}

// Возвращаем спецсимволы обратно
std::string Unescape(const std::string& text) {
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            ++i;
            if (text[i] == 'n') {
                result += '\n';
            } else if (text[i] == 'r') {
                result += '\r';
            } else {
                result += text[i];
            }
        } else {
            result += text[i];
        }
    }
    return result;
}

// Делим строку по разделителю
std::vector<std::string> Split(const std::string& text, char separator) {
    std::vector<std::string> parts(1);
    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\\' && i + 1 < text.size()) {
            parts.back() += c;
            parts.back() += text[i + 1];
            ++i;
        } else if (c == separator) {
            parts.emplace_back();
        } else {
            parts.back() += c;
        }
    }
    return parts;
}

}
