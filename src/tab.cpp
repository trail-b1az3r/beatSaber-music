#include "ui.hpp"

#include "compat.hpp"
#include "tracker.hpp"

#include "HMUI/InputFieldView.hpp"
#include "HMUI/CurvedTextMeshPro.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML.hpp"

#include <array>

using namespace bsmusic;

namespace {

constexpr std::size_t rowCount = 10;

UnityW<HMUI::CurvedTextMeshPro> hint;
std::array<UnityW<UnityEngine::UI::Button>, rowCount> rows;

std::string rowText(Entry const& entry) {
    auto text = entry.song.title;
    if (!entry.song.artist.empty()) text += " - " + entry.song.artist;
    if (entry.opened) return text + " (opened)";
    switch (entry.status) {
        case Status::Pending: return text + " (not looked up yet)";
        case Status::NotFound: return text + " (search)";
        case Status::Matched: break;
    }
    return text;
}

void refresh() {
    if (!hint) return;
    auto& entries = Tracker::history().entries();
    hint->set_text(entries.empty() ? "Finish a level and its song will show up here."
                                   : "Pick a song to open it in Apple Music, then press play there.");
    for (std::size_t i = 0; i < rowCount; ++i) {
        if (!rows[i]) continue;
        bool used = i < entries.size();
        rows[i]->get_gameObject()->SetActive(used);
        if (used) BSML::Lite::SetButtonText(rows[i], rowText(entries[i]));
    }
}

void openRow(std::size_t index) {
    auto& entries = Tracker::history().entries();
    if (index < entries.size()) Tracker::openSong(std::string(entries[index].levelId));
}

void build(UnityEngine::GameObject* parent) {
    auto container = BSML::Lite::CreateScrollableSettingsContainer(parent->get_transform());
    auto transform = container->get_transform();
    BSML::Lite::CreateUIButton(transform, "Sign in to Apple Music", Tracker::openAppleMusic);
    BSML::Lite::CreateStringSetting(transform, "Apple Music country code", Tracker::history().country(), [](StringW value) {
        if (value) Tracker::changeCountry(std::string(value));
    });
    hint = BSML::Lite::CreateText(transform, "");
    for (std::size_t i = 0; i < rowCount; ++i) {
        rows[i] = BSML::Lite::CreateUIButton(transform, "", [i] { openRow(i); });
    }
}

}  // namespace

void UI::registerTab() {
    Tracker::onChange(refresh);
    BSML::Register::RegisterGameplaySetupTab("Apple Music", [](UnityEngine::GameObject* parent, bool firstActivation) {
        if (firstActivation) build(parent);
        refresh();
        Tracker::lookUpPending();
    });
}
