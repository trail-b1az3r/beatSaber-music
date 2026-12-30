#include "bsmusic/history.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <system_error>

namespace bsmusic {
namespace {

using nlohmann::json;

char const* name(Status status) {
    switch (status) {
        case Status::Matched: return "matched";
        case Status::NotFound: return "notFound";
        case Status::Pending: break;
    }
    return "pending";
}

Entry readEntry(json const& item) {
    Entry entry;
    entry.levelId = item.at("levelId").get<std::string>();
    entry.song = {item.at("title").get<std::string>(), item.value("subtitle", ""), item.value("artist", ""), item.value("seconds", 0.0)};
    entry.plays = std::max(1, item.value("plays", 1));
    entry.opened = item.value("opened", false);
    auto status = item.value("status", "");
    auto url = item.value("url", "");
    if (status == "matched" && isAppleMusicUrl(url)) {
        entry.status = Status::Matched;
        entry.url = url;
    } else if (status == "notFound") {
        entry.status = Status::NotFound;
    }
    return entry;
}

}  // namespace

Entry* History::find(std::string const& levelId) {
    auto it = std::find_if(items.begin(), items.end(), [&](Entry const& e) { return e.levelId == levelId; });
    return it == items.end() ? nullptr : &*it;
}

Entry& History::recordPlay(std::string const& levelId, Song const& song) {
    if (auto* known = find(levelId)) {
        auto it = items.begin() + (known - items.data());
        std::rotate(items.begin(), it, it + 1);
    } else {
        items.insert(items.begin(), Entry{});
        items.front().levelId = levelId;
        items.front().song = song;
        if (items.size() > maxEntries) items.resize(maxEntries);
    }
    auto& entry = items.front();
    ++entry.plays;
    entry.opened = false;
    return entry;
}

std::vector<std::string> History::pending(std::size_t limit) const {
    std::vector<std::string> out;
    for (auto& entry : items) {
        if (out.size() == limit) break;
        if (entry.status == Status::Pending) out.push_back(entry.levelId);
    }
    return out;
}

void History::resolve(std::string const& levelId, std::vector<Track> const& tracks) {
    auto* entry = find(levelId);
    if (!entry) return;
    auto best = pickBest(entry->song, tracks);
    entry->status = best ? Status::Matched : Status::NotFound;
    entry->url = best ? best->url : "";
}

void History::markOpened(std::string const& levelId) {
    if (auto* entry = find(levelId)) entry->opened = true;
}

void History::resetMatches() {
    for (auto& entry : items) {
        entry.status = Status::Pending;
        entry.url.clear();
    }
}

std::string History::pageFor(Entry const& entry) const {
    return entry.status == Status::Matched ? entry.url : searchPageUrl(entry.song, countryValue);
}

bool History::load(std::filesystem::path const& file) {
    std::ifstream in(file);
    if (!in) return false;
    auto root = json::parse(in, nullptr, false);
    if (!root.is_object() || !root.contains("songs") || !root["songs"].is_array()) return false;

    std::vector<Entry> loaded;
    for (auto& item : root["songs"]) {
        if (loaded.size() == maxEntries) break;
        try {
            loaded.push_back(readEntry(item));
        } catch (json::exception const&) {
            // Skip the damaged song and keep the rest.
        }
    }
    items = std::move(loaded);
    auto country = root.find("country");
    setCountry(country != root.end() && country->is_string() ? country->get<std::string>() : "");
    return true;
}

bool History::save(std::filesystem::path const& file) const {
    json songs = json::array();
    for (auto& entry : items) {
        songs.push_back({{"levelId", entry.levelId},
                         {"title", entry.song.title},
                         {"subtitle", entry.song.subtitle},
                         {"artist", entry.song.artist},
                         {"seconds", entry.song.seconds},
                         {"status", name(entry.status)},
                         {"url", entry.url},
                         {"plays", entry.plays},
                         {"opened", entry.opened}});
    }
    json root{{"country", countryValue}, {"songs", std::move(songs)}};

    // Write beside the real file first, so a crash can't leave it half written.
    std::error_code error;
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), error);
    auto temporary = file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::trunc);
        out << root.dump(2, ' ', false, json::error_handler_t::replace);
        out.flush();
        if (!out) return false;
    }
    std::filesystem::rename(temporary, file, error);
    return !error;
}

}  // namespace bsmusic
