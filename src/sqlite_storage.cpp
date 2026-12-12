#include "sqlite_storage.h"

#include <sqlite3.h>

#include <utility>

#include "errors.h"
#include "storage.h"

namespace music {

// Файловое хранилище просто вызывает готовые функции
void FileStorage::Save(const Catalog& catalog) { SaveCatalog(catalog, path_); }
Catalog FileStorage::Load() { return LoadCatalog(path_); }

namespace {

// Таблицы базы
const char kSchema[] =
    "CREATE TABLE IF NOT EXISTS artists("
    "  id INTEGER PRIMARY KEY, name TEXT NOT NULL);"
    "CREATE TABLE IF NOT EXISTS tracks("
    "  id INTEGER PRIMARY KEY, title TEXT NOT NULL,"
    "  artist_id INTEGER NOT NULL REFERENCES artists(id),"
    "  genre TEXT NOT NULL, duration INTEGER NOT NULL);"
    "CREATE TABLE IF NOT EXISTS albums("
    "  id INTEGER PRIMARY KEY, title TEXT NOT NULL,"
    "  artist_id INTEGER NOT NULL REFERENCES artists(id), year INTEGER NOT NULL);"
    "CREATE TABLE IF NOT EXISTS playlists("
    "  id INTEGER PRIMARY KEY, title TEXT NOT NULL, owner TEXT NOT NULL);"
    "CREATE TABLE IF NOT EXISTS album_tracks("
    "  album_id INTEGER NOT NULL REFERENCES albums(id),"
    "  track_id INTEGER NOT NULL REFERENCES tracks(id),"
    "  position INTEGER NOT NULL, PRIMARY KEY(album_id, track_id));"
    "CREATE TABLE IF NOT EXISTS playlist_tracks("
    "  playlist_id INTEGER NOT NULL REFERENCES playlists(id),"
    "  track_id INTEGER NOT NULL REFERENCES tracks(id),"
    "  position INTEGER NOT NULL, PRIMARY KEY(playlist_id, track_id));";

// Открытие и закрытие базы
class Db {
public:
    explicit Db(const std::string& path) {
        if (sqlite3_open(path.c_str(), &handle_) != SQLITE_OK) {
            std::string message = handle_ ? sqlite3_errmsg(handle_) : "out of memory";
            sqlite3_close(handle_);
            throw CatalogError("cannot open database '" + path + "': " + message);
        }
    }
    ~Db() { sqlite3_close(handle_); }
    Db(const Db&) = delete;
    Db& operator=(const Db&) = delete;

    sqlite3* get() const { return handle_; }

    // Выполнить SQL без результата
    void Exec(const char* sql) {
        char* error = nullptr;
        if (sqlite3_exec(handle_, sql, nullptr, nullptr, &error) != SQLITE_OK) {
            std::string message = error ? error : "unknown error";
            sqlite3_free(error);
            throw CatalogError("database error: " + message);
        }
    }

private:
    sqlite3* handle_ = nullptr;
};

// Подготовленный запрос
class Statement {
public:
    Statement(Db& db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db.get(), sql, -1, &stmt_, nullptr) != SQLITE_OK) {
            throw CatalogError(std::string("database error: ") + sqlite3_errmsg(db.get()));
        }
    }
    ~Statement() { sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    // Подстановка параметров (номера с 1)
    void Bind(int index, int value) { sqlite3_bind_int(stmt_, index, value); }
    void Bind(int index, const std::string& value) {
        sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT);
    }

    // Следующая строка результата; false - строки кончились
    bool Next() {
        int rc = sqlite3_step(stmt_);
        if (rc == SQLITE_ROW) return true;
        if (rc == SQLITE_DONE) return false;
        throw CatalogError(std::string("database error: ") + sqlite3_errmsg(db_.get()));
    }

    // Выполнить запрос на запись и подготовить к следующему разу
    void Run() {
        Next();
        sqlite3_reset(stmt_);
        sqlite3_clear_bindings(stmt_);
    }

    // Чтение колонок (номера с 0)
    int Int(int column) const { return sqlite3_column_int(stmt_, column); }
    std::string Text(int column) const {
        const unsigned char* text = sqlite3_column_text(stmt_, column);
        return text ? reinterpret_cast<const char*>(text) : "";
    }

private:
    // Поля
    Db& db_;
    sqlite3_stmt* stmt_ = nullptr;
};

}  // namespace

SqliteStorage::SqliteStorage(std::string path) : path_(std::move(path)) {}

