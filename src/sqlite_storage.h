#pragma once

#include <string>

#include "storage_interface.h"

namespace music {

// Хранилище в базе данных SQLite
class SqliteStorage : public IStorage {
public:
    explicit SqliteStorage(std::string path);
    void Save(const Catalog& catalog) override;
    Catalog Load() override;

private:
    // Поля
    std::string path_;
};

}  // namespace music
