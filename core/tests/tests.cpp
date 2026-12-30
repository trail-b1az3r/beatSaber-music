#include "bsmusic/history.hpp"
#include "bsmusic/matcher.hpp"

#include <fstream>
#include <functional>
#include <iostream>

using namespace bsmusic;

static int failures = 0;
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            ++failures; \
            std::cerr << "  FAILED line " << __LINE__ << ": " #cond "\n"; \
        } \
    } while (0)

static Track track(std::string title, std::string artist, double seconds, std::string id = "1") {
    return {title, artist, "https://music.apple.com/us/album/x/1?i=" + id, seconds};
}

static std::filesystem::path tempFile(std::string const& name) {
    auto dir = std::filesystem::temp_directory_path() / "bsmusic-tests";
    std::filesystem::create_directories(dir);
    auto file = dir / name;
    std::filesystem::remove(file);
    return file;
}

static void normalizesTitles() {
    CHECK(normalizeTitle("Believer") == "believer");
    CHECK(normalizeTitle("  Rum & Bass! ") == "rum bass");
    CHECK(normalizeTitle("Believer (feat. Lil Wayne)") == "believer");
    CHECK(normalizeTitle("Song ft. Someone") == "song");
    CHECK(normalizeTitle("Déjà Vu") == "deja vu");
    CHECK(normalizeTitle("Don't Stop") == normalizeTitle("Don’t Stop"));
    CHECK(normalizeTitle("紅蓮華") == "紅蓮華");
    CHECK(normalizeTitle("(Don't Fear) The Reaper") == "dont fear the reaper");
}

static void buildsSearchUrls() {
    Song song{"Rum & Bass", "", "Beyoncé", 0};
    CHECK(searchApiUrl(song, "GB") ==
          "https://itunes.apple.com/search?media=music&entity=song&limit=25&country=gb&term=Rum%20%26%20Bass%20Beyonc%C3%A9");
    CHECK(searchPageUrl(song, "gb") == "https://music.apple.com/gb/search?term=Rum%20%26%20Bass%20Beyonc%C3%A9");
}

static void acceptsOnlyAppleMusicPages() {
    CHECK(isAppleMusicUrl("https://music.apple.com/us/album/x/1?i=2"));
    CHECK(!isAppleMusicUrl("http://music.apple.com/us/album/x/1"));
    CHECK(!isAppleMusicUrl("https://music.apple.com.evil.example/x"));
    CHECK(!isAppleMusicUrl("https://evil.example/https://music.apple.com/"));
}

static void validatesCountries() {
    CHECK(countryCode("DE") == "de");
    CHECK(countryCode(" fr ") == "fr");
    CHECK(countryCode("") == "us");
    CHECK(countryCode("usa") == "us");
    CHECK(countryCode("1/") == "us");
}

static void parsesSearchResponses() {
    auto tracks = parseSearchResponse(R"({"resultCount":3,"results":[
        {"kind":"song","trackName":"Believer","artistName":"Imagine Dragons","trackTimeMillis":204345,"isStreamable":true,
         "trackViewUrl":"https://music.apple.com/us/album/believer/1411625594?i=1411628233&uo=4"},
        {"kind":"song","trackName":"Not streamable","artistName":"A","trackTimeMillis":1000,"isStreamable":false,
         "trackViewUrl":"https://music.apple.com/us/album/x/1?i=2"},
        {"kind":"song","trackName":"Bad link","artistName":"A","trackTimeMillis":1000,"isStreamable":true,
         "trackViewUrl":"https://evil.example/"}]})");
    CHECK(tracks.has_value());
    CHECK(tracks && tracks->size() == 1);
    CHECK(tracks && !tracks->empty() && tracks->front().title == "Believer" && tracks->front().seconds > 204);
    auto none = parseSearchResponse(R"({"resultCount":0,"results":[]})");
    CHECK(none && none->empty());
    CHECK(!parseSearchResponse("<html>busy</html>"));
    CHECK(!parseSearchResponse("[]"));
    CHECK(!parseSearchResponse(R"({"errorMessage":"nope"})"));
    CHECK(parseSearchResponse(R"({"results":[{"trackName":5},7]})").value_or(std::vector<Track>(1)).empty());
}

