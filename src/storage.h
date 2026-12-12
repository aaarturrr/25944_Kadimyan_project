#pragma once

#include <string>

#include "catalog.h"

namespace music {

// Сохранение и загрузка каталога из файла
void SaveCatalog(const Catalog& catalog, const std::string& path);

Catalog LoadCatalog(const std::string& path);

}