// Сохраняем весь каталог заново в одной транзакции
void SqliteStorage::Save(const Catalog& catalog) {
    Db db(path_);
    db.Exec(kSchema);
    db.Exec("BEGIN");
    try {
        // Чистим старые данные, сначала связи
        db.Exec("DELETE FROM album_tracks; DELETE FROM playlist_tracks;"
                "DELETE FROM tracks; DELETE FROM albums; DELETE FROM playlists;"
                "DELETE FROM artists;");

        // Исполнители
        Statement artist(db, "INSERT INTO artists(id, name) VALUES(?, ?)");
        for (const auto& e : catalog.artists()) {
            artist.Bind(1, e.first);
            artist.Bind(2, e.second->name());
            artist.Run();
        }

        // Треки
        Statement track(db, "INSERT INTO tracks(id, title, artist_id, genre, duration) "
                            "VALUES(?, ?, ?, ?, ?)");
        for (const auto& e : catalog.tracks()) {
            const Track& t = *e.second;
            track.Bind(1, t.id());
            track.Bind(2, t.title());
            track.Bind(3, t.artist().id());
            track.Bind(4, t.genre());
            track.Bind(5, t.duration_sec());
            track.Run();
        }

        // Альбомы и их треки
        Statement album(db, "INSERT INTO albums(id, title, artist_id, year) VALUES(?, ?, ?, ?)");
        Statement album_track(db, "INSERT INTO album_tracks(album_id, track_id, position) "
                                  "VALUES(?, ?, ?)");
        for (const auto& e : catalog.albums()) {
            const Album& a = *e.second;
            album.Bind(1, a.id());
            album.Bind(2, a.title());
            album.Bind(3, a.artist().id());
            album.Bind(4, a.year());
            album.Run();
            int position = 0;
            for (const auto& t : a.tracks()) {
                album_track.Bind(1, a.id());
                album_track.Bind(2, t->id());
                album_track.Bind(3, position++);
                album_track.Run();
            }
        }

        // Плейлисты и их треки
        Statement playlist(db, "INSERT INTO playlists(id, title, owner) VALUES(?, ?, ?)");
        Statement playlist_track(db, "INSERT INTO playlist_tracks(playlist_id, track_id, position) "
                                     "VALUES(?, ?, ?)");
        for (const auto& e : catalog.playlists()) {
            const Playlist& p = *e.second;
            playlist.Bind(1, p.id());
            playlist.Bind(2, p.title());
            playlist.Bind(3, p.owner());
            playlist.Run();
            int position = 0;
            for (const auto& t : p.tracks()) {
                playlist_track.Bind(1, p.id());
                playlist_track.Bind(2, t->id());
                playlist_track.Bind(3, position++);
                playlist_track.Run();
            }
        }
        db.Exec("COMMIT");
    } catch (...) {
        // При ошибке откатываем всё
        db.Exec("ROLLBACK");
        throw;
    }
}

// Загружаем каталог: сначала объекты, потом связи
Catalog SqliteStorage::Load() {
    Db db(path_);
    db.Exec(kSchema);
    Catalog catalog;

    Statement artists(db, "SELECT id, name FROM artists ORDER BY id");
    while (artists.Next()) {
        catalog.RestoreArtist(artists.Int(0), artists.Text(1));
    }

    Statement tracks(db, "SELECT id, title, artist_id, genre, duration FROM tracks ORDER BY id");
    while (tracks.Next()) {
        catalog.RestoreTrack(tracks.Int(0), tracks.Text(1), tracks.Int(2), tracks.Text(3),
                             tracks.Int(4));
    }

    Statement albums(db, "SELECT id, title, artist_id, year FROM albums ORDER BY id");
    while (albums.Next()) {
        catalog.RestoreAlbum(albums.Int(0), albums.Text(1), albums.Int(2), albums.Int(3));
    }

    Statement playlists(db, "SELECT id, title, owner FROM playlists ORDER BY id");
    while (playlists.Next()) {
        catalog.RestorePlaylist(playlists.Int(0), playlists.Text(1), playlists.Text(2));
    }

    Statement album_tracks(db, "SELECT album_id, track_id FROM album_tracks "
                               "ORDER BY album_id, position");
    while (album_tracks.Next()) {
        catalog.AddTrackToAlbum(album_tracks.Int(0), album_tracks.Int(1));
    }

    Statement playlist_tracks(db, "SELECT playlist_id, track_id FROM playlist_tracks "
                                  "ORDER BY playlist_id, position");
    while (playlist_tracks.Next()) {
        catalog.AddTrackToPlaylist(playlist_tracks.Int(0), playlist_tracks.Int(1));
    }
    return catalog;
}

}  // namespace music