static void picksTheClosestLength() {
    Song song{"Believer", "", "Imagine Dragons", 205};
    auto best = pickBest(song, {track("Believer", "Imagine Dragons", 260, "far"), track("Believer", "Imagine Dragons", 204, "near")});
    CHECK(best && best->url.ends_with("near"));
}

static void rejectsOtherArtistsAndTitles() {
    Song song{"Believer", "", "Imagine Dragons", 204};
    CHECK(!pickBest(song, {track("Believer", "Karaoke Stars", 204)}));
    CHECK(!pickBest(song, {track("Thunder", "Imagine Dragons", 204)}));
    CHECK(!pickBest(song, {}));
}

static void toleratesArtistFormatting() {
    CHECK(pickBest({"Ghost", "", "Camellia feat. Nanahira", 200}, {track("Ghost", "Camellia", 200)}));
    CHECK(pickBest({"Ghost", "", "Camellia", 200}, {track("Ghost", "Camellia & Nanahira", 200)}));
    CHECK(!pickBest({"Ghost", "", "Al", 200}, {track("Ghost", "Alice", 200)}));
}

static void keepsVersionsApart() {
    Song original{"Believer", "", "Imagine Dragons", 204};
    CHECK(!pickBest(original, {track("Believer (Kaskade Remix)", "Imagine Dragons", 204)}));
    CHECK(!pickBest(original, {track("Believer - Live", "Imagine Dragons", 204)}));
    Song remix{"Believer", "(Kaskade Remix)", "Imagine Dragons", 190};
    CHECK(!pickBest(remix, {track("Believer", "Imagine Dragons", 190)}));
    CHECK(pickBest(remix, {track("Believer (Kaskade Remix)", "Imagine Dragons", 190)}));
    CHECK(!pickBest(remix, {track("Believer (Other Remix)", "Imagine Dragons", 190)}));
    // "live" as an ordinary word in a title is not a version marker.
    CHECK(pickBest({"Live Forever", "", "Oasis", 276}, {track("Live Forever", "Oasis", 276)}));
}

static void needsMatchingLengthWithoutAnArtist() {
    Song song{"Believer", "", "", 204};
    CHECK(pickBest(song, {track("Believer", "Imagine Dragons", 205)}));
    CHECK(!pickBest(song, {track("Believer", "Imagine Dragons", 230)}));
}

static void ignoresUntitledSongs() {
    CHECK(!pickBest({"???", "", "X", 10}, {track("!!!", "X", 10)}));
}

static void recordsPlaysNewestFirst() {
    History h;
    h.recordPlay("a", {"A", "", "X", 1});
    h.recordPlay("b", {"B", "", "X", 1});
    h.markOpened("a");
    CHECK(h.find("a")->opened);
    auto& again = h.recordPlay("a", {"A", "", "X", 1});
    CHECK(again.plays == 2);
    CHECK(!again.opened);
    CHECK(h.entries().size() == 2);
    CHECK(h.entries().front().levelId == "a");
}

static void capsTheHistory() {
    History h;
    for (std::size_t i = 0; i < History::maxEntries + 5; ++i) h.recordPlay(std::to_string(i), {"T", "", "X", 1});
    CHECK(h.entries().size() == History::maxEntries);
    CHECK(h.find("0") == nullptr);
}

