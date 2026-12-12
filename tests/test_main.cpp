#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "catalog.h"
#include "demo.h"
#include "errors.h"
#include "sqlite_storage.h"
#include "storage.h"
#include "util.h"

using namespace music;

namespace {

// Мини-фреймворк для тестов
struct TestCase {
    std::string name;
    std::function<void()> body;
};

std::vector<TestCase>& Registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) {
        Registry().push_back({name, std::move(body)});
    }
};

int g_failures_in_test = 0;

}

// Макросы: объявить тест и проверить условие
#define TEST(name)                                  \
    static void name();                             \
    static Registrar registrar_##name(#name, name); \
    static void name()

#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            ++g_failures_in_test;                                                     \
            std::cout << "    CHECK failed: " #cond " (line " << __LINE__ << ")\n";   \
        }                                                                             \
    } while (0)

#define CHECK_THROWS(expr)                                                              \
    do {                                                                                \
        bool thrown = false;                                                            \
        try {                                                                           \
            expr;                                                                       \
        } catch (const CatalogError&) {                                                 \
            thrown = true;                                                              \
        }                                                                               \
        if (!thrown) {                                                                  \
            ++g_failures_in_test;                                                       \
            std::cout << "    CHECK_THROWS failed: " #expr " (line " << __LINE__ << ")\n"; \
        }                                                                               \
    } while (0)

// Тесты утилит
TEST(Util_FormatDuration) {
    CHECK(util::FormatDuration(0) == "0:00");
    CHECK(util::FormatDuration(65) == "1:05");
    CHECK(util::FormatDuration(3725) == "1:02:05");
    CHECK(util::FormatDuration(-5) == "0:00");
}

TEST(Util_TrimAndCase) {
    CHECK(util::Trim("  a b \n") == "a b");
    CHECK(util::Trim("   ") == "");
    CHECK(util::ToLower("AbC") == "abc");
    CHECK(util::ContainsIgnoreCase("Bohemian Rhapsody", "RHAP"));
    CHECK(!util::ContainsIgnoreCase("Queen", "king"));
    CHECK(util::ContainsIgnoreCase("anything", ""));
}

TEST(Util_TryParseInt) {
    int v = 0;
    CHECK(util::TryParseInt(" 42 ", v) && v == 42);
    CHECK(!util::TryParseInt("12abc", v));
    CHECK(!util::TryParseInt("", v));
    CHECK(!util::TryParseInt("99999999999999", v));
}

TEST(Util_EscapeRoundTrip) {
    std::string nasty = "a|b\\c\nd";
    CHECK(util::Unescape(util::Escape(nasty)) == nasty);
    std::vector<std::string> parts = util::Split(util::Escape("x|y") + "|z", '|');
    CHECK(parts.size() == 2);
    CHECK(util::Unescape(parts[0]) == "x|y");
    CHECK(util::Split("", '|').size() == 1);
}

// Тесты классов
TEST(Artist_RejectsEmptyName) {
    CHECK_THROWS(Artist(1, "   "));
}

TEST(Track_Validation) {
    auto artist = std::make_shared<Artist>(1, "Queen");
    CHECK_THROWS(Track(1, "", artist, "rock", 100));
    CHECK_THROWS(Track(1, "Song", nullptr, "rock", 100));
    CHECK_THROWS(Track(1, "Song", artist, "rock", 0));
    Track ok(1, "Song", artist, "", 100);
    CHECK(ok.genre() == "unknown");
    CHECK(ok.TrackCount() == 1);
}

TEST(Album_RejectsForeignTrackAndDuplicates) {
    Catalog c;
    int a = c.AddArtist("A")->id();
    int b = c.AddArtist("B")->id();
    int album = c.AddAlbum("Alb", a, 2000)->id();
    int mine = c.AddTrack("mine", a, "x", 100)->id();
    int foreign = c.AddTrack("foreign", b, "x", 100)->id();
    c.AddTrackToAlbum(album, mine);
    CHECK_THROWS(c.AddTrackToAlbum(album, foreign));
    CHECK_THROWS(c.AddTrackToAlbum(album, mine));
    CHECK(c.GetAlbum(album)->TrackCount() == 1);
}

TEST(Album_YearRange) {
    auto artist = std::make_shared<Artist>(1, "A");
    CHECK_THROWS(Album(1, "t", artist, 1899));
    CHECK_THROWS(Album(1, "t", artist, 2101));
}

