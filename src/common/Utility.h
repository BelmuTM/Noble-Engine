#pragma once

#include <glm/vec3.hpp>

#include <ctime>
#include <string>

namespace Noble::Utility {
    void localtime(std::tm& tm, const std::time_t* time);

    std::string getFileExtension(const std::string& path);

    glm::vec3 instanceColor(std::uint64_t seed);
};
