#pragma once

#include <cstddef>
#include <string>

namespace music {

class Playable {
public:
    Playable(int id, std::string title);
    virtual ~Playable() = default;

    int id() const { return id_; }
    const std::string& title() const { return title_; }

    virtual int TotalDurationSec() const = 0;
    virtual std::size_t TrackCount() const = 0;
    virtual std::string Kind() const = 0;
    virtual std::string Describe() const = 0;

    virtual bool Matches(const std::string& query) const;

private:
    int id_;
    std::string title_;
};

}
