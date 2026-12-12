#include "demo.h"

namespace music {

// Тестовые данные для примера
void FillDemoData(Catalog& catalog) {
    int queen = catalog.AddArtist("Queen")->id();
    int daft = catalog.AddArtist("Daft Punk")->id();
    int bach = catalog.AddArtist("J. S. Bach")->id();

    int t1 = catalog.AddTrack("Bohemian Rhapsody", queen, "rock", 355)->id();
    int t2 = catalog.AddTrack("Don't Stop Me Now", queen, "rock", 209)->id();
    int t3 = catalog.AddTrack("One More Time", daft, "electronic", 320)->id();
    int t4 = catalog.AddTrack("Harder Better Faster Stronger", daft, "electronic", 224)->id();
    int t5 = catalog.AddTrack("Air on the G String", bach, "classical", 330)->id();

    int album = catalog.AddAlbum("A Night at the Opera", queen, 1975)->id();
    catalog.AddTrackToAlbum(album, t1);

    int album2 = catalog.AddAlbum("Discovery", daft, 2001)->id();
    catalog.AddTrackToAlbum(album2, t3);
    catalog.AddTrackToAlbum(album2, t4);

    int playlist = catalog.AddPlaylist("Morning mix", "me")->id();
    catalog.AddTrackToPlaylist(playlist, t3);
    catalog.AddTrackToPlaylist(playlist, t2);
    catalog.AddTrackToPlaylist(playlist, t5);
}

}
