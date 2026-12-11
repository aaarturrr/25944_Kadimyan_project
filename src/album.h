#pragma once

#include <memory>
#include <string>
#include <vector>

#include "artist.h"
#include "playable.h"
#include "track.h"

namespace music {

// Альбом: треки одного исполнителя
class Album : public Playable {
public:
    Album(int id, std::string title, std::shared_ptr<const Artist> artist, int year);

    // Геттеры
    const Artist& artist() const { return *artist_; }
    int year() const { return year_; }
    const std::vector<std::shared_ptr<Track>>& tracks() const { return tracks_; }

    // Работа с треками
    void AddTrack(const std::shared_ptr<Track>& track);
    bool RemoveTrack(int track_id);
    bool Contains(int track_id) const;

    // Переопределяем методы базового класса
    int TotalDurationSec() const override;
    std::size_t TrackCount() const override { return tracks_.size(); }
    std::string Kind() const override { return "Album"; }
    std::string Describe() const override;
    bool Matches(const std::string& query) const override;

private:
    // Поля
    std::shared_ptr<const Artist> artist_;
    int year_;
    std::vector<std::shared_ptr<Track>> tracks_;
};

}
