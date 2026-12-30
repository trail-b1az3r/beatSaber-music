#pragma once

#include "bsmusic/matcher.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace bsmusic {

enum class Status {
    Pending,   // not looked up yet, for example because the headset was offline
    Matched,   // url is the Apple Music page
    NotFound,  // no confident match
};

struct Entry {
    std::string levelId;
    Song song;
    Status status = Status::Pending;
    std::string url;
    int plays = 0;
    bool opened = false;
};

/// Songs the player has finished, newest first, one entry per level.
class History {
   public:
    static constexpr std::size_t maxEntries = 200;

    /// Adds a finished level, or moves it back to the top. The reference is valid until the next change.
    Entry& recordPlay(std::string const& levelId, Song const& song);

    Entry* find(std::string const& levelId);
    std::vector<Entry> const& entries() const { return items; }

    /// Up to `limit` levels that still need a lookup, newest first.
    std::vector<std::string> pending(std::size_t limit) const;

    /// Stores a lookup's result. Ignores levels no longer in the history.
    void resolve(std::string const& levelId, std::vector<Track> const& tracks);

    void markOpened(std::string const& levelId);

    /// Looks every song up again. Used when the country changes.
    void resetMatches();

    std::string country() const { return countryValue; }
    void setCountry(std::string_view value) { countryValue = countryCode(value); }

    /// The page to open for an entry: the matched track, or else a search.
    std::string pageFor(Entry const& entry) const;

    /// Returns false, leaving the history unchanged, if the file is missing or damaged.
    bool load(std::filesystem::path const& file);
    bool save(std::filesystem::path const& file) const;

   private:
    std::vector<Entry> items;
    std::string countryValue = "us";
};

}  // namespace bsmusic
