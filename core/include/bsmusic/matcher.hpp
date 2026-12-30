#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bsmusic {

/// A song as Beat Saber describes it.
struct Song {
    std::string title;
    std::string subtitle;
    std::string artist;
    double seconds = 0;
};

/// A track returned by Apple's catalog search.
struct Track {
    std::string title;
    std::string artist;
    std::string url;
    double seconds = 0;
};

/// Lowercases, folds accents, and drops punctuation, bracketed text and featured artists.
std::string normalizeTitle(std::string_view title);

/// Apple's public search endpoint. It needs no developer token.
std::string searchApiUrl(Song const& song, std::string_view country);

/// The page a player can use to find a song themselves.
std::string searchPageUrl(Song const& song, std::string_view country);

/// True only for https pages on music.apple.com.
bool isAppleMusicUrl(std::string_view url);

/// Returns a lowercase two-letter country code, or "us" if the input is not one.
std::string countryCode(std::string_view input);

/// Returns std::nullopt when the response is not a valid search response.
std::optional<std::vector<Track>> parseSearchResponse(std::string_view json);

/// The matching track, or std::nullopt if none is a confident match.
std::optional<Track> pickBest(Song const& song, std::vector<Track> const& tracks);

}  // namespace bsmusic
