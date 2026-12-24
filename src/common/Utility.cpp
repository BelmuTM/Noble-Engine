#include "Utility.h"

#include <filesystem>
#include <fstream>

namespace Noble::Utility {

    void localtime(std::tm& tm, const std::time_t* time) {
#ifdef _WIN32
        localtime_s(&tm, time);
#else
        localtime_r(time, &tm);
#endif
    }

    Expected<std::string> readFileAsString(const std::string& path) {

        std::ifstream file(path, std::ios::binary | std::ios::ate);

        if (!file) {
            return NB_FAIL("", "Failed to open file \"{}\".", path);
        }

        const std::streamsize size = file.tellg();

        if (size < 0) {
            return NB_FAIL("", "Failed to determine file size \"{}\".", path);
        }

        std::string content(static_cast<std::size_t>(size), '\0');

        file.seekg(0, std::ios::beg);

        if (!file.read(content.data(), size)) {
            return NB_FAIL("", "Failed to read file \"{}\".", path);
        }

        return Expected(content);
    }

    std::string getFileName     (const std::string& path) { return std::filesystem::path(path).stem().string();      }
    std::string getFileExtension(const std::string& path) { return std::filesystem::path(path).extension().string(); }

    glm::vec3 instanceColor(const std::uint64_t seed) {
        const float r = static_cast<float>(seed >> 0  & 0xFF) / 255.0f;
        const float g = static_cast<float>(seed >> 8  & 0xFF) / 255.0f;
        const float b = static_cast<float>(seed >> 16 & 0xFF) / 255.0f;

        return {r, g, b};
    }

} // namespace Noble::Utility
