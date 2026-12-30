#include "ui.hpp"

#include "compat.hpp"
#include "logging.hpp"
#include "tracker.hpp"

#include "GlobalNamespace/BeatmapLevel.hpp"
#include "GlobalNamespace/ResultsViewController.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "bsml/shared/BSML-Lite.hpp"

using namespace bsmusic;
using namespace GlobalNamespace;

namespace {

constexpr UnityEngine::Vector2 buttonPosition{-14, -30};

UnityW<UnityEngine::UI::Button> button;
std::string shownLevel;

std::string text(StringW value) {
    return value ? std::string(value) : std::string();
}

void refresh() {
    if (!button) return;
    auto const& entries = Tracker::history().entries();
    // The level just finished is always the newest entry.
    bool shown = !shownLevel.empty() && !entries.empty() && entries.front().levelId == shownLevel;
    button->get_gameObject()->SetActive(shown);
    if (!shown) return;
    BSML::Lite::SetButtonText(button, entries.front().status == Status::Matched ? "Play on Apple Music" : "Find on Apple Music");
}

}  // namespace

MAKE_HOOK_MATCH(ResultsViewController_DidActivate, &ResultsViewController::DidActivate, void, ResultsViewController* self,
                bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    ResultsViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (firstActivation) {
        button = BSML::Lite::CreateUIButton(self->get_transform(), "Play on Apple Music", buttonPosition,
                                            [] { Tracker::openSong(std::string(shownLevel)); });
    }
    if (addedToHierarchy) {
        shownLevel.clear();
        auto level = self->_beatmapLevel;
        auto results = self->_levelCompletionResults;
        if (level && results && results->levelEndStateType == LevelEndStateType::Cleared) {
            shownLevel = text(level->levelID);
            Tracker::recordPlay(shownLevel, {text(level->songName), text(level->songSubName), text(level->songAuthorName), level->songDuration});
        }
    }
    refresh();
}

void UI::installHooks() {
    Tracker::onChange(refresh);
    INSTALL_HOOK(Log, ResultsViewController_DidActivate);
}
