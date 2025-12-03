#pragma once

#include "iqueue.hpp"

#include <atomic>
#include <vector>

/**
 * @brief Single-producer single-consumer (SPSC) ring buffer implementation of IQueue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class SPSC_Ring : public IQueue<T>
{
public:
    /**
     * @brief Construct a new SPSC_Ring object
     *
     * @param capacity Initial capacity of the ring buffer.
     */
    explicit SPSC_Ring(const size_t capacity = 1 << 16)
        : _buffer(capacity)
        , _capacity(capacity)
        , _head(0)
        , _tail(0)
    {
    }

    /**
     * @brief Push an element into the queue.
     *
     * @param v The element to push.
     * @return true if the element was successfully pushed, false otherwise.
     */
    bool push(const T &v) override
    {
        size_t head = _head.load(std::memory_order_relaxed);
        size_t next = (head + 1) % _capacity;
        if (next == _tail.load(std::memory_order_acquire))
        {
            return false;
        }

        _buffer[head] = v;
        _head.store(next, std::memory_order_release);
        return true;
    }

    /**
     * @brief Pop an element from the queue.
     *
     * @param v Reference to store the popped element.
     * @return true if an element was successfully popped, false otherwise.
     */
    bool pop(T &out) override
    {
        size_t tail = _tail.load(std::memory_order_relaxed);
        if (tail == _head.load(std::memory_order_acquire))
        {
            return false;
        }

        out = _buffer[tail];
        _tail.store((tail + 1) % _capacity, std::memory_order_release);
        return true;
    }

private:
    /**
     * @brief Underlying buffer storage.
     */
    std::vector<T> _buffer;

    /**
     * @brief Capacity of the ring buffer.
     */
    const size_t _capacity;

    /**
     * @brief Head index (producer).
     */
    std::atomic<size_t> _head;

    /**
     * @brief Tail index (consumer).
     */
    std::atomic<size_t> _tail;
};
