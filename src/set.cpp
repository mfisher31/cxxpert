#include <iostream>
#include <set>

template <typename T>
std::ostream& operator<< (std::ostream& out, const std::set<T>& set) {
    if (set.empty())
        return out << "{}";
    out << "{ " << *set.begin();
    std::for_each (std::next (set.begin()), set.end(), [&out] (const T& element) {
        out << ", " << element;
    });
    return out << " }";
}

int main() {
    std::set<int> s { 1, 5, 3, 2, 4, 4, 3, 10, 11, 111, 99 };
    std::cout << s << std::endl;
    std::cout << std::format ("lower_bound(11): {}\n", *s.lower_bound (11));
    std::cout << std::format ("upper_bound(11): {}\n", *s.upper_bound (11));
    std::cout << std::format ("lower_bound(12): {}\n", *s.lower_bound (12));
    std::cout << std::format ("upper_bound(12): {}\n", *s.upper_bound (12));
}
