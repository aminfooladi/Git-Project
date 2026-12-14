#ifndef MY_LINKED_LIST_H
#define MY_LINKED_LIST_H

#include <cstddef>
#include <stdexcept>

template <typename T>
class MyLinkedList
{
public:
    struct Node
    {
        T data;
        Node* previous;
        Node* next;

        explicit Node(const T& value)
            : data(value), previous(nullptr), next(nullptr) {}
    };

private:
    Node* head;
    Node* tail;
    std::size_t currentSize;

public:
    MyLinkedList() : head(nullptr), tail(nullptr), currentSize(0) {}

    MyLinkedList(const MyLinkedList& other) : MyLinkedList()
    {
        for (Node* current = other.head; current != nullptr; current = current->next)
        {
            addLast(current->data);
        }
    }

    MyLinkedList& operator=(const MyLinkedList& other)
    {
        if (this == &other) return *this;
        clear();

        for (Node* current = other.head; current != nullptr; current = current->next)
        {
            addLast(current->data);
        }
        return *this;
    }

    ~MyLinkedList() { clear(); }

    void addFirst(const T& value)
    {
        Node* node = new Node(value);
        node->next = head;

        if (head != nullptr) head->previous = node;
        else tail = node;

        head = node;
        currentSize++;
    }

    void addLast(const T& value)
    {
        Node* node = new Node(value);
        node->previous = tail;

        if (tail != nullptr) tail->next = node;
        else head = node;

        tail = node;
        currentSize++;
    }

    void insertAt(std::size_t index, const T& value)
    {
        if (index > currentSize) throw std::out_of_range("MyLinkedList index out of range");
        if (index == 0) { addFirst(value); return; }
        if (index == currentSize) { addLast(value); return; }

        Node* current = nodeAt(index);
        Node* node = new Node(value);

        node->previous = current->previous;
        node->next = current;
        current->previous->next = node;
        current->previous = node;
        currentSize++;
    }

    T removeFirst()
    {
        if (isEmpty()) throw std::out_of_range("MyLinkedList is empty");

        Node* old = head;
        T value = old->data;
        head = head->next;

        if (head != nullptr) head->previous = nullptr;
        else tail = nullptr;

        delete old;
        currentSize--;
        return value;
    }

    T removeLast()
    {
        if (isEmpty()) throw std::out_of_range("MyLinkedList is empty");

        Node* old = tail;
        T value = old->data;
        tail = tail->previous;

        if (tail != nullptr) tail->next = nullptr;
        else head = nullptr;

        delete old;
        currentSize--;
        return value;
    }

    T removeAt(std::size_t index)
    {
        if (index >= currentSize) throw std::out_of_range("MyLinkedList index out of range");
        if (index == 0) return removeFirst();
        if (index + 1 == currentSize) return removeLast();

        Node* current = nodeAt(index);
        T value = current->data;
        current->previous->next = current->next;
        current->next->previous = current->previous;
        delete current;
        currentSize--;
        return value;
    }

    bool removeValue(const T& value)
    {
        Node* current = head;

        while (current != nullptr)
        {
            if (current->data == value)
            {
                if (current == head) removeFirst();
                else if (current == tail) removeLast();
                else
                {
                    current->previous->next = current->next;
                    current->next->previous = current->previous;
                    delete current;
                    currentSize--;
                }
                return true;
            }
            current = current->next;
        }
        return false;
    }

    T& at(std::size_t index) { return nodeAt(index)->data; }
    const T& at(std::size_t index) const { return nodeAt(index)->data; }

    Node* getHead() const { return head; }
    Node* getTail() const { return tail; }
    std::size_t size() const { return currentSize; }
    bool isEmpty() const { return currentSize == 0; }

    void clear()
    {
        Node* current = head;

        while (current != nullptr)
        {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }

        head = nullptr;
        tail = nullptr;
        currentSize = 0;
    }

private:
    Node* nodeAt(std::size_t index) const
    {
        if (index >= currentSize) throw std::out_of_range("MyLinkedList index out of range");

        if (index < currentSize / 2)
        {
            Node* current = head;
            for (std::size_t i = 0; i < index; i++) current = current->next;
            return current;
        }

        Node* current = tail;
        for (std::size_t i = currentSize - 1; i > index; i--) current = current->previous;
        return current;
    }
};

#endif
