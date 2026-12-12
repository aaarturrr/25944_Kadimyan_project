#include <iostream>
#include <string>

#include "catalog.h"
#include "demo.h"
#include "errors.h"
#include "storage.h"
#include "util.h"

using namespace music;

namespace {

// Файл для сохранения
const char kDefaultFile[] = "catalog.txt";

// Ввод с клавиатуры
std::string Ask(const std::string& prompt) {
    std::cout << prompt << ": ";
    std::string line;
    std::getline(std::cin, line);
    return util::Trim(line);
}

int AskInt(const std::string& prompt) {
    int value = 0;
    if (!util::TryParseInt(Ask(prompt), value)) {
        throw CatalogError("a number is expected");
    }
    return value;
}

// Вывод списка треков
void PrintTracks(const std::vector<std::shared_ptr<Track>>& tracks) {
    if (tracks.empty()) {
        std::cout << "(no tracks)\n";
    }
    for (const auto& t : tracks) {
        std::cout << "  #" << t->id() << " " << t->Describe() << '\n';
    }
}

// Меню
void PrintMenu() {
    std::cout << "\n=== Music catalog ===\n"
                 " 1 list tracks        2 list albums      3 list playlists   4 list artists\n"
                 " 5 add artist         6 add track        7 add album        8 add playlist\n"
                 " 9 track -> album    10 track -> playlist\n"
                 "11 search            12 stats           13 show album/playlist content\n"
                 "14 remove track      15 remove album    16 remove playlist 17 remove artist\n"
                 "18 save              19 load            20 demo data        0 exit\n";
}

// Список треков с сортировкой
void ListTracks(const Catalog& c) {
    std::string order = Ask("sort by (t)itle, (a)rtist, (d)uration [t]");
    TrackOrder o = TrackOrder::kTitle;
    if (order == "a") o = TrackOrder::kArtist;
    if (order == "d") o = TrackOrder::kDuration;
    PrintTracks(c.SortedTracks(o));
}

// Содержимое альбома или плейлиста
void ShowContent(const Catalog& c) {
    std::string kind = Ask("(a)lbum or (p)laylist");
    if (kind == "a") {
        auto album = c.GetAlbum(AskInt("album id"));
        std::cout << album->Describe() << '\n';
        PrintTracks(album->tracks());
    } else if (kind == "p") {
        auto playlist = c.GetPlaylist(AskInt("playlist id"));
        std::cout << playlist->Describe() << '\n';
        PrintTracks(playlist->tracks());
    } else {
        throw CatalogError("choose 'a' or 'p'");
    }
}

// Обработка выбранного пункта меню
bool Handle(Catalog& c, int choice) {
    switch (choice) {
        case 0: return false;
        case 1: ListTracks(c); break;
        case 2:
            for (const auto& e : c.albums()) std::cout << "  #" << e.first << " " << e.second->Describe() << '\n';
            break;
        case 3:
            for (const auto& e : c.playlists()) std::cout << "  #" << e.first << " " << e.second->Describe() << '\n';
            break;
        case 4:
            for (const auto& e : c.artists()) std::cout << "  #" << e.first << " " << e.second->name() << '\n';
            break;
        case 5: {
            int id = c.AddArtist(Ask("name"))->id();
            std::cout << "added artist #" << id << '\n';
            break;
        }
        case 6: {
            std::string title = Ask("title");
            int artist = AskInt("artist id");
            std::string genre = Ask("genre");
            int sec = AskInt("duration in seconds");
            int id = c.AddTrack(title, artist, genre, sec)->id();
            std::cout << "added track #" << id << '\n';
            break;
        }
        case 7: {
            std::string title = Ask("title");
            int artist = AskInt("artist id");
            int year = AskInt("year");
            int id = c.AddAlbum(title, artist, year)->id();
            std::cout << "added album #" << id << '\n';
            break;
        }
        case 8: {
            std::string title = Ask("title");
            std::string owner = Ask("owner");
            int id = c.AddPlaylist(title, owner)->id();
            std::cout << "added playlist #" << id << '\n';
            break;
        }
        case 9: {
            int album = AskInt("album id");
            c.AddTrackToAlbum(album, AskInt("track id"));
            std::cout << "ok\n";
            break;
        }
        case 10: {
            int playlist = AskInt("playlist id");
            c.AddTrackToPlaylist(playlist, AskInt("track id"));
            std::cout << "ok\n";
            break;
        }
        case 11:
            for (const auto& item : c.Search(Ask("query"))) {
                std::cout << "  [" << item->Kind() << " #" << item->id() << "] " << item->Describe() << '\n';
            }
            break;
        case 12: {
            CatalogStats s = c.GetStats();
            std::cout << s.artists << " artists, " << s.tracks << " tracks, " << s.albums
                      << " albums, " << s.playlists << " playlists, total "
                      << util::FormatDuration(s.total_duration_sec) << '\n';
            break;
        }
        case 13: ShowContent(c); break;
        case 14: c.RemoveTrack(AskInt("track id")); std::cout << "removed\n"; break;
        case 15: c.RemoveAlbum(AskInt("album id")); std::cout << "removed\n"; break;
        case 16: c.RemovePlaylist(AskInt("playlist id")); std::cout << "removed\n"; break;
        case 17: c.RemoveArtist(AskInt("artist id")); std::cout << "removed\n"; break;
        case 18: SaveCatalog(c, kDefaultFile); std::cout << "saved to " << kDefaultFile << '\n'; break;
        case 19:
            c = LoadCatalog(kDefaultFile);
            std::cout << "loaded from " << kDefaultFile << '\n';
            break;
        case 20: FillDemoData(c); std::cout << "demo data added\n"; break;
        default: std::cout << "unknown command\n"; break;
    }
    return true;
}

}

// Главный цикл программы
int main() {
    Catalog catalog;
    bool running = true;
    while (running) {
        PrintMenu();
        std::string line = Ask("> ");
        if (!std::cin) {
            break;
        }
        int choice = 0;
        if (!util::TryParseInt(line, choice)) {
            std::cout << "enter a number from the menu\n";
            continue;
        }
        try {
            running = Handle(catalog, choice);
        } catch (const CatalogError& e) {
            std::cout << "Error: " << e.what() << '\n';
        }
    }
    return 0;
}
