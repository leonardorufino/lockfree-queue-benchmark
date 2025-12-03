#pragma once

#include "iqueue.hpp"

#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

/**
 * @brief Multiple-producer single-consumer (MPSC) queue implementation of IQueue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class MPSC_Queue : public IQueue<T>
{
public:
    /**
     * @brief Construct a new MPSC_Queue object
     *
     * @param capacity Fixed capacity of the queue.
     */
    explicit MPSC_Queue(const size_t capacity = 1 << 16)
        : _buffer(capacity)
        , _capacity(capacity)
        , _tail(0)
        , _producer_ticket(0)
        , _buffer_occupied(std::make_unique<std::atomic<bool>[]>(capacity))
    {
        for (size_t i = 0; i < _capacity; ++i)
        {
            _buffer_occupied[i].store(false);
        }
    }

    /**
     * @brief Push an element into the queue.
     *
     * @param v The element to push.
     * @return true if the element was successfully pushed, false otherwise.
     */
    bool push(const T &v) override
    {
        size_t idx = _producer_ticket.fetch_add(1, std::memory_order_acq_rel) % _capacity;
        while (_buffer_occupied[idx].load(std::memory_order_acquire))
        {
            std::this_thread::yield();
        }

        _buffer[idx] = v;
        _buffer_occupied[idx].store(true, std::memory_order_release);
        return true;
    }

    /**
     * @brief Pop an element from the queue.
     *
     * @param out Reference to store the popped element.
     * @return true if an element was successfully popped, false otherwise.
     */
    bool pop(T &out) override
    {
        size_t tail = _tail.load(std::memory_order_relaxed);
        size_t idx = tail % _capacity;
        if (!_buffer_occupied[idx].load(std::memory_order_acquire))
        {
            return false;
        }

        out = _buffer[idx];
        _buffer_occupied[idx].store(false, std::memory_order_release);
        _tail.store(tail + 1, std::memory_order_release);
        return true;
    }

private:
    /**
     * @brief Underlying buffer storage.
     */
    std::vector<T> _buffer;

    /**
     * @brief Capacity of the queue.
     */
    const size_t _capacity;

    /**
     * @brief Tail index (consumer).
     */
    std::atomic<size_t> _tail;

    /**
     * @brief Producer ticket.
     */
    std::atomic<size_t> _producer_ticket;

    /**
     * @brief Occupancy flags for each slot in the buffer.
     */
    std::unique_ptr<std::atomic<bool>[]> _buffer_occupied;
};
