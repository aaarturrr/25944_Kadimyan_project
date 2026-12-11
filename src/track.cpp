#include "track.h"

#include <utility>

#include "errors.h"
#include "util.h"

namespace music {

// Создаём трек и проверяем данные
Track::Track(int id, std::string title, std::shared_ptr<const Artist> artist, std::string genre,
             int duration_sec)
    : Playable(id, std::move(title)),
      artist_(std::move(artist)),
      genre_(util::Trim(genre)),
      duration_sec_(duration_sec) {
    if (!artist_) {
        throw CatalogError("track must have an artist");
    }
    if (duration_sec_ <= 0) {
        throw CatalogError("track duration must be positive");
    }
    if (genre_.empty()) {
        genre_ = "unknown";
    }
}

// Строка для вывода
std::string Track::Describe() const {
    return title() + " - " + artist_->name() + " [" + util::FormatDuration(duration_sec_) + "] (" +
           genre_ + ")";
}

// Ищем по названию, исполнителю и жанру
bool Track::Matches(const std::string& query) const {
    return Playable::Matches(query) || util::ContainsIgnoreCase(artist_->name(), query) ||
           util::ContainsIgnoreCase(genre_, query);
}

}
