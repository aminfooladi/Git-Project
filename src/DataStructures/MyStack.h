#ifndef MY_STACK_H
#define MY_STACK_H

#include <cstddef>
#include <stdexcept>
#include "MyArrayList.h"

template <typename T>
class MyStack
{
private:
    MyArrayList<T> items;

public:
    MyStack() {}

    void push(const T& value)
    {
        items.pushBack(value);
    }

    T pop()
    {
        if (items.isEmpty())
        {
            throw std::out_of_range("MyStack is empty");
        }

        T value = items[items.size() - 1];
        items.removeAt(items.size() - 1);
        return value;
    }

    const T& top() const
    {
        if (items.isEmpty())
        {
            throw std::out_of_range("MyStack is empty");
        }

        return items[items.size() - 1];
    }

    bool isEmpty() const
    {
        return items.isEmpty();
    }

    std::size_t size() const
    {
        return items.size();
    }

    void clear()
    {
        items.clear();
    }
};

#endif