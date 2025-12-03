#pragma once

#include "iqueue.hpp"

#include <boost/lockfree/queue.hpp>

/**
 * @brief Boost lockfree queue implementation of IQueue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
class BoostLockfreeWrapper : public IQueue<T>
{
public:
    /**
     * @brief Construct a new BoostLockfreeWrapper object
     *
     * @param capacity Fixed capacity of the queue.
     */
    explicit BoostLockfreeWrapper(const size_t capacity = 1 << 16)
        : _queue(capacity)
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
        return _queue.push(v);
    }

    /**
     * @brief Pop an element from the queue.
     *
     * @param v Reference to store the popped element.
     * @return true if an element was successfully popped, false otherwise.
     */
    bool pop(T &v) override
    {
        return _queue.pop(v);
    }

private:
    /**
     * @brief Underlying Boost lockfree queue.
     */
    boost::lockfree::queue<T> _queue;
};
