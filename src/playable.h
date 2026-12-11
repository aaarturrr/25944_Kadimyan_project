#pragma once

#include <cstddef>
#include <string>

namespace music {

// Базовый класс для трека, альбома и плейлиста
class Playable {
public:
    Playable(int id, std::string title);
    virtual ~Playable() = default;

    // Общие данные
    int id() const { return id_; }
    const std::string& title() const { return title_; }

    // Каждый наследник считает это по-своему
    virtual int TotalDurationSec() const = 0;
    virtual std::size_t TrackCount() const = 0;
    virtual std::string Kind() const = 0;
    virtual std::string Describe() const = 0;

    // Поиск по названию, наследники дополняют
    virtual bool Matches(const std::string& query) const;

private:
    // Поля
    int id_;
    std::string title_;
};

}