TEST(Polymorphism_TotalDuration) {
    Catalog c;
    FillDemoData(c);
    std::shared_ptr<const Playable> track = c.GetTrack(1);
    std::shared_ptr<const Playable> album = c.GetAlbum(2);
    std::shared_ptr<const Playable> playlist = c.GetPlaylist(1);
    CHECK(track->TotalDurationSec() == 355);
    CHECK(album->TotalDurationSec() == 320 + 224);
    CHECK(playlist->TotalDurationSec() == 320 + 209 + 330);
    CHECK(track->Kind() == "Track" && album->Kind() == "Album" && playlist->Kind() == "Playlist");
}

TEST(Playlist_AddRemove) {
    Catalog c;
    int a = c.AddArtist("A")->id();
    int t = c.AddTrack("t", a, "g", 10)->id();
    int p = c.AddPlaylist("pl", "me")->id();
    c.AddTrackToPlaylist(p, t);
    CHECK_THROWS(c.AddTrackToPlaylist(p, t));
    c.RemoveTrackFromPlaylist(p, t);
    CHECK_THROWS(c.RemoveTrackFromPlaylist(p, t));
    CHECK_THROWS(Playlist(1, "x", ""));
}

// Тесты каталога
TEST(Catalog_DuplicateArtistIgnoringCase) {
    Catalog c;
    c.AddArtist("Queen");
    CHECK_THROWS(c.AddArtist(" queen "));
    CHECK(c.artists().size() == 1);
}

TEST(Catalog_UnknownIds) {
    Catalog c;
    CHECK_THROWS(c.GetTrack(1));
    CHECK_THROWS(c.AddTrack("t", 99, "g", 10));
    CHECK_THROWS(c.RemoveAlbum(5));
}

TEST(Catalog_RemoveTrackCleansAlbumsAndPlaylists) {
    Catalog c;
    FillDemoData(c);
    c.RemoveTrack(3);
    CHECK(!c.GetAlbum(2)->Contains(3));
    CHECK(!c.GetPlaylist(1)->Contains(3));
    CHECK(c.tracks().count(3) == 0);
}

TEST(Catalog_RemoveArtistRules) {
    Catalog c;
    int a = c.AddArtist("A")->id();
    int t = c.AddTrack("t", a, "g", 10)->id();
    CHECK_THROWS(c.RemoveArtist(a));
    c.RemoveTrack(t);
    c.RemoveArtist(a);
    CHECK(c.artists().empty());
}

TEST(Catalog_RemoveAlbumKeepsTracks) {
    Catalog c;
    FillDemoData(c);
    std::size_t before = c.tracks().size();
    c.RemoveAlbum(1);
    CHECK(c.tracks().size() == before);
}

TEST(Catalog_SortedTracks) {
    Catalog c;
    FillDemoData(c);
    auto by_duration = c.SortedTracks(TrackOrder::kDuration);
    CHECK(by_duration.front()->duration_sec() == 209);
    CHECK(by_duration.back()->duration_sec() == 355);
    auto by_title = c.SortedTracks(TrackOrder::kTitle);
    CHECK(by_title.front()->title() == "Air on the G String");
    auto by_artist = c.SortedTracks(TrackOrder::kArtist);
    CHECK(by_artist.front()->artist().name() == "Daft Punk");
}

TEST(Catalog_SearchIsPolymorphic) {
    Catalog c;
    FillDemoData(c);
    auto found = c.Search("QUEEN");
    CHECK(found.size() == 3);
    bool has_playlist = false;
    for (const auto& item : c.Search("me")) {
        if (item->Kind() == "Playlist") has_playlist = true;
    }
    CHECK(has_playlist);
    CHECK(c.Search("zzz-nothing").empty());
}

TEST(Catalog_Stats) {
    Catalog c;
    FillDemoData(c);
    CatalogStats s = c.GetStats();
    CHECK(s.artists == 3 && s.tracks == 5 && s.albums == 2 && s.playlists == 1);
    CHECK(s.total_duration_sec == 355 + 209 + 320 + 224 + 330);
}

TEST(Catalog_RestoreRejectsUsedId) {
    Catalog c;
    c.RestoreArtist(5, "A");
    CHECK_THROWS(c.RestoreArtist(5, "B"));
    CHECK(c.AddArtist("C")->id() == 6);
}

