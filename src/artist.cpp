#include "artist.h"

#include "errors.h"
#include "util.h"

namespace music {

// Проверяем, что имя не пустое
Artist::Artist(int id, std::string name) : id_(id), name_(util::Trim(name)) {
    if (name_.empty()) {
        throw CatalogError("artist name must not be empty");
    }
}

}
