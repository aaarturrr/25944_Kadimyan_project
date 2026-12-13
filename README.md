# Музыкальный каталог

Курсовая по основам ООП, НГУ, группа 25944.

Каталог исполнителей, треков, альбомов и плейлистов на C++17. Есть консольная версия (данные в catalog.txt) и окно на Qt (данные в catalog.db, SQLite).

## Сборка

Нужны CMake, компилятор с C++17, SQLite и Qt 6. Qt нужен только для окна, без него соберутся консоль и тесты. Файлы sqlite3.c и sqlite3.h надо положить в third_party/sqlite, в репозитории их нет.

```
cmake -S . -B build
cmake --build build --config Release
```

Если cmake не находит Qt, путь указывается так: `-DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64`

После сборки будут music_catalog, music_gui и music_tests (24 теста).
