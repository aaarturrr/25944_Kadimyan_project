#pragma once

#include <stdexcept>
#include <string>

namespace music {

// Ошибка каталога: бросаем при неверных данных
class CatalogError : public std::runtime_error {
public:
    explicit CatalogError(const std::string& message) : std::runtime_error(message) {}
};

}
