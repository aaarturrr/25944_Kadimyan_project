#pragma once

#include <QMainWindow>

#include <functional>
#include <memory>
#include <vector>

#include "catalog.h"
#include "storage_interface.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QTableWidget;

namespace music {

// Главное окно программы
class MainWindow : public QMainWindow {
public:
    MainWindow(Catalog& catalog, IStorage& storage);

private:
    // Вкладки
    QWidget* CreateTracksTab();
    QWidget* CreateAlbumsTab();
    QWidget* CreatePlaylistsTab();
    QWidget* CreateArtistsTab();
    QWidget* CreateSearchTab();

    // Обновление содержимого окна
    void Refresh();
    void ShowAlbum();
    void ShowPlaylist();
    void RunSearch();

    // Выполнить изменение, сохранить в базу и обновить окно
    void Apply(const std::function<void()>& action);

    // Поля
    Catalog& catalog_;
    IStorage& storage_;
    QLabel* stats_ = nullptr;

    // Треки
    QLineEdit* track_title_ = nullptr;
    QComboBox* track_artist_ = nullptr;
    QLineEdit* track_genre_ = nullptr;
    QSpinBox* track_duration_ = nullptr;
    QComboBox* sort_ = nullptr;
    QTableWidget* tracks_table_ = nullptr;

    // Альбомы
    QLineEdit* album_title_ = nullptr;
    QComboBox* album_artist_ = nullptr;
    QSpinBox* album_year_ = nullptr;
    QListWidget* albums_list_ = nullptr;
    QComboBox* album_track_ = nullptr;
    QTableWidget* album_tracks_ = nullptr;

    // Плейлисты
    QLineEdit* playlist_title_ = nullptr;
    QLineEdit* playlist_owner_ = nullptr;
    QListWidget* playlists_list_ = nullptr;
    QComboBox* playlist_track_ = nullptr;
    QTableWidget* playlist_tracks_ = nullptr;

    // Исполнители и поиск
    QLineEdit* artist_name_ = nullptr;
    QTableWidget* artists_table_ = nullptr;
    QLineEdit* search_ = nullptr;
    QListWidget* search_results_ = nullptr;
};

}  // namespace music
