#include "bsmusic/matcher.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <utility>

namespace bsmusic {
namespace {

// How far lengths may differ when the title is the only other evidence.
constexpr double titleOnlySeconds = 3;

constexpr std::string_view applePage = "https://music.apple.com/";

// Words that mark a different recording when they appear in brackets or after a dash.
constexpr std::array versionWords = {
    "remix", "mix", "live", "acoustic", "instrumental", "karaoke", "cover", "nightcore",
    "edit", "vip", "bootleg", "flip", "remaster", "remastered", "demo", "sped", "slowed", "extended",
};

// These still count as the original recording.
constexpr std::array sameRecordingWords = {"remaster", "remastered"};

template <typename List>
bool contains(List const& list, std::string_view word) {
    return std::find(list.begin(), list.end(), word) != list.end();
}

bool isAsciiAlnum(unsigned char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/// Folds U+00C0..U+00FF, encoded in UTF-8 as 0xC3 plus `second`, to ASCII. Empty if there is no letter.
std::string_view foldLatin(unsigned char second) {
    constexpr std::array<std::string_view, 32> letters = {
        "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i", "i",
        "d", "n", "o", "o", "o", "o", "o", "", "o", "u", "u", "u", "u", "y", "th", "ss",
    };
    if (second == 0xBF) return "y";
    return letters[(second - 0x80) % 32];
}

/// Lowercase words separated by single spaces. Non-Latin text is kept as it is.
std::string words(std::string_view text) {
    std::string out;
    bool gap = false;
    auto add = [&](std::string_view piece) {
        if (gap && !out.empty()) out += ' ';
        gap = false;
        out += piece;
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = text[i];
        if (isAsciiAlnum(c)) {
            char lower = (c >= 'A' && c <= 'Z') ? c + 32 : c;
            add({&lower, 1});
        } else if (c == 0xC3 && i + 1 < text.size() && (static_cast<unsigned char>(text[i + 1]) & 0xC0) == 0x80) {
            add(foldLatin(text[++i]));
        } else if (text.substr(i, 3) == "\u2018" || text.substr(i, 3) == "\u2019") {
            i += 2;  // curly apostrophes join a word, like the straight one
        } else if (c >= 0x80) {
            add(text.substr(i, 1));
        } else if (c != '\'') {
            gap = true;
        }
    }
    return out;
}

std::vector<std::string> split(std::string const& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = std::min(text.find(' ', start), text.size());
        out.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return out;
}

/// Drops "feat. X" and everything after it.
std::string withoutFeatured(std::string const& text) {
    std::string out;
    for (auto& word : split(text)) {
        if (!out.empty() && (word == "feat" || word == "ft" || word == "featuring")) break;
        if (!out.empty()) out += ' ';
        out += word;
    }
    return out;
}

struct Title {
    std::string base;
    std::set<std::string> version;  // empty for the original recording

    bool operator==(Title const&) const = default;
};

/// Splits a title into its name and the words that say which recording it is.
Title readTitle(std::string_view text) {
    std::string base;
    std::vector<std::string> notes;
    std::size_t i = 0;
    while (i < text.size()) {
        char open = text[i];
        if (open == '(' || open == '[') {
            auto close = text.find(open == '(' ? ')' : ']', i);
            if (close != std::string_view::npos) {
                auto note = words(text.substr(i + 1, close - i - 1));
                auto noteWords = split(note);
                bool featured = !noteWords.empty() &&
                                (noteWords[0] == "feat" || noteWords[0] == "ft" || noteWords[0] == "featuring" || noteWords[0] == "with");
                bool atStart = words(base).empty();
                if (atStart && !featured) {
                    base += " " + note + " ";  // "(Don't Fear) The Reaper"
                } else {
                    notes.push_back(note);
                }
                i = close + 1;
                continue;
            }
        }
        if (text.substr(i, 3) == " - ") {
            auto rest = split(words(text.substr(i + 3)));
            if (std::any_of(rest.begin(), rest.end(), [](auto& w) { return contains(versionWords, w); })) {
                notes.push_back(words(text.substr(i + 3)));
                break;
            }
        }
        base += open;
        ++i;
    }

    Title title{withoutFeatured(words(base)), {}};
    for (auto& note : notes) {
        auto noteWords = split(note);
        bool versioned = std::any_of(noteWords.begin(), noteWords.end(), [](auto& w) {
            return contains(versionWords, w) && !contains(sameRecordingWords, w);
        });
        if (versioned) title.version.insert(noteWords.begin(), noteWords.end());
    }
    return title;
}

std::string fullTitle(Song const& song) {
    return song.subtitle.empty() ? song.title : song.title + " " + song.subtitle;
}

bool titlesMatch(Song const& song, Track const& track) {
    auto wanted = readTitle(fullTitle(song));
    auto found = readTitle(track.title);
    if (wanted.base.empty()) return false;
    if (wanted == found) return true;
    // Maps often use the subtitle for something else, such as "feat. X" or a game's name.
    auto subtitle = readTitle("x (" + song.subtitle + ")");
    return subtitle.version.empty() && readTitle(song.title) == found;
}

bool startsWithWords(std::string const& text, std::string const& prefix) {
    return text.starts_with(prefix) && (text.size() == prefix.size() || text[prefix.size()] == ' ');
}

bool artistsMatch(std::string_view wanted, std::string_view found) {
    auto a = withoutFeatured(words(wanted));
    auto b = withoutFeatured(words(found));
    return !a.empty() && !b.empty() && (startsWithWords(a, b) || startsWithWords(b, a));
}

std::string percentEncode(std::string_view text) {
    constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if (isAsciiAlnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out += c;
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

std::string searchTerm(Song const& song) {
    auto term = fullTitle(song);
    if (!song.artist.empty()) term += " " + song.artist;
    return percentEncode(term);
}

}  // namespace

std::string normalizeTitle(std::string_view title) {
    return readTitle(title).base;
}

std::string countryCode(std::string_view input) {
    std::string out;
    for (char c : input) {
        if (c == ' ') continue;
        if (c >= 'A' && c <= 'Z') c += 32;
        if (c < 'a' || c > 'z') return "us";
        out += c;
    }
    return out.size() == 2 ? out : "us";
}

std::string searchApiUrl(Song const& song, std::string_view country) {
    return "https://itunes.apple.com/search?media=music&entity=song&limit=25&country=" + countryCode(country) + "&term=" + searchTerm(song);
}

std::string searchPageUrl(Song const& song, std::string_view country) {
    return std::string(applePage) + countryCode(country) + "/search?term=" + searchTerm(song);
}

bool isAppleMusicUrl(std::string_view url) {
    return url.starts_with(applePage);
}

std::optional<std::vector<Track>> parseSearchResponse(std::string_view text) {
    auto json = nlohmann::json::parse(text, nullptr, false);
    if (!json.is_object() || !json.contains("results") || !json["results"].is_array()) return std::nullopt;

    std::vector<Track> tracks;
    for (auto& item : json["results"]) {
        if (!item.is_object()) continue;
        try {
            if (!item.value("isStreamable", false)) continue;
            Track track{item.value("trackName", ""), item.value("artistName", ""), item.value("trackViewUrl", ""),
                        item.value("trackTimeMillis", 0.0) / 1000};
            if (!track.title.empty() && isAppleMusicUrl(track.url)) tracks.push_back(std::move(track));
        } catch (nlohmann::json::exception const&) {
            // A field had an unexpected type, so this result can't be trusted.
        }
    }
    return tracks;
}

std::optional<Track> pickBest(Song const& song, std::vector<Track> const& tracks) {
    std::optional<Track> best;
    bool hasArtist = !words(song.artist).empty();
    auto difference = [&](Track const& t) { return std::abs(t.seconds - song.seconds); };
    for (auto& track : tracks) {
        if (!titlesMatch(song, track)) continue;
        if (hasArtist ? !artistsMatch(song.artist, track.artist) : difference(track) > titleOnlySeconds) continue;
        if (!best || difference(track) < difference(*best)) best = track;
    }
    return best;
}

}  // namespace bsmusic
