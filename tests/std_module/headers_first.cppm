#include <execution>
#include <filesystem>
#include <string>
#include <sys/types.h>

import std;

static_assert(sizeof(off_t) == 8);

std::string from_import(const std::filesystem::path& path);

int main() {
    std::string text = from_import(std::filesystem::path("file.txt"));
    std::array values{3, 2, 1};
    std::sort(std::execution::seq, values.begin(), values.end());
    return text == "file: .txt" && values.front() == 1 ? 0 : 1;
}
