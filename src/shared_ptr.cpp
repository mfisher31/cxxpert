#include <format>
#include <iostream>
#include <memory>

namespace {

} // namespace

class Object {
    int id {};
    static int next_object_id() {
        static int object_id = 0;
        return ++object_id;
    }

public:
    Object() {
        id = next_object_id();
        std::cout << std::format ("Object({}) created\n", id);
    }
    ~Object() {
        std::cout << std::format ("~Object({}) destroyed\n", id);
    }
};

class Service : public std::enable_shared_from_this<Service> {
    Service() {}

public:
    static auto create() {
        return std::shared_ptr<Service> { new Service() };
    }

    // will cause double delete
    void start_bad() {
        auto self = std::shared_ptr<Service> (this);
    }

    // safe
    void start() {
        auto self = shared_from_this();
        std::cout << "  Service::start()\n";
    }
};

// Exercise 1 - basics
void exercise_1() {
    auto a = std::make_shared<Object>();
    std::cout << std::format ("a created: used={}\n", a.use_count());

    auto b = a;
    std::cout << std::format ("b = a: used={}\n", a.use_count());

    {
        auto c = b;
        std::cout << std::format ("  c = b (inner scope): used={}\n", a.use_count());
        std::cout << std::format ("  same object? {}\n", a.get() == c.get());
    }
    std::cout << std::format ("inner scope ended: used={}\n", a.use_count());

    b.reset();
    std::cout << std::format ("b.reset(): used={}, b empty? {}\n",
                              a.use_count(),
                              b == nullptr);

    std::cout << "a.reset() (last owner):\n";
    a.reset();
    std::cout << std::format ("after a.reset(): used={}\n", a.use_count());
}

// Exercise 1 - pass by value, reference, and moved parameter.
void by_value (std::shared_ptr<Object> obj) {
    std::cout << std::format ("  by_value: used={}\n", obj.use_count());
}

void by_cref (const std::shared_ptr<Object>& obj) {
    std::cout << std::format ("  by_cref: used={}\n", obj.use_count());
}

void by_move (std::shared_ptr<Object> obj) {
    std::cout << std::format ("  by_move: used={}\n", obj.use_count());
}

void exercise_2() {
    auto obj = std::make_shared<Object>();
    std::cout << std::format ("created: used={}\n", obj.use_count());

    std::cout << "\n-- copy into by-value parameter --\n";
    by_value (obj);
    std::cout << std::format ("after by_value: used={}\n", obj.use_count());

    std::cout << "\n-- const reference --\n";
    by_cref (obj);
    std::cout << std::format ("after by_cref: used={}\n", obj.use_count());

    std::cout << "\n-- std::move into const reference (nothing moves) --\n";
    by_cref (std::move (obj));
    std::cout << std::format ("after by_cref(move): used={}, empty? {}\n",
                              obj.use_count(),
                              obj == nullptr);

    std::cout << "\n-- std::move into by-value parameter --\n";
    by_move (std::move (obj));
    std::cout << std::format ("after by_move: used={}, empty? {}\n",
                              obj.use_count(),
                              obj == nullptr);
}

// Exercise 3 - weak_ptr basics.
void exercise_3() {
    auto obj = std::make_shared<Object>();
    std::weak_ptr w1 { obj };
    std::cout << std::format ("w1 expired: {}\n", w1.expired());
    std::cout << std::format ("obj use: {}\n", obj.use_count());
    {
        auto wobj = w1.lock();
        std::cout << std::format ("obj use (locked): {}\n", obj.use_count());
    }

    obj.reset();
    auto wobj2 = w1.lock();
    std::cout << std::format ("wobj nil?: {}\n", wobj2 == nullptr);
}

// Exercise 4
void exercise_4() {
    auto srv = Service::create();
    // this would crash...
    // srv->start_bad();

    // this one won't
    srv->start();
}

int main() {
    std::cout << "=== exercise 1 ===\n";
    exercise_1();
    std::cout << "\n=== exercise 2 ===\n";
    exercise_2();
    std::cout << "\n=== exercise 3 ===\n";
    exercise_3();
    std::cout << "\n=== exercise 4 ===\n";
    exercise_4();

    return 0;
}
