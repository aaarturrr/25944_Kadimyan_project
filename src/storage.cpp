#include "storage.h"

#include <filesystem>
#include <fstream>
#include <vector>

#include "errors.h"
#include "util.h"

namespace music {

namespace {

// Первая строка файла
const char kHeader[] = "MUSICCATALOG 1";

// Достаём поля из строки
int IntField(const std::vector<std::string>& f, std::size_t index) {
    int value = 0;
    if (!util::TryParseInt(f.at(index), value)) {
        throw CatalogError("'" + f.at(index) + "' is not a number");
    }
    return value;
}

std::string TextField(const std::vector<std::string>& f, std::size_t index) {
    return util::Unescape(f.at(index));
}

void ExpectFields(const std::vector<std::string>& f, std::size_t count) {
    if (f.size() != count) {
        throw CatalogError("expected " + std::to_string(count) + " fields, got " +
                           std::to_string(f.size()));
    }
}

// Разбираем одну строку файла
void ApplyLine(Catalog& catalog, const std::string& line) {
    std::vector<std::string> f = util::Split(line, '|');
    const std::string& kind = f[0];
    if (kind == "A") {
        ExpectFields(f, 3);
        catalog.RestoreArtist(IntField(f, 1), TextField(f, 2));
    } else if (kind == "T") {
        ExpectFields(f, 6);
        catalog.RestoreTrack(IntField(f, 1), TextField(f, 2), IntField(f, 3), TextField(f, 4),
                             IntField(f, 5));
    } else if (kind == "B") {
        ExpectFields(f, 5);
        catalog.RestoreAlbum(IntField(f, 1), TextField(f, 2), IntField(f, 3), IntField(f, 4));
    } else if (kind == "P") {
        ExpectFields(f, 4);
        catalog.RestorePlaylist(IntField(f, 1), TextField(f, 2), TextField(f, 3));
    } else if (kind == "AT") {
        ExpectFields(f, 3);
        catalog.AddTrackToAlbum(IntField(f, 1), IntField(f, 2));
    } else if (kind == "PT") {
        ExpectFields(f, 3);
        catalog.AddTrackToPlaylist(IntField(f, 1), IntField(f, 2));
    } else {
        throw CatalogError("unknown record type '" + kind + "'");
    }
}

}

// Пишем во временный файл, потом подменяем
void SaveCatalog(const Catalog& catalog, const std::string& path) {
    const std::string temp_path = path + ".tmp";
    {
        std::ofstream out(temp_path, std::ios::trunc);
        if (!out) {
            throw CatalogError("cannot open '" + temp_path + "' for writing");
        }
        out << kHeader << '\n';
        for (const auto& e : catalog.artists()) {
            out << "A|" << e.first << '|' << util::Escape(e.second->name()) << '\n';
        }
        for (const auto& e : catalog.tracks()) {
            const Track& t = *e.second;
            out << "T|" << t.id() << '|' << util::Escape(t.title()) << '|' << t.artist().id() << '|'
                << util::Escape(t.genre()) << '|' << t.duration_sec() << '\n';
        }
        for (const auto& e : catalog.albums()) {
            const Album& a = *e.second;
            out << "B|" << a.id() << '|' << util::Escape(a.title()) << '|' << a.artist().id() << '|'
                << a.year() << '\n';
        }
        for (const auto& e : catalog.playlists()) {
            const Playlist& p = *e.second;
            out << "P|" << p.id() << '|' << util::Escape(p.title()) << '|'
                << util::Escape(p.owner()) << '\n';
        }
        for (const auto& e : catalog.albums()) {
            for (const auto& track : e.second->tracks()) {
                out << "AT|" << e.first << '|' << track->id() << '\n';
            }
        }
        for (const auto& e : catalog.playlists()) {
            for (const auto& track : e.second->tracks()) {
                out << "PT|" << e.first << '|' << track->id() << '\n';
            }
        }
        out.flush();
        if (!out) {
            throw CatalogError("write error on '" + temp_path + "'");
        }
    }

    std::error_code ec;
    std::filesystem::rename(temp_path, path, ec);
    if (ec) {
        throw CatalogError("cannot replace '" + path + "': " + ec.message());
    }
}

// Читаем файл построчно
Catalog LoadCatalog(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw CatalogError("cannot open '" + path + "' for reading");
    }
    std::string line;
    if (!std::getline(in, line) || util::Trim(line) != kHeader) {
        throw CatalogError("'" + path + "' is not a music catalog file (bad header)");
    }

    Catalog catalog;
    int line_number = 1;
    while (std::getline(in, line)) {
        ++line_number;
        if (util::Trim(line).empty()) {
            continue;
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        try {
            ApplyLine(catalog, line);
        } catch (const CatalogError& e) {
            throw CatalogError("line " + std::to_string(line_number) + ": " + e.what());
        }
    }
    return catalog;
}

}
