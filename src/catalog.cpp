#include "catalog.h"

#include <algorithm>

#include "errors.h"
#include "util.h"

namespace music {

namespace {

// Найти по id или бросить ошибку
template <typename Map>
typename Map::mapped_type FindOrThrow(const Map& map, int id, const char* what) {
    auto it = map.find(id);
    if (it == map.end()) {
        throw CatalogError(std::string(what) + " with id " + std::to_string(id) + " not found");
    }
    return it->second;
}

// Проверка, что id свободен
void CheckFreeId(bool taken, int id, const char* what) {
    if (id <= 0) {
        throw CatalogError(std::string(what) + " id must be positive");
    }
    if (taken) {
        throw CatalogError(std::string(what) + " id " + std::to_string(id) + " is already used");
    }
}

}

// Добавляем исполнителя, имена не повторяются
std::shared_ptr<Artist> Catalog::AddArtist(const std::string& name) {
    for (const auto& entry : artists_) {
        if (util::ToLower(entry.second->name()) == util::ToLower(util::Trim(name))) {
            throw CatalogError("artist '" + entry.second->name() + "' already exists");
        }
    }
    return RestoreArtist(next_artist_id_, name);
}

// Остальные Add* - через Restore* со следующим id
std::shared_ptr<Track> Catalog::AddTrack(const std::string& title, int artist_id,
                                         const std::string& genre, int duration_sec) {
    return RestoreTrack(next_track_id_, title, artist_id, genre, duration_sec);
}

std::shared_ptr<Album> Catalog::AddAlbum(const std::string& title, int artist_id, int year) {
    return RestoreAlbum(next_album_id_, title, artist_id, year);
}

std::shared_ptr<Playlist> Catalog::AddPlaylist(const std::string& title,
                                               const std::string& owner) {
    return RestorePlaylist(next_playlist_id_, title, owner);
}

// Restore*: проверили, создали, сохранили
std::shared_ptr<Artist> Catalog::RestoreArtist(int id, const std::string& name) {
    CheckFreeId(artists_.count(id) > 0, id, "artist");
    auto artist = std::make_shared<Artist>(id, name);
    artists_[id] = artist;
    next_artist_id_ = std::max(next_artist_id_, id + 1);
    return artist;
}

std::shared_ptr<Track> Catalog::RestoreTrack(int id, const std::string& title, int artist_id,
                                             const std::string& genre, int duration_sec) {
    CheckFreeId(tracks_.count(id) > 0, id, "track");
    std::shared_ptr<Artist> artist = GetArtist(artist_id);
    auto track = std::make_shared<Track>(id, title, artist, genre, duration_sec);
    tracks_[id] = track;
    next_track_id_ = std::max(next_track_id_, id + 1);
    return track;
}

std::shared_ptr<Album> Catalog::RestoreAlbum(int id, const std::string& title, int artist_id,
                                             int year) {
    CheckFreeId(albums_.count(id) > 0, id, "album");
    std::shared_ptr<Artist> artist = GetArtist(artist_id);
    auto album = std::make_shared<Album>(id, title, artist, year);
    albums_[id] = album;
    next_album_id_ = std::max(next_album_id_, id + 1);
    return album;
}

std::shared_ptr<Playlist> Catalog::RestorePlaylist(int id, const std::string& title,
                                                   const std::string& owner) {
    CheckFreeId(playlists_.count(id) > 0, id, "playlist");
    auto playlist = std::make_shared<Playlist>(id, title, owner);
    playlists_[id] = playlist;
    next_playlist_id_ = std::max(next_playlist_id_, id + 1);
    return playlist;
}

// Связи трека с альбомом и плейлистом
void Catalog::AddTrackToAlbum(int album_id, int track_id) {
    GetAlbum(album_id)->AddTrack(GetTrack(track_id));
}

void Catalog::AddTrackToPlaylist(int playlist_id, int track_id) {
    GetPlaylist(playlist_id)->AddTrack(GetTrack(track_id));
}

void Catalog::RemoveTrackFromAlbum(int album_id, int track_id) {
    if (!GetAlbum(album_id)->RemoveTrack(track_id)) {
        throw CatalogError("track " + std::to_string(track_id) + " is not in album " +
                           std::to_string(album_id));
    }
}

void Catalog::RemoveTrackFromPlaylist(int playlist_id, int track_id) {
    if (!GetPlaylist(playlist_id)->RemoveTrack(track_id)) {
        throw CatalogError("track " + std::to_string(track_id) + " is not in playlist " +
                           std::to_string(playlist_id));
    }
}

// Удаляем трек отовсюду
void Catalog::RemoveTrack(int track_id) {
    GetTrack(track_id);
    for (auto& entry : albums_) {
        entry.second->RemoveTrack(track_id);
    }
    for (auto& entry : playlists_) {
        entry.second->RemoveTrack(track_id);
    }
    tracks_.erase(track_id);
}

// Удаляем альбом, треки остаются
void Catalog::RemoveAlbum(int album_id) {
    GetAlbum(album_id);
    albums_.erase(album_id);
}

void Catalog::RemovePlaylist(int playlist_id) {
    GetPlaylist(playlist_id);
    playlists_.erase(playlist_id);
}

// Удалить исполнителя можно только без треков и альбомов
void Catalog::RemoveArtist(int artist_id) {
    GetArtist(artist_id);
    if (!TracksByArtist(artist_id).empty()) {
        throw CatalogError("artist " + std::to_string(artist_id) + " still has tracks");
    }
    for (const auto& entry : albums_) {
        if (entry.second->artist().id() == artist_id) {
            throw CatalogError("artist " + std::to_string(artist_id) + " still has albums");
        }
    }
    artists_.erase(artist_id);
}

// Доступ по id
std::shared_ptr<Artist> Catalog::GetArtist(int id) const { return FindOrThrow(artists_, id, "artist"); }
std::shared_ptr<Track> Catalog::GetTrack(int id) const { return FindOrThrow(tracks_, id, "track"); }
std::shared_ptr<Album> Catalog::GetAlbum(int id) const { return FindOrThrow(albums_, id, "album"); }
std::shared_ptr<Playlist> Catalog::GetPlaylist(int id) const {
    return FindOrThrow(playlists_, id, "playlist");
}

// Сортировка треков
std::vector<std::shared_ptr<Track>> Catalog::SortedTracks(TrackOrder order) const {
    std::vector<std::shared_ptr<Track>> result;
    for (const auto& entry : tracks_) {
        result.push_back(entry.second);
    }
    std::stable_sort(result.begin(), result.end(),
                     [order](const std::shared_ptr<Track>& a, const std::shared_ptr<Track>& b) {
                         switch (order) {
                             case TrackOrder::kTitle:
                                 return util::ToLower(a->title()) < util::ToLower(b->title());
                             case TrackOrder::kArtist:
                                 return util::ToLower(a->artist().name()) <
                                        util::ToLower(b->artist().name());
                             case TrackOrder::kDuration:
                                 return a->duration_sec() < b->duration_sec();
                         }
                         return false;
                     });
    return result;
}

// Треки одного исполнителя
std::vector<std::shared_ptr<Track>> Catalog::TracksByArtist(int artist_id) const {
    std::vector<std::shared_ptr<Track>> result;
    for (const auto& entry : tracks_) {
        if (entry.second->artist().id() == artist_id) {
            result.push_back(entry.second);
        }
    }
    return result;
}

// Поиск по трекам, альбомам и плейлистам
std::vector<std::shared_ptr<const Playable>> Catalog::Search(const std::string& query) const {
    std::vector<std::shared_ptr<const Playable>> result;
    for (const auto& entry : tracks_) {
        if (entry.second->Matches(query)) result.push_back(entry.second);
    }
    for (const auto& entry : albums_) {
        if (entry.second->Matches(query)) result.push_back(entry.second);
    }
    for (const auto& entry : playlists_) {
        if (entry.second->Matches(query)) result.push_back(entry.second);
    }
    return result;
}

// Считаем статистику
CatalogStats Catalog::GetStats() const {
    CatalogStats stats;
    stats.artists = artists_.size();
    stats.tracks = tracks_.size();
    stats.albums = albums_.size();
    stats.playlists = playlists_.size();
    for (const auto& entry : tracks_) {
        stats.total_duration_sec += entry.second->duration_sec();
    }
    return stats;
}

}
