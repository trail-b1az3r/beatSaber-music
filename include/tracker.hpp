#pragma once

#include "bsmusic/history.hpp"

#include <functional>
#include <string>

/// Owns the song history and keeps it saved and matched. Call it from the main thread only.
namespace Tracker {

/// Loads the saved history.
void start();

/// Runs whenever a song's match or the list of songs changes.
void onChange(std::function<void()> callback);

bsmusic::History const& history();

void recordPlay(std::string const& levelId, bsmusic::Song const& song);

/// Looks up songs that have no match yet, a few at a time.
void lookUpPending();

/// Ignores anything that is not a two-letter code.
void changeCountry(std::string const& code);

/// Opens the song's Apple Music page, or a search if it had no match.
void openSong(std::string const& levelId);

/// Opens Apple Music, where the player signs in with their own account.
void openAppleMusic();

}  // namespace Tracker
