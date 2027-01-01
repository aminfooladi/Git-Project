#ifndef MY_HASH_MAP_H
#define MY_HASH_MAP_H

#include <cstddef>
#include <string>
#include <stdexcept>
#include "MyLinkedList.h"
#include "MyArrayList.h"

template <typename K, typename V>
class MyHashMap
{
private:
    struct Entry
    {
        K key;
        V value;

        Entry(const K& k, const V& v) : key(k), value(v) {}
    };

    MyLinkedList<Entry>* buckets;
    std::size_t bucketCount;
    std::size_t elementCount;

    static bool isPrime(std::size_t number)
    {
        if (number < 2) return false;
        if (number % 2 == 0) return number == 2;
        for (std::size_t i = 3; i <= number / i; i += 2)
        {
            if (number % i == 0) return false;
        }
        return true;
    }

    static std::size_t nextPrime(std::size_t number)
    {
        if (number < 5) number = 5;
        while (!isPrime(number)) ++number;
        return number;
    }

    std::size_t hashCode(const K& key) const
    {
        const std::string text = std::string(key);
        const std::size_t base = 33;
        std::size_t hash = 0;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            hash = hash * base + static_cast<unsigned char>(text[i]);
        }
        return hash;
    }

    std::size_t indexFor(const K& key) const
    {
        return hashCode(key) % bucketCount;
    }

    void rehash(std::size_t newBucketCount)
    {
        newBucketCount = nextPrime(newBucketCount);
        MyLinkedList<Entry>* oldBuckets = buckets;
        std::size_t oldCount = bucketCount;

        buckets = new MyLinkedList<Entry>[newBucketCount];
        bucketCount = newBucketCount;
        elementCount = 0;

        for (std::size_t i = 0; i < oldCount; ++i)
        {
            typename MyLinkedList<Entry>::Node* current = oldBuckets[i].getHead();
            while (current != nullptr)
            {
                insert(current->data.key, current->data.value);
                current = current->next;
            }
        }
        delete[] oldBuckets;
    }

public:
    explicit MyHashMap(std::size_t initialCapacity = 11)
        : bucketCount(nextPrime(initialCapacity)), elementCount(0)
    {
        buckets = new MyLinkedList<Entry>[bucketCount];
    }

    MyHashMap(const MyHashMap& other)
        : buckets(new MyLinkedList<Entry>[other.bucketCount]),
          bucketCount(other.bucketCount), elementCount(0)
    {
        for (std::size_t i = 0; i < bucketCount; ++i)
        {
            typename MyLinkedList<Entry>::Node* current = other.buckets[i].getHead();
            while (current != nullptr)
            {
                buckets[i].addLast(current->data);
                ++elementCount;
                current = current->next;
            }
        }
    }

    MyHashMap& operator=(const MyHashMap& other)
    {
        if (this == &other) return *this;
        MyLinkedList<Entry>* newBuckets = new MyLinkedList<Entry>[other.bucketCount];
        std::size_t newCount = 0;
        for (std::size_t i = 0; i < other.bucketCount; ++i)
        {
            typename MyLinkedList<Entry>::Node* current = other.buckets[i].getHead();
            while (current != nullptr)
            {
                newBuckets[i].addLast(current->data);
                ++newCount;
                current = current->next;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        bucketCount = other.bucketCount;
        elementCount = newCount;
        return *this;
    }

    ~MyHashMap() { delete[] buckets; }

    bool insert(const K& key, const V& value)
    {
        std::size_t index = indexFor(key);
        typename MyLinkedList<Entry>::Node* current = buckets[index].getHead();
        while (current != nullptr)
        {
            if (current->data.key == key)
            {
                current->data.value = value;
                return false;
            }
            current = current->next;
        }

        buckets[index].addLast(Entry(key, value));
        ++elementCount;
        if (elementCount > bucketCount) rehash(bucketCount * 2);
        return true;
    }

    bool put(const K& key, const V& value) { return insert(key, value); }

    bool contains(const K& key) const { return get(key) != nullptr; }

    V* get(const K& key)
    {
        std::size_t index = indexFor(key);
        typename MyLinkedList<Entry>::Node* current = buckets[index].getHead();
        while (current != nullptr)
        {
            if (current->data.key == key) return &current->data.value;
            current = current->next;
        }
        return nullptr;
    }

    const V* get(const K& key) const
    {
        std::size_t index = indexFor(key);
        typename MyLinkedList<Entry>::Node* current = buckets[index].getHead();
        while (current != nullptr)
        {
            if (current->data.key == key) return &current->data.value;
            current = current->next;
        }
        return nullptr;
    }

    V& at(const K& key)
    {
        V* value = get(key);
        if (value == nullptr) throw std::out_of_range("MyHashMap key not found");
        return *value;
    }

    bool remove(const K& key)
    {
        std::size_t index = indexFor(key);
        typename MyLinkedList<Entry>::Node* current = buckets[index].getHead();
        std::size_t position = 0;
        while (current != nullptr)
        {
            if (current->data.key == key)
            {
                buckets[index].removeAt(position);
                --elementCount;
                return true;
            }
            current = current->next;
            ++position;
        }
        return false;
    }

    std::size_t size() const { return elementCount; }
    std::size_t capacity() const { return bucketCount; }
    double loadFactor() const
    {
        return static_cast<double>(elementCount) / static_cast<double>(bucketCount);
    }
    bool isEmpty() const { return elementCount == 0; }

    void clear()
    {
        for (std::size_t i = 0; i < bucketCount; ++i) buckets[i].clear();
        elementCount = 0;
    }


    MyArrayList<K> getKeysInOrder() const
    {
        MyArrayList<K> keys;

        for (std::size_t i = 0; i < bucketCount; ++i)
        {
            typename MyLinkedList<Entry>::Node* current = buckets[i].getHead();

            while (current != nullptr)
            {
                keys.pushBack(current->data.key);
                current = current->next;
            }
        }

        return keys;
    }
};

#endif
