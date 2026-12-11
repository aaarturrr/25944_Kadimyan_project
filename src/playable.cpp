#include "playable.h"

#include <utility>

#include "errors.h"
#include "util.h"

namespace music {

// Проверяем, что название не пустое
Playable::Playable(int id, std::string title) : id_(id), title_(util::Trim(title)) {
    if (title_.empty()) {
        throw CatalogError("title must not be empty");
    }
}

// Ищем по названию
bool Playable::Matches(const std::string& query) const {
    return util::ContainsIgnoreCase(title_, query);
}

}
