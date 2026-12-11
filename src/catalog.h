#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "album.h"
#include "artist.h"
#include "playable.h"
#include "playlist.h"
#include "track.h"

namespace music {

// Как сортировать треки
enum class TrackOrder { kTitle, kArtist, kDuration };

// Статистика каталога
struct CatalogStats {
    std::size_t artists = 0;
    std::size_t tracks = 0;
    std::size_t albums = 0;
    std::size_t playlists = 0;
    int total_duration_sec = 0;
};

// Каталог: хранит всё и следит за связями
class Catalog {
public:
    // Создание
    std::shared_ptr<Artist> AddArtist(const std::string& name);
    std::shared_ptr<Track> AddTrack(const std::string& title, int artist_id,
                                    const std::string& genre, int duration_sec);
    std::shared_ptr<Album> AddAlbum(const std::string& title, int artist_id, int year);
    std::shared_ptr<Playlist> AddPlaylist(const std::string& title, const std::string& owner);

    // Связи
    void AddTrackToAlbum(int album_id, int track_id);
    void AddTrackToPlaylist(int playlist_id, int track_id);
    void RemoveTrackFromAlbum(int album_id, int track_id);
    void RemoveTrackFromPlaylist(int playlist_id, int track_id);

    // Удаление
    void RemoveTrack(int track_id);
    void RemoveAlbum(int album_id);
    void RemovePlaylist(int playlist_id);
    void RemoveArtist(int artist_id);

    // Доступ по id
    std::shared_ptr<Artist> GetArtist(int id) const;
    std::shared_ptr<Track> GetTrack(int id) const;
    std::shared_ptr<Album> GetAlbum(int id) const;
    std::shared_ptr<Playlist> GetPlaylist(int id) const;

    // Все объекты
    const std::map<int, std::shared_ptr<Artist>>& artists() const { return artists_; }
    const std::map<int, std::shared_ptr<Track>>& tracks() const { return tracks_; }
    const std::map<int, std::shared_ptr<Album>>& albums() const { return albums_; }
    const std::map<int, std::shared_ptr<Playlist>>& playlists() const { return playlists_; }

    // Запросы
    std::vector<std::shared_ptr<Track>> SortedTracks(TrackOrder order) const;
    std::vector<std::shared_ptr<Track>> TracksByArtist(int artist_id) const;

    std::vector<std::shared_ptr<const Playable>> Search(const std::string& query) const;

    CatalogStats GetStats() const;

    // Создание с готовым id (для загрузки)
    std::shared_ptr<Artist> RestoreArtist(int id, const std::string& name);
    std::shared_ptr<Track> RestoreTrack(int id, const std::string& title, int artist_id,
                                        const std::string& genre, int duration_sec);
    std::shared_ptr<Album> RestoreAlbum(int id, const std::string& title, int artist_id, int year);
    std::shared_ptr<Playlist> RestorePlaylist(int id, const std::string& title,
                                              const std::string& owner);

private:
    // Поля
    std::map<int, std::shared_ptr<Artist>> artists_;
    std::map<int, std::shared_ptr<Track>> tracks_;
    std::map<int, std::shared_ptr<Album>> albums_;
    std::map<int, std::shared_ptr<Playlist>> playlists_;

    // Счётчики id
    int next_artist_id_ = 1;
    int next_track_id_ = 1;
    int next_album_id_ = 1;
    int next_playlist_id_ = 1;
};

}
