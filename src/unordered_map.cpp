#include <format>
#include <iostream>
#include <ostream>
#include <string>
#include <string_view>
#include <unordered_map>

struct StringHash {
    using is_transparent = void;
    std::size_t operator() (std::string_view str) const noexcept {
        return std::hash<std::string_view> {}(str);
    }
};

template <typename T>
using StringMap = std::unordered_map<std::string, T, StringHash, std::equal_to<>>;

template <typename T>
std::ostream& operator<< (std::ostream& out, const StringMap<T>& map) {
    for (const auto& i : map) {
        out << i.first << " -> " << i.second;
    }
    return out;
}

void string_map() {
    StringMap<int> ints;
    ints.emplace ("hi", 3300);
    std::cout << ints << std::endl;
}

int main() {
    string_map();
}
