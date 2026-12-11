#pragma once

#include <memory>
#include <string>

#include "artist.h"
#include "playable.h"

namespace music {

// Трек - наследник Playable
class Track : public Playable {
public:
    Track(int id, std::string title, std::shared_ptr<const Artist> artist, std::string genre,
          int duration_sec);

    // Геттеры
    const Artist& artist() const { return *artist_; }
    const std::string& genre() const { return genre_; }
    int duration_sec() const { return duration_sec_; }

    // Переопределяем методы базового класса
    int TotalDurationSec() const override { return duration_sec_; }
    std::size_t TrackCount() const override { return 1; }
    std::string Kind() const override { return "Track"; }
    std::string Describe() const override;
    bool Matches(const std::string& query) const override;

private:
    // Поля
    std::shared_ptr<const Artist> artist_;
    std::string genre_;
    int duration_sec_;
};

}
