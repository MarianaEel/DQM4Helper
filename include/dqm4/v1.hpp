#pragma once
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace dqm4::v1 {
using Species = std::uint32_t;
using Clock = std::chrono::steady_clock;
enum class Record { unknown, unseen, seen, recruited };
enum class Origin { replay, qa, steam };
enum class Status { waiting, ready, disconnected, stale };
struct Stock {
    Record record = Record::unknown;
    std::optional<int> owned;
};
struct Actor {
    Species species;
    std::string label; // UTF-8
    float x, y; // Normalized viewport, origin top left
    std::optional<int> level{};
};
struct Snapshot {
    std::uint64_t session, sequence;
    bool inField;
    std::map<Species, Stock> inventory;
    std::vector<Actor> visible;
    Origin origin = Origin::replay;
    Stock lookup(Species id) const {
        auto it=inventory.find(id);
        return it==inventory.end() ? Stock{} : it->second;
    }
};
struct Reading {
    Status status;
    std::shared_ptr<const Snapshot> data;
    std::chrono::milliseconds age{};
};
class Reader {
public:
    virtual ~Reader() = default;
    virtual Reading read() const = 0;
};
}
