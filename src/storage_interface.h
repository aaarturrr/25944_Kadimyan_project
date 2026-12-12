#pragma once

#include <string>
#include <utility>

#include "catalog.h"

namespace music {

// Общий интерфейс хранилища: куда и как сохраняется каталог
class IStorage {
public:
    virtual ~IStorage() = default;
    virtual void Save(const Catalog& catalog) = 0;
    virtual Catalog Load() = 0;
};

// Хранилище в текстовом файле
class FileStorage : public IStorage {
public:
    explicit FileStorage(std::string path) : path_(std::move(path)) {}
    void Save(const Catalog& catalog) override;
    Catalog Load() override;

private:
    // Поля
    std::string path_;
};

}  // namespace music
