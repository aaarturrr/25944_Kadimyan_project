#include "main_window.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <initializer_list>
#include <string>
#include <utility>

#include "demo.h"
#include "errors.h"
#include "util.h"

namespace music {

namespace {

using Items = std::vector<std::pair<int, QString>>;

// Перевод строк между C++ и Qt
QString Q(const std::string& text) { return QString::fromStdString(text); }
std::string S(const QString& text) { return text.trimmed().toStdString(); }

// Виджеты в одну строку
QWidget* Row(std::initializer_list<QWidget*> widgets) {
    auto* box = new QWidget;
    auto* layout = new QHBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    for (QWidget* widget : widgets) {
        layout->addWidget(widget);
    }
    return box;
}

// Кнопка с действием
QPushButton* Button(const QString& text, const std::function<void()>& action) {
    auto* button = new QPushButton(text);
    QObject::connect(button, &QPushButton::clicked, button, [action] { action(); });
    return button;
}

QLineEdit* Edit(const QString& placeholder) {
    auto* edit = new QLineEdit;
    edit->setPlaceholderText(placeholder);
    return edit;
}

// Таблица треков только для чтения
QTableWidget* MakeTrackTable() {
    auto* table = new QTableWidget(0, 5);
    table->setHorizontalHeaderLabels({"#", "Название", "Исполнитель", "Жанр", "Время"});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    return table;
}

void FillTrackTable(QTableWidget* table, const std::vector<std::shared_ptr<Track>>& tracks) {
    table->setRowCount(static_cast<int>(tracks.size()));
    int row = 0;
    for (const auto& t : tracks) {
        QStringList cells = {QString::number(t->id()), Q(t->title()), Q(t->artist().name()),
                             Q(t->genre()), Q(util::FormatDuration(t->duration_sec()))};
        for (int column = 0; column < cells.size(); ++column) {
            table->setItem(row, column, new QTableWidgetItem(cells[column]));
        }
        ++row;
    }
}

// Выбранный id: в таблице, списке и выпадающем списке
int SelectedId(QTableWidget* table, const char* what) {
    int row = table->currentRow();
    if (row < 0 || !table->item(row, 0)) {
        throw CatalogError(std::string("Сначала выберите ") + what);
    }
    return table->item(row, 0)->text().toInt();
}

int ListId(QListWidget* list) {
    QListWidgetItem* item = list->currentItem();
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

int ComboId(QComboBox* combo) { return combo->currentIndex() < 0 ? -1 : combo->currentData().toInt(); }

int Required(int id, const char* what) {
    if (id < 0) throw CatalogError(std::string("Сначала выберите ") + what);
    return id;
}

// Заполнение списков с сохранением выбора
void FillCombo(QComboBox* combo, const Items& items) {
    int current = ComboId(combo);
    QSignalBlocker block(combo);
    combo->clear();
    for (const auto& item : items) {
        combo->addItem(item.second, item.first);
    }
    int index = combo->findData(current);
    if (index >= 0) combo->setCurrentIndex(index);
}

void FillList(QListWidget* list, const Items& items) {
    int current = ListId(list);
    QSignalBlocker block(list);
    list->clear();
    for (const auto& item : items) {
        auto* row = new QListWidgetItem(item.second, list);
        row->setData(Qt::UserRole, item.first);
        if (item.first == current) list->setCurrentItem(row);
    }
}

// Левая колонка со списком и правая с содержимым
QWidget* Split(QWidget* left, QWidget* right) {
    auto* box = new QWidget;
    auto* layout = new QHBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    left->setMaximumWidth(330);
    layout->addWidget(left);
    layout->addWidget(right, 1);
    return box;
}

QWidget* Column(std::initializer_list<QWidget*> widgets) {
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    for (QWidget* widget : widgets) {
        layout->addWidget(widget);
    }
    return box;
}

}  // namespace

// Собираем окно из вкладок
MainWindow::MainWindow(Catalog& catalog, IStorage& storage) : catalog_(catalog), storage_(storage) {
    setWindowTitle("Музыкальный каталог");
    resize(1000, 640);

    auto* tabs = new QTabWidget;
    tabs->addTab(CreateTracksTab(), "Треки");
    tabs->addTab(CreateAlbumsTab(), "Альбомы");
    tabs->addTab(CreatePlaylistsTab(), "Плейлисты");
    tabs->addTab(CreateArtistsTab(), "Исполнители");
    tabs->addTab(CreateSearchTab(), "Поиск");
    setCentralWidget(tabs);

    stats_ = new QLabel;
    statusBar()->addWidget(stats_);
    Refresh();
}

// Вкладка треков: добавление, сортировка, удаление
QWidget* MainWindow::CreateTracksTab() {
    track_title_ = Edit("Название");
    track_artist_ = new QComboBox;
    track_genre_ = Edit("Жанр");
    track_duration_ = new QSpinBox;
    track_duration_->setRange(1, 36000);
    track_duration_->setValue(180);
    track_duration_->setSuffix(" сек");
    auto* add = Button("Добавить трек", [this] {
        Apply([this] {
            catalog_.AddTrack(S(track_title_->text()), Required(ComboId(track_artist_), "исполнителя"),
                              S(track_genre_->text()), track_duration_->value());
            track_title_->clear();
            track_genre_->clear();
        });
    });

    sort_ = new QComboBox;
    sort_->addItems({"по названию", "по исполнителю", "по длительности"});
    connect(sort_, &QComboBox::currentIndexChanged, this, [this] { Refresh(); });

    tracks_table_ = MakeTrackTable();
    auto* remove = Button("Удалить выбранный трек", [this] {
        Apply([this] { catalog_.RemoveTrack(SelectedId(tracks_table_, "трек")); });
    });

    return Column({Row({track_title_, track_artist_, track_genre_, track_duration_, add}),
                   Row({new QLabel("Сортировка:"), sort_, remove}), tracks_table_});
}

// Вкладка альбомов: список слева, треки альбома справа
QWidget* MainWindow::CreateAlbumsTab() {
    album_title_ = Edit("Название альбома");
    album_artist_ = new QComboBox;
    album_year_ = new QSpinBox;
    album_year_->setRange(1900, 2100);
    album_year_->setValue(2000);
    auto* create = Button("Создать альбом", [this] {
        Apply([this] {
            catalog_.AddAlbum(S(album_title_->text()), Required(ComboId(album_artist_), "исполнителя"),
                              album_year_->value());
            album_title_->clear();
        });
    });

    albums_list_ = new QListWidget;
    connect(albums_list_, &QListWidget::currentRowChanged, this, [this] { ShowAlbum(); });

    album_track_ = new QComboBox;
    album_tracks_ = MakeTrackTable();
    auto* add = Button("Добавить в альбом", [this] {
        Apply([this] {
            catalog_.AddTrackToAlbum(Required(ListId(albums_list_), "альбом"),
                                     Required(ComboId(album_track_), "трек"));
        });
    });
    auto* remove_track = Button("Убрать трек из альбома", [this] {
        Apply([this] {
            catalog_.RemoveTrackFromAlbum(Required(ListId(albums_list_), "альбом"),
                                          SelectedId(album_tracks_, "трек"));
        });
    });
    auto* remove = Button("Удалить альбом", [this] {
        Apply([this] { catalog_.RemoveAlbum(Required(ListId(albums_list_), "альбом")); });
    });

    return Column({Row({album_title_, album_artist_, album_year_, create}),
                   Split(albums_list_, Column({Row({album_track_, add}), album_tracks_,
                                               Row({remove_track, remove})}))});
}

// Вкладка плейлистов: то же, но с владельцем и любыми треками
QWidget* MainWindow::CreatePlaylistsTab() {
    playlist_title_ = Edit("Название плейлиста");
    playlist_owner_ = Edit("Владелец");
    auto* create = Button("Создать плейлист", [this] {
        Apply([this] {
            catalog_.AddPlaylist(S(playlist_title_->text()), S(playlist_owner_->text()));
            playlist_title_->clear();
        });
    });

    playlists_list_ = new QListWidget;
    connect(playlists_list_, &QListWidget::currentRowChanged, this, [this] { ShowPlaylist(); });

    playlist_track_ = new QComboBox;
    playlist_tracks_ = MakeTrackTable();
    auto* add = Button("Добавить в плейлист", [this] {
        Apply([this] {
            catalog_.AddTrackToPlaylist(Required(ListId(playlists_list_), "плейлист"),
                                        Required(ComboId(playlist_track_), "трек"));
        });
    });
    auto* remove_track = Button("Убрать трек из плейлиста", [this] {
        Apply([this] {
            catalog_.RemoveTrackFromPlaylist(Required(ListId(playlists_list_), "плейлист"),
                                             SelectedId(playlist_tracks_, "трек"));
        });
    });
    auto* remove = Button("Удалить плейлист", [this] {
        Apply([this] { catalog_.RemovePlaylist(Required(ListId(playlists_list_), "плейлист")); });
    });

    return Column({Row({playlist_title_, playlist_owner_, create}),
                   Split(playlists_list_, Column({Row({playlist_track_, add}), playlist_tracks_,
                                                  Row({remove_track, remove})}))});
}

// Вкладка исполнителей
QWidget* MainWindow::CreateArtistsTab() {
    artist_name_ = Edit("Имя исполнителя");
    auto* add = Button("Добавить исполнителя", [this] {
        Apply([this] {
            catalog_.AddArtist(S(artist_name_->text()));
            artist_name_->clear();
        });
    });

    artists_table_ = new QTableWidget(0, 2);
    artists_table_->setHorizontalHeaderLabels({"#", "Имя"});
    artists_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    artists_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    artists_table_->verticalHeader()->hide();
    artists_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    auto* remove = Button("Удалить исполнителя", [this] {
        Apply([this] { catalog_.RemoveArtist(SelectedId(artists_table_, "исполнителя")); });
    });
    auto* demo = Button("Загрузить пример", [this] { Apply([this] { FillDemoData(catalog_); }); });

    return Column({Row({artist_name_, add}), artists_table_, Row({remove, demo})});
}

// Вкладка поиска: ищем при каждом изменении текста
QWidget* MainWindow::CreateSearchTab() {
    search_ = Edit("Название, исполнитель, жанр или владелец");
    search_results_ = new QListWidget;
    connect(search_, &QLineEdit::textChanged, this, [this] { RunSearch(); });
    return Column({search_, search_results_});
}

// Перерисовываем всё по данным каталога
void MainWindow::Refresh() {
    TrackOrder order = TrackOrder::kTitle;
    if (sort_->currentIndex() == 1) order = TrackOrder::kArtist;
    if (sort_->currentIndex() == 2) order = TrackOrder::kDuration;
    std::vector<std::shared_ptr<Track>> tracks = catalog_.SortedTracks(order);
    FillTrackTable(tracks_table_, tracks);

    // Исполнители
    Items artists;
    artists_table_->setRowCount(static_cast<int>(catalog_.artists().size()));
    int row = 0;
    for (const auto& e : catalog_.artists()) {
        artists.emplace_back(e.first, Q(e.second->name()));
        artists_table_->setItem(row, 0, new QTableWidgetItem(QString::number(e.first)));
        artists_table_->setItem(row, 1, new QTableWidgetItem(Q(e.second->name())));
        ++row;
    }
    FillCombo(track_artist_, artists);
    FillCombo(album_artist_, artists);

    // Треки для выпадающих списков
    Items track_items;
    for (const auto& t : tracks) {
        track_items.emplace_back(t->id(), Q(t->title() + " — " + t->artist().name()));
    }
    FillCombo(album_track_, track_items);
    FillCombo(playlist_track_, track_items);

    // Альбомы и плейлисты
    Items albums;
    for (const auto& e : catalog_.albums()) {
        albums.emplace_back(e.first, Q(e.second->Describe()));
    }
    FillList(albums_list_, albums);
    Items playlists;
    for (const auto& e : catalog_.playlists()) {
        playlists.emplace_back(e.first, Q(e.second->Describe()));
    }
    FillList(playlists_list_, playlists);
    ShowAlbum();
    ShowPlaylist();
    RunSearch();

    // Статистика внизу окна
    CatalogStats s = catalog_.GetStats();
    stats_->setText(QString("Исполнителей: %1   Треков: %2   Альбомов: %3   Плейлистов: %4   Всего: %5")
                        .arg(s.artists)
                        .arg(s.tracks)
                        .arg(s.albums)
                        .arg(s.playlists)
                        .arg(Q(util::FormatDuration(s.total_duration_sec))));
}

// Треки выбранного альбома
void MainWindow::ShowAlbum() {
    int id = ListId(albums_list_);
    if (id < 0 || catalog_.albums().count(id) == 0) {
        FillTrackTable(album_tracks_, {});
        return;
    }
    FillTrackTable(album_tracks_, catalog_.GetAlbum(id)->tracks());
}

// Треки выбранного плейлиста
void MainWindow::ShowPlaylist() {
    int id = ListId(playlists_list_);
    if (id < 0 || catalog_.playlists().count(id) == 0) {
        FillTrackTable(playlist_tracks_, {});
        return;
    }
    FillTrackTable(playlist_tracks_, catalog_.GetPlaylist(id)->tracks());
}

// Поиск сразу по трекам, альбомам и плейлистам
void MainWindow::RunSearch() {
    search_results_->clear();
    std::string query = S(search_->text());
    if (query.empty()) return;
    for (const auto& item : catalog_.Search(query)) {
        QString kind = item->Kind() == "Track" ? "Трек" : item->Kind() == "Album" ? "Альбом" : "Плейлист";
        search_results_->addItem("[" + kind + "]  " + Q(item->Describe()));
    }
    if (search_results_->count() == 0) search_results_->addItem("Ничего не найдено");
}

// Любое изменение: выполнить, сохранить, обновить; ошибку показать окном
void MainWindow::Apply(const std::function<void()>& action) {
    try {
        action();
        storage_.Save(catalog_);
    } catch (const CatalogError& e) {
        QMessageBox::warning(this, "Ошибка", Q(e.what()));
    }
    Refresh();
}

}  // namespace music
