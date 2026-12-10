#pragma once

#include <stdexcept>
#include <string>

namespace music {

class CatalogError : public std::runtime_error {
public:
    explicit CatalogError(const std::string& message) : std::runtime_error(message) {}
};

}
