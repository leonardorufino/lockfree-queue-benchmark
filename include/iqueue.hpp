#pragma once

/**
 * @brief Interface for a generic queue.
 *
 * @tparam T Type of elements stored in the queue.
 */
template <typename T>
struct IQueue
{
    /**
     * @brief Virtual destructor.
     */
    virtual ~IQueue() = default;

    /**
     * @brief Push an element into the queue.
     *
     * @param v The element to push.
     * @return true if the element was successfully pushed, false otherwise.
     */
    virtual bool push(const T &v) = 0;

    /**
     * @brief Pop an element from the queue.
     *
     * @param v Reference to store the popped element.
     * @return true if an element was successfully popped, false otherwise.
     */
    virtual bool pop(T &v) = 0;
};
