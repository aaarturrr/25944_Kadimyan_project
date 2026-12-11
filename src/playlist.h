#pragma once

#include <memory>
#include <string>
#include <vector>

#include "playable.h"
#include "track.h"

namespace music {

// Плейлист пользователя: любые треки
class Playlist : public Playable {
public:
    Playlist(int id, std::string title, std::string owner);

    // Геттеры
    const std::string& owner() const { return owner_; }
    const std::vector<std::shared_ptr<Track>>& tracks() const { return tracks_; }

    // Работа с треками
    void AddTrack(const std::shared_ptr<Track>& track);
    bool RemoveTrack(int track_id);
    bool Contains(int track_id) const;

    // Переопределяем методы базового класса
    int TotalDurationSec() const override;
    std::size_t TrackCount() const override { return tracks_.size(); }
    std::string Kind() const override { return "Playlist"; }
    std::string Describe() const override;
    bool Matches(const std::string& query) const override;

private:
    // Поля
    std::string owner_;
    std::vector<std::shared_ptr<Track>> tracks_;
};

}