static void resolvesPendingSongs() {
    History h;
    h.recordPlay("a", {"A", "", "X", 1});
    h.recordPlay("b", {"B", "", "X", 1});
    h.recordPlay("c", {"C", "", "X", 1});
    CHECK((h.pending(2) == std::vector<std::string>{"c", "b"}));
    h.resolve("a", {track("A", "X", 1)});
    h.resolve("b", {});
    h.resolve("gone", {});
    CHECK(h.find("a")->status == Status::Matched);
    CHECK(h.pageFor(*h.find("a")) == "https://music.apple.com/us/album/x/1?i=1");
    CHECK(h.find("b")->status == Status::NotFound);
    CHECK(h.pageFor(*h.find("b")) == "https://music.apple.com/us/search?term=B%20X");
    CHECK((h.pending(9) == std::vector<std::string>{"c"}));
    h.resetMatches();
    CHECK(h.pending(9).size() == 3);
    CHECK(h.find("a")->url.empty());
}

static void savesAndLoads() {
    auto file = tempFile("history.json");
    History h;
    h.setCountry("DE");
    h.recordPlay("a", {"Café \"x\"", "sub", "X", 12.5});
    h.resolve("a", {track("Café \"x\" sub", "X", 12.5)});
    h.markOpened("a");
    CHECK(h.save(file));
    History loaded;
    CHECK(loaded.load(file));
    CHECK(loaded.country() == "de");
    CHECK(loaded.entries().size() == 1);
    auto* e = loaded.find("a");
    CHECK(e && e->song.title == "Café \"x\"" && e->song.subtitle == "sub" && e->song.seconds == 12.5);
    CHECK(e && e->status == Status::Matched && e->plays == 1 && e->opened && isAppleMusicUrl(e->url));
}

static void survivesInvalidUtf8() {
    auto file = tempFile("utf8.json");
    History h;
    h.recordPlay("a", {"bad\xff", "", "X", 1});
    CHECK(h.save(file));
    CHECK(History{}.load(file));
}

static void rejectsDamagedFiles() {
    auto file = tempFile("damaged.json");
    History h;
    h.recordPlay("keep", {"K", "", "X", 1});
    CHECK(!h.load(file));
    for (auto text : {"{not json", "[]", R"({"songs":5})"}) {
        std::ofstream(file) << text;
        CHECK(!h.load(file));
    }
    CHECK(h.entries().size() == 1);
    // A tampered link must not be opened later; the song is looked up again instead.
    std::ofstream(file) << R"({"country":"us","songs":[{"levelId":"a","title":"A","status":"matched","url":"https://evil.example"},3]})";
    CHECK(h.load(file));
    CHECK(h.entries().size() == 1);
    CHECK(h.find("a") && h.find("a")->status == Status::Pending && h.find("a")->url.empty());
}

int main() {
    std::pair<char const*, std::function<void()>> tests[] = {
        {"normalizesTitles", normalizesTitles},
        {"buildsSearchUrls", buildsSearchUrls},
        {"acceptsOnlyAppleMusicPages", acceptsOnlyAppleMusicPages},
        {"validatesCountries", validatesCountries},
        {"parsesSearchResponses", parsesSearchResponses},
        {"picksTheClosestLength", picksTheClosestLength},
        {"rejectsOtherArtistsAndTitles", rejectsOtherArtistsAndTitles},
        {"toleratesArtistFormatting", toleratesArtistFormatting},
        {"keepsVersionsApart", keepsVersionsApart},
        {"needsMatchingLengthWithoutAnArtist", needsMatchingLengthWithoutAnArtist},
        {"ignoresUntitledSongs", ignoresUntitledSongs},
        {"recordsPlaysNewestFirst", recordsPlaysNewestFirst},
        {"capsTheHistory", capsTheHistory},
        {"resolvesPendingSongs", resolvesPendingSongs},
        {"savesAndLoads", savesAndLoads},
        {"survivesInvalidUtf8", survivesInvalidUtf8},
        {"rejectsDamagedFiles", rejectsDamagedFiles},
    };
    for (auto& [name, run] : tests) {
        int before = failures;
        run();
        std::cout << (failures == before ? "ok   " : "FAIL ") << name << "\n";
    }
    return failures ? 1 : 0;
}
