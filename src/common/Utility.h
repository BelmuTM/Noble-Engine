#pragma once

#include <ctime>
#include <string>

#include <glm/vec3.hpp>

namespace Noble::Utility {
    void localtime(std::tm& tm, const std::time_t* time);

    std::string getFileExtension(const std::string& path);

    glm::vec3 instanceColor(std::uint64_t seed);
};
