#ifndef MY_PRIORITY_QUEUE_H
#define MY_PRIORITY_QUEUE_H

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class MyPriorityQueue
{
private:
    T* heap;
    std::size_t currentSize;
    std::size_t currentCapacity;

    void grow()
    {
        std::size_t newCapacity = currentCapacity == 0 ? 8 : currentCapacity * 2;
        T* newHeap = new T[newCapacity];

        for (std::size_t i = 0; i < currentSize; i++) newHeap[i] = std::move(heap[i]);

        delete[] heap;
        heap = newHeap;
        currentCapacity = newCapacity;
    }

    void siftUp(std::size_t index)
    {
        while (index > 0)
        {
            std::size_t parent = (index - 1) / 2;
            if (!(heap[parent] < heap[index])) break;
            std::swap(heap[parent], heap[index]);
            index = parent;
        }
    }

    void siftDown(std::size_t index)
    {
        while (true)
        {
            std::size_t left = index * 2 + 1;
            std::size_t right = index * 2 + 2;
            std::size_t largest = index;

            if (left < currentSize && heap[largest] < heap[left]) largest = left;
            if (right < currentSize && heap[largest] < heap[right]) largest = right;
            if (largest == index) break;

            std::swap(heap[index], heap[largest]);
            index = largest;
        }
    }

public:
    MyPriorityQueue() : heap(nullptr), currentSize(0), currentCapacity(0) {}
    ~MyPriorityQueue() { delete[] heap; }

    MyPriorityQueue(const MyPriorityQueue& other)
        : heap(other.currentCapacity ? new T[other.currentCapacity] : nullptr),
          currentSize(other.currentSize), currentCapacity(other.currentCapacity)
    {
        for (std::size_t i = 0; i < currentSize; i++) heap[i] = other.heap[i];
    }

    MyPriorityQueue& operator=(const MyPriorityQueue& other)
    {
        if (this == &other) return *this;

        T* newHeap = other.currentCapacity ? new T[other.currentCapacity] : nullptr;
        for (std::size_t i = 0; i < other.currentSize; i++) newHeap[i] = other.heap[i];

        delete[] heap;
        heap = newHeap;
        currentSize = other.currentSize;
        currentCapacity = other.currentCapacity;
        return *this;
    }

    void push(const T& value)
    {
        if (currentSize == currentCapacity) grow();
        heap[currentSize] = value;
        siftUp(currentSize);
        currentSize++;
    }

    const T& top() const
    {
        if (isEmpty()) throw std::out_of_range("MyPriorityQueue is empty");
        return heap[0];
    }

    T pop()
    {
        if (isEmpty()) throw std::out_of_range("MyPriorityQueue is empty");

        T result = heap[0];
        heap[0] = heap[currentSize - 1];
        currentSize--;

        if (currentSize > 0) siftDown(0);
        return result;
    }

    bool isEmpty() const { return currentSize == 0; }
    std::size_t size() const { return currentSize; }

    void clear()
    {
        delete[] heap;
        heap = nullptr;
        currentSize = 0;
        currentCapacity = 0;
    }
};

#endif
