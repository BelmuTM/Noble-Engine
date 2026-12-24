#pragma once

#include "core/debug/ErrorHandling.h"

#include <glm/vec3.hpp>

#include <ctime>
#include <string>

namespace Noble::Utility {

    void localtime(std::tm& tm, const std::time_t* time);

    [[nodiscard]] Expected<std::string> readFileAsString(const std::string& path);

    [[nodiscard]] std::string getFileName(const std::string& path);
    [[nodiscard]] std::string getFileExtension(const std::string& path);

    [[nodiscard]] glm::vec3 instanceColor(std::uint64_t seed);

} // namespace Noble::Utility
