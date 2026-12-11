#include "playlist.h"

#include <algorithm>
#include <utility>

#include "errors.h"
#include "util.h"

namespace music {

// Создаём плейлист, владелец обязателен
Playlist::Playlist(int id, std::string title, std::string owner)
    : Playable(id, std::move(title)), owner_(util::Trim(owner)) {
    if (owner_.empty()) {
        throw CatalogError("playlist owner must not be empty");
    }
}

// Добавляем трек без повторов
void Playlist::AddTrack(const std::shared_ptr<Track>& track) {
    if (!track) {
        throw CatalogError("track must not be null");
    }
    if (Contains(track->id())) {
        throw CatalogError("track '" + track->title() + "' is already in the playlist");
    }
    tracks_.push_back(track);
}

// Удаляем трек из плейлиста
bool Playlist::RemoveTrack(int track_id) {
    auto it = std::find_if(tracks_.begin(), tracks_.end(),
                           [track_id](const std::shared_ptr<Track>& t) { return t->id() == track_id; });
    if (it == tracks_.end()) {
        return false;
    }
    tracks_.erase(it);
    return true;
}

// Есть ли трек в плейлисте
bool Playlist::Contains(int track_id) const {
    return std::any_of(tracks_.begin(), tracks_.end(),
                       [track_id](const std::shared_ptr<Track>& t) { return t->id() == track_id; });
}

// Сумма длительностей треков
int Playlist::TotalDurationSec() const {
    int total = 0;
    for (const std::shared_ptr<Track>& track : tracks_) {
        total += track->TotalDurationSec();
    }
    return total;
}

// Строка для вывода
std::string Playlist::Describe() const {
    return "Playlist \"" + title() + "\" of " + owner_ + ", " + std::to_string(tracks_.size()) +
           " tracks, " + util::FormatDuration(TotalDurationSec());
}

// Ищем по названию и владельцу
bool Playlist::Matches(const std::string& query) const {
    return Playable::Matches(query) || util::ContainsIgnoreCase(owner_, query);
}

}
