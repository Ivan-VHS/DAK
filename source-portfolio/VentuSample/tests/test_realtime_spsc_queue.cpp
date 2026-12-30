#include "realtime_spsc_queue.hpp"

#include <cassert>
#include <cstdint>

struct Event {
    std::uint32_t sequence{};
    std::uint32_t kind{};
};

int main() {
    ventu::realtime::SpscQueue<Event, 4u> queue;

    if constexpr (!decltype(queue)::lockFreeAvailable) {
        Event event{};
        assert(!queue.tryPush(event));
        assert(!queue.tryPop(event));
        assert(queue.approximateSize() == 0u);
        return 0;
    }

    assert(queue.empty());
    for (std::uint32_t i = 1u; i <= 4u; ++i) {
        assert(queue.tryPush(Event{i, 7u}));
    }
    assert(queue.approximateSize() == 4u);
    assert(!queue.tryPush(Event{5u, 7u}));

    Event event{};
    assert(queue.tryPop(event));
    assert(event.sequence == 1u);
    assert(event.kind == 7u);
    assert(queue.tryPush(Event{5u, 7u}));

    for (std::uint32_t expected = 2u; expected <= 5u; ++expected) {
        assert(queue.tryPop(event));
        assert(event.sequence == expected);
    }
    assert(!queue.tryPop(event));
    assert(queue.empty());
    return 0;
}
