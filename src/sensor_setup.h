#pragma once
#include "model.h"

namespace tempos {
bool withVerifiedExecutable(const std::filesystem::path &exe, std::string_view expectedHash,
                            const std::function<void()> &launch);
bool withVerifiedSensorSetup(const std::filesystem::path &exe, std::string_view expectedHash,
                             const std::function<void()> &launch);
}
