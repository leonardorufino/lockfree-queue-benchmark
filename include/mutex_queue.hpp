#pragma once

#include "iqueue.hpp"

#include <mutex>
#include <vector>

/**
 * @brief Mutex-based queue implementation of IQueue with fixed capacity.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class MutexQueue : public IQueue<T>
{
public:
    /**
     * @brief Construct a new MutexQueue object
     *
     * @param capacity Fixed capacity of the queue.
     */
    explicit MutexQueue(const size_t capacity = 1 << 16)
        : _buffer(capacity)
        , _capacity(capacity)
        , _head(0)
        , _tail(0)
        , _size(0)
        , _mutex()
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
        std::lock_guard<std::mutex> lock(_mutex);
        if (_size >= _capacity)
        {
            return false;
        }

        _buffer[_tail] = v;
        _tail = (_tail + 1) % _capacity;
        ++_size;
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
        std::lock_guard<std::mutex> lock(_mutex);
        if (_size == 0)
        {
            return false;
        }

        v = _buffer[_head];
        _head = (_head + 1) % _capacity;
        --_size;
        return true;
    }

private:
    /**
     * @brief Underlying circular buffer storage.
     */
    std::vector<T> _buffer;

    /**
     * @brief Capacity of the queue.
     */
    const size_t _capacity;

    /**
     * @brief Head position (read index).
     */
    size_t _head;

    /**
     * @brief Tail position (write index).
     */
    size_t _tail;

    /**
     * @brief Current number of elements in the queue.
     */
    size_t _size;

    /**
     * @brief Mutex for synchronizing access.
     */
    std::mutex _mutex;
};
