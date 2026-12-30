#pragma once

// The only differences between the Beat Saber 1.40.8 and 1.45.3 modding APIs that this mod touches.

#include "GlobalNamespace/LevelCompletionResults.hpp"

#if defined(BS_1_45)
#include "beatsaber-hook/shared/hooking.hpp"
inline void initializeIl2cpp() { i2c::functions::initialize(); }
using LevelEndStateType = GlobalNamespace::LevelCompletionResultsBase_LevelEndStateType;
#elif defined(BS_1_40)
#include "beatsaber-hook/shared/utils/typedefs.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
inline void initializeIl2cpp() { il2cpp_functions::Init(); }
using LevelEndStateType = GlobalNamespace::LevelCompletionResults_LevelEndStateType;
#else
#error "Define BS_1_40 or BS_1_45"
#endif