// Тесты сохранения и загрузки
TEST(Storage_RoundTrip) {
    Catalog c;
    FillDemoData(c);
    int a = c.AddArtist("We|ird \\ Name")->id();
    c.AddTrack("Line\nBreak", a, "g|enre", 61);
    const std::string path = "test_roundtrip.txt";
    SaveCatalog(c, path);
    Catalog loaded = LoadCatalog(path);
    std::remove(path.c_str());

    CHECK(loaded.GetStats().tracks == c.GetStats().tracks);
    CHECK(loaded.GetArtist(a)->name() == "We|ird \\ Name");
    CHECK(loaded.GetTrack(6)->title() == "Line\nBreak");
    CHECK(loaded.GetTrack(6)->genre() == "g|enre");
    CHECK(loaded.GetPlaylist(1)->tracks().at(0)->id() == 3);
    CHECK(loaded.GetPlaylist(1)->tracks().at(1)->id() == 2);
    CHECK(loaded.GetAlbum(2)->TotalDurationSec() == 544);
    CHECK(loaded.AddTrack("new", a, "g", 5)->id() == 7);
}

TEST(Storage_MissingAndCorruptFiles) {
    CHECK_THROWS(LoadCatalog("definitely_no_such_file.txt"));

    const std::string path = "test_corrupt.txt";
    {
        FILE* f = std::fopen(path.c_str(), "w");
        std::fputs("MUSICCATALOG 1\nA|1|Queen\nT|1|Song|99|rock|100\n", f);
        std::fclose(f);
    }
    std::string message;
    try {
        LoadCatalog(path);
    } catch (const CatalogError& e) {
        message = e.what();
    }
    std::remove(path.c_str());
    CHECK(message.find("line 3") != std::string::npos);

    {
        FILE* f = std::fopen(path.c_str(), "w");
        std::fputs("not a catalog\n", f);
        std::fclose(f);
    }
    CHECK_THROWS(LoadCatalog(path));
    std::remove(path.c_str());
}

// Тесты базы данных
TEST(Sqlite_RoundTrip) {
    Catalog c;
    FillDemoData(c);
    int a = c.AddArtist("Кино")->id();
    c.AddTrack("Группа крови", a, "рок", 287);
    const std::string path = "test_catalog.db";
    std::remove(path.c_str());
    SqliteStorage storage(path);
    storage.Save(c);
    Catalog loaded = storage.Load();
    std::remove(path.c_str());

    CHECK(loaded.GetStats().tracks == c.GetStats().tracks);
    CHECK(loaded.GetArtist(a)->name() == "Кино");
    CHECK(loaded.GetPlaylist(1)->tracks().at(0)->id() == 3);
    CHECK(loaded.GetAlbum(2)->TotalDurationSec() == 544);
    CHECK(loaded.AddTrack("new", a, "g", 5)->id() == 7);
}

TEST(Sqlite_SaveTwiceReplacesData) {
    const std::string path = "test_catalog2.db";
    std::remove(path.c_str());
    SqliteStorage storage(path);
    Catalog c;
    FillDemoData(c);
    storage.Save(c);
    c.RemoveTrack(1);
    storage.Save(c);
    Catalog loaded = storage.Load();
    std::remove(path.c_str());
    CHECK(loaded.tracks().size() == 4);
    CHECK(loaded.GetAlbum(1)->TrackCount() == 0);
}

TEST(Storage_WorksThroughInterface) {
    // Один и тот же код работает с любым хранилищем
    FileStorage file("test_iface.txt");
    SqliteStorage db("test_iface.db");
    for (IStorage* storage : {static_cast<IStorage*>(&file), static_cast<IStorage*>(&db)}) {
        Catalog c;
        FillDemoData(c);
        storage->Save(c);
        CHECK(storage->Load().GetStats().albums == 2);
    }
    std::remove("test_iface.txt");
    std::remove("test_iface.db");
}

// Запуск всех тестов
int main() {
    int failed = 0;
    for (const TestCase& test : Registry()) {
        g_failures_in_test = 0;
        try {
            test.body();
        } catch (const std::exception& e) {
            ++g_failures_in_test;
            std::cout << "    unexpected exception: " << e.what() << '\n';
        }
        std::cout << (g_failures_in_test == 0 ? "[ OK ] " : "[FAIL] ") << test.name << '\n';
        if (g_failures_in_test != 0) {
            ++failed;
        }
    }
    std::cout << (Registry().size() - static_cast<std::size_t>(failed)) << "/" << Registry().size()
              << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
