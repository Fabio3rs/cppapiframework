import std;

#include <cstdio>
#include <execution>
#include <filesystem>
#include <string>
#include <sys/types.h>

static_assert(sizeof(off_t) == 8);
static_assert(std::is_same_v<std::FILE, FILE>);

std::string from_import(const std::filesystem::path& path) {
    // Compare the large-file C declarations as seen through the two interfaces.
    if (&std::fopen != &::fopen || &std::fgetpos != &::fgetpos) return {};
    return std::format("{}: {}", path.stem().string(), path.extension().string());
}
