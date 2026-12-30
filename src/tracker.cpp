#include "tracker.hpp"

#include "compat.hpp"
#include "logging.hpp"

#include "UnityEngine/Application.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"
#include "bsml/shared/Helpers/utilities.hpp"

#include <chrono>
#include <vector>

using namespace bsmusic;

namespace {

constexpr auto historyFile = "/sdcard/ModData/com.beatgames.beatsaber/Mods/BeatSaberMusic/history.json";

// Apple limits how often the search can be used and sometimes refuses a request that works seconds
// later, so lookups are done in small batches, spaced out, and retried.
constexpr std::size_t lookupsPerBatch = 10;
constexpr float secondsBetweenLookups = 3;
constexpr int maxAttempts = 3;

// A soft restart of the game drops running requests, so stop waiting for one after this long.
constexpr auto requestTimeout = std::chrono::seconds(60);

using Clock = std::chrono::steady_clock;

History songs;
std::vector<std::function<void()>> listeners;
std::vector<std::string> queue;
bool waiting = false;
Clock::time_point requestedAt;
unsigned currentRequest = 0;

void changed() {
    if (!songs.save(historyFile)) Log.error("Could not save {}", historyFile);
    for (auto& listener : listeners) listener();
}

void lookUp(std::string const& levelId, int attempt);

/// Runs `step` after a pause, unless a newer request has started by then.
void after(float seconds, std::function<void()> step) {
    BSML::MainThreadScheduler::ScheduleAfterTime(seconds, [request = currentRequest, step = std::move(step)] {
        if (request == currentRequest) step();
    });
}

void lookUpNext() {
    if (queue.empty()) {
        waiting = false;
        return;
    }
    auto levelId = queue.front();
    queue.erase(queue.begin());
    lookUp(levelId, 1);
}

void handleResponse(std::string const& levelId, int attempt, std::string const& country, std::optional<std::vector<Track>> const& tracks) {
    if (country != songs.country()) {
        // The player changed country while this was loading. Start again with the new one.
        queue = songs.pending(lookupsPerBatch);
    } else if (tracks) {
        songs.resolve(levelId, *tracks);
        changed();
    } else if (attempt < maxAttempts) {
        after(secondsBetweenLookups * attempt, [=] { lookUp(levelId, attempt + 1); });
        return;
    } else {
        // Probably offline. The songs stay pending and are tried again later.
        Log.info("Song lookup failed. Trying again after the next level.");
        queue.clear();
    }
    if (queue.empty()) {
        waiting = false;
    } else {
        after(secondsBetweenLookups, lookUpNext);
    }
}

void lookUp(std::string const& levelId, int attempt) {
    auto const* entry = songs.find(levelId);
    if (!entry || entry->status != Status::Pending) return lookUpNext();

    waiting = true;
    requestedAt = Clock::now();
    auto request = ++currentRequest;
    BSML::Utilities::DownloadData(
        searchApiUrl(entry->song, songs.country()), [=, country = songs.country()](ArrayW<uint8_t> data) {
            if (request != currentRequest) return;
            std::optional<std::vector<Track>> tracks;
            if (data) tracks = parseSearchResponse(std::string(data.begin(), data.end()));
            handleResponse(levelId, attempt, country, tracks);
        });
}

void openPage(std::string const& url) {
    Log.info("Opening {}", url);
    UnityEngine::Application::OpenURL(url);
}

}  // namespace

void Tracker::start() {
    if (!songs.load(historyFile)) Log.info("No saved history yet");
}

void Tracker::onChange(std::function<void()> callback) {
    listeners.push_back(std::move(callback));
}

History const& Tracker::history() {
    return songs;
}

void Tracker::recordPlay(std::string const& levelId, Song const& song) {
    songs.recordPlay(levelId, song);
    changed();
    lookUpPending();
}

void Tracker::lookUpPending() {
    queue = songs.pending(lookupsPerBatch);
    // A lookup that is already running carries on with the new queue when it finishes.
    if (waiting && Clock::now() - requestedAt < requestTimeout) return;
    lookUpNext();
}

void Tracker::changeCountry(std::string const& code) {
    auto country = countryCode(code);
    if (code.size() != 2 || country == songs.country()) return;
    if (country == "us" && code != "us" && code != "US") return;  // not a valid code
    songs.setCountry(country);
    songs.resetMatches();
    changed();
    lookUpPending();
}

void Tracker::openSong(std::string const& levelId) {
    auto const* entry = songs.find(levelId);
    if (!entry) return;
    auto page = songs.pageFor(*entry);
    songs.markOpened(levelId);
    changed();
    openPage(page);
}

void Tracker::openAppleMusic() {
    openPage("https://music.apple.com/" + songs.country());
}
