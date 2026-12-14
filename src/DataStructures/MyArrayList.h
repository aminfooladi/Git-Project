#ifndef MY_ARRAY_LIST_H
#define MY_ARRAY_LIST_H

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class MyArrayList
{
private:
    T* data;
    std::size_t currentSize;
    std::size_t currentCapacity;

    void resize(std::size_t newCapacity)
    {
        T* newData = new T[newCapacity];

        for (std::size_t i = 0; i < currentSize; i++)
        {
            newData[i] = std::move(data[i]);
        }

        delete[] data;
        data = newData;
        currentCapacity = newCapacity;
    }

public:
    MyArrayList() : data(nullptr), currentSize(0), currentCapacity(0) {}

    MyArrayList(const MyArrayList& other)
        : data(other.currentCapacity ? new T[other.currentCapacity] : nullptr),
          currentSize(other.currentSize), currentCapacity(other.currentCapacity)
    {
        for (std::size_t i = 0; i < currentSize; i++)
        {
            data[i] = other.data[i];
        }
    }

    MyArrayList& operator=(const MyArrayList& other)
    {
        if (this == &other) return *this;

        T* newData = other.currentCapacity ? new T[other.currentCapacity] : nullptr;

        for (std::size_t i = 0; i < other.currentSize; i++)
        {
            newData[i] = other.data[i];
        }

        delete[] data;
        data = newData;
        currentSize = other.currentSize;
        currentCapacity = other.currentCapacity;
        return *this;
    }

    MyArrayList(MyArrayList&& other) noexcept
        : data(other.data), currentSize(other.currentSize), currentCapacity(other.currentCapacity)
    {
        other.data = nullptr;
        other.currentSize = 0;
        other.currentCapacity = 0;
    }

    MyArrayList& operator=(MyArrayList&& other) noexcept
    {
        if (this == &other) return *this;

        delete[] data;
        data = other.data;
        currentSize = other.currentSize;
        currentCapacity = other.currentCapacity;

        other.data = nullptr;
        other.currentSize = 0;
        other.currentCapacity = 0;
        return *this;
    }

    ~MyArrayList()
    {
        delete[] data;
    }

    void pushBack(const T& value)
    {
        if (currentSize == currentCapacity)
        {
            resize(currentCapacity == 0 ? 2 : currentCapacity * 2);
        }

        data[currentSize++] = value;
    }

    void insert(std::size_t index, const T& value)
    {
        if (index > currentSize) throw std::out_of_range("MyArrayList index out of range");

        if (currentSize == currentCapacity)
        {
            resize(currentCapacity == 0 ? 2 : currentCapacity * 2);
        }

        for (std::size_t i = currentSize; i > index; i--)
        {
            data[i] = std::move(data[i - 1]);
        }

        data[index] = value;
        currentSize++;
    }

    T removeAt(std::size_t index)
    {
        if (index >= currentSize) throw std::out_of_range("MyArrayList index out of range");

        T removed = std::move(data[index]);

        for (std::size_t i = index; i + 1 < currentSize; i++)
        {
            data[i] = std::move(data[i + 1]);
        }

        currentSize--;
        return removed;
    }

    T& at(std::size_t index)
    {
        if (index >= currentSize) throw std::out_of_range("MyArrayList index out of range");
        return data[index];
    }

    const T& at(std::size_t index) const
    {
        if (index >= currentSize) throw std::out_of_range("MyArrayList index out of range");
        return data[index];
    }

    T& operator[](std::size_t index) { return data[index]; }
    const T& operator[](std::size_t index) const { return data[index]; }

    std::size_t size() const { return currentSize; }
    std::size_t capacity() const { return currentCapacity; }
    bool isEmpty() const { return currentSize == 0; }

    void clear()
    {
        delete[] data;
        data = nullptr;
        currentSize = 0;
        currentCapacity = 0;
    }
};

#endif
