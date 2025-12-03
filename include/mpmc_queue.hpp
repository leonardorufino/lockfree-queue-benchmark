#pragma once

#include "iqueue.hpp"

#include <atomic>
#include <cstddef>
#include <vector>

/**
 * @brief Multiple-producer multiple-consumer (MPMC) queue implementation of IQueue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class MPMC_Queue : public IQueue<T>
{
public:
    /**
     * @brief Construct a new MPMC_Queue object
     *
     * @param capacity Fixed capacity of the queue.
     */
    explicit MPMC_Queue(const size_t capacity = 1 << 16)
        : _capacity(capacity)
        , _mask(capacity - 1)
        , _buffer(capacity)
        , _enqueue_position(0)
        , _dequeue_position(0)
    {
        for (size_t i = 0; i < capacity; ++i)
        {
            _buffer[i]._sequence.store(i, std::memory_order_relaxed);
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
        Cell *cell = nullptr;
        size_t pos = _enqueue_position.load(std::memory_order_relaxed);

        while (true)
        {
            cell = &_buffer[pos & _mask];
            size_t seq = cell->_sequence.load(std::memory_order_acquire);
            intptr_t diff = (intptr_t)seq - (intptr_t)pos;

            if (diff == 0)
            {
                // Sequence indicates the cell is free for writing. Attempt to claim this position.
                if (_enqueue_position.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed))
                {
                    // Successfully claimed the position.
                    break;
                }
            }
            else if (diff < 0)
            {
                // Queue is full.
                return false;
            }
            else
            {
                // Another producer has moved the enqueue position forward.
                pos = _enqueue_position.load(std::memory_order_relaxed);
            }
        }

        // Store the data and update the sequence number.
        cell->_data = v;
        cell->_sequence.store(pos + 1, std::memory_order_release);
        return true;
    }

    /**
     * @brief Pop an element from the queue.
     *
     * @param v Reference to store the popped element.
     * @return true if an element was successfully popped, false otherwise.
     */
    bool pop(T &v) override
    {
        Cell *cell = nullptr;
        size_t pos = _dequeue_position.load(std::memory_order_relaxed);

        while (true)
        {
            cell = &_buffer[pos & _mask];
            size_t seq = cell->_sequence.load(std::memory_order_acquire);
            intptr_t diff = (intptr_t)seq - (intptr_t)(pos + 1);

            if (diff == 0)
            {
                // Sequence indicates data is available. Attempt to claim this position.
                if (_dequeue_position.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed))
                {
                    // Successfully claimed the position.
                    break;
                }
            }
            else if (diff < 0)
            {
                // Queue is empty.
                return false;
            }
            else
            {
                // Another consumer has moved the dequeue position forward.
                pos = _dequeue_position.load(std::memory_order_relaxed);
            }
        }

        // Retrieve the data and update the sequence number.
        v = cell->_data;
        cell->_sequence.store(pos + _capacity, std::memory_order_release);
        return true;
    }

private:
    /**
     * @brief Cell structure for each slot in the queue.
     */
    struct Cell
    {
        /**
         * @brief Sequence number for the cell.
         */
        std::atomic<size_t> _sequence;

        /**
         * @brief Data stored in the cell.
         */
        T _data;
    };

    /**
     * @brief Capacity of the queue.
     */
    const size_t _capacity;

    /**
     * @brief Mask for indexing.
     */
    const size_t _mask;

    /**
     * @brief Underlying buffer storage.
     */
    std::vector<Cell> _buffer;

    /**
     * @brief Enqueue position.
     */
    std::atomic<size_t> _enqueue_position;

    /**
     * @brief Dequeue position.
     */
    std::atomic<size_t> _dequeue_position;
};
