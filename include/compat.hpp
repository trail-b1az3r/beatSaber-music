#pragma once

// Everything that differs between the supported Beat Saber versions, including where libraries keep their headers.

#if defined(BS_1_47)
#include "beatsaber-hook/hooking.hpp"
#include "bsml/BSML-Lite.hpp"
#include "bsml/BSML.hpp"
#include "bsml/BSML/MainThreadScheduler.hpp"
#include "bsml/Helpers/utilities.hpp"
#include "paper2_scotland2/logger.hpp"
#include "scotland2/loader.hpp"
#else
#if defined(BS_1_45)
#include "beatsaber-hook/shared/hooking.hpp"
#elif defined(BS_1_40)
#include "beatsaber-hook/shared/utils/typedefs.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#else
#error "Define BS_1_40, BS_1_45 or BS_1_47"
#endif
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML/MainThreadScheduler.hpp"
#include "bsml/shared/Helpers/utilities.hpp"
#include "paper2_scotland2/shared/logger.hpp"
#include "scotland2/shared/loader.hpp"
#endif

#include "GlobalNamespace/LevelCompletionResults.hpp"

#if defined(BS_1_40)
inline void initializeIl2cpp() { il2cpp_functions::Init(); }
using LevelEndStateType = GlobalNamespace::LevelCompletionResults_LevelEndStateType;
#else
inline void initializeIl2cpp() { i2c::functions::initialize(); }
using LevelEndStateType = GlobalNamespace::LevelCompletionResultsBase_LevelEndStateType;
#endif
