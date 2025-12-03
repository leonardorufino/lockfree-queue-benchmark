#pragma once

#include "iqueue.hpp"

#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

/**
 * @brief Single-producer multiple-consumer (SPMC) queue implementation of IQueue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class SPMC_Queue : public IQueue<T>
{
public:
    /**
     * @brief Construct a new SPMC_Queue object
     *
     * @param capacity Fixed capacity of the queue.
     */
    explicit SPMC_Queue(const size_t capacity = 1 << 16)
        : _buffer(capacity)
        , _capacity(capacity)
        , _head(0)
        , _consumer_ticket(0)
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
        size_t head = _head.load(std::memory_order_relaxed);
        size_t idx = head % _capacity;
        if (_buffer_occupied[idx].load(std::memory_order_acquire))
        {
            return false;
        }

        _buffer[idx] = v;
        _buffer_occupied[idx].store(true, std::memory_order_release);
        _head.store(head + 1, std::memory_order_release);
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
        size_t idx = _consumer_ticket.fetch_add(1, std::memory_order_acq_rel) % _capacity;
        while (!_buffer_occupied[idx].load(std::memory_order_acquire))
        {
            std::this_thread::yield();
        }

        out = _buffer[idx];
        _buffer_occupied[idx].store(false, std::memory_order_release);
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
     * @brief Head index (producer).
     */
    std::atomic<size_t> _head;

    /**
     * @brief Consumer ticket.
     */
    std::atomic<size_t> _consumer_ticket;

    /**
     * @brief Buffer occupancy flags.
     */
    std::unique_ptr<std::atomic<bool>[]> _buffer_occupied;
};
