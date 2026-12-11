#include "album.h"

#include <algorithm>
#include <utility>

#include "errors.h"
#include "util.h"

namespace music {

// Создаём альбом и проверяем год
Album::Album(int id, std::string title, std::shared_ptr<const Artist> artist, int year)
    : Playable(id, std::move(title)), artist_(std::move(artist)), year_(year) {
    if (!artist_) {
        throw CatalogError("album must have an artist");
    }
    if (year_ < 1900 || year_ > 2100) {
        throw CatalogError("album year must be in range 1900..2100");
    }
}

// Добавляем трек: только своего исполнителя и без повторов
void Album::AddTrack(const std::shared_ptr<Track>& track) {
    if (!track) {
        throw CatalogError("track must not be null");
    }
    if (track->artist().id() != artist_->id()) {
        throw CatalogError("track '" + track->title() + "' belongs to another artist");
    }
    if (Contains(track->id())) {
        throw CatalogError("track '" + track->title() + "' is already in the album");
    }
    tracks_.push_back(track);
}

// Удаляем трек из альбома
bool Album::RemoveTrack(int track_id) {
    auto it = std::find_if(tracks_.begin(), tracks_.end(),
                           [track_id](const std::shared_ptr<Track>& t) { return t->id() == track_id; });
    if (it == tracks_.end()) {
        return false;
    }
    tracks_.erase(it);
    return true;
}

// Есть ли трек в альбоме
bool Album::Contains(int track_id) const {
    return std::any_of(tracks_.begin(), tracks_.end(),
                       [track_id](const std::shared_ptr<Track>& t) { return t->id() == track_id; });
}

// Сумма длительностей треков
int Album::TotalDurationSec() const {
    int total = 0;
    for (const std::shared_ptr<Track>& track : tracks_) {
        total += track->TotalDurationSec();
    }
    return total;
}

// Строка для вывода
std::string Album::Describe() const {
    return "Album \"" + title() + "\" by " + artist_->name() + " (" + std::to_string(year_) + "), " +
           std::to_string(tracks_.size()) + " tracks, " + util::FormatDuration(TotalDurationSec());
}

// Ищем по названию и исполнителю
bool Album::Matches(const std::string& query) const {
    return Playable::Matches(query) || util::ContainsIgnoreCase(artist_->name(), query);
}

}
