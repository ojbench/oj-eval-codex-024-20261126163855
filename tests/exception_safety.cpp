#include "deque.hpp"
#include <cassert>
#include <type_traits>

struct Value {
    static int alive, copies_left;
    int value;
    explicit Value(int v) : value(v) { ++alive; }
    Value(const Value &other) : value(other.value) {
        if (copies_left == 0) throw 1;
        if (copies_left > 0) --copies_left;
        ++alive;
    }
    ~Value() { --alive; }
};
int Value::alive = 0;
int Value::copies_left = -1;

int main() {
    using D = sjtu::deque<Value>;
    static_assert(std::is_constructible<D::const_iterator, D::iterator>::value, "const conversion");
    static_assert(!std::is_constructible<D::iterator, D::const_iterator>::value, "no mutable conversion");
    {
        D a;
        for (int i = 0; i < 100; ++i) a.push_back(Value(i));
        for (int i = 0; i < 40; ++i) a.pop_front();
        a.insert(a.begin() + 5, a[20]);
        assert(a[5].value == 60);
        const int alive = Value::alive;
        Value::copies_left = 3;
        try { D copy(a); assert(false); } catch (int) {}
        assert(Value::alive == alive);
        D b;
        Value::copies_left = -1;
        b.push_back(Value(-1));
        Value::copies_left = 2;
        try { b = a; assert(false); } catch (int) {}
        assert(b.size() == 1 && b[0].value == -1);
        Value::copies_left = 0;
        try { a.insert(a.begin(), a.back()); assert(false); } catch (int) {}
        assert(a.size() == 61 && a.front().value == 40);
        Value::copies_left = -1;
    }
    assert(Value::alive == 0);
}
