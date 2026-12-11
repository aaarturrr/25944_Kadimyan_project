#pragma once

#include <string>

namespace music {

// Исполнитель
class Artist {
public:
    Artist(int id, std::string name);

    int id() const { return id_; }
    const std::string& name() const { return name_; }

private:
    // Поля
    int id_;
    std::string name_;
};

}
