#ifndef MY_BST_H
#define MY_BST_H

#include <cstddef>
#include "MyArrayList.h"

template <typename K, typename V>
class BST
{
private:
    struct Node
    {
        K key;
        V value;
        Node* left;
        Node* right;
        Node(const K& k, const V& v)
            : key(k), value(v), left(nullptr), right(nullptr) {
        }
    };

    Node* root;
    std::size_t nodeCount;

    Node* insertNode(Node* node, const K& key, const V& value, bool& inserted)
    {
        if (node == nullptr)
        {
            inserted = true;
            return new Node(key, value);
        }
        if (key < node->key) node->left = insertNode(node->left, key, value, inserted);
        else if (node->key < key) node->right = insertNode(node->right, key, value, inserted);
        else node->value = value;
        return node;
    }

    Node* findNode(Node* node, const K& key) const
    {
        while (node != nullptr)
        {
            if (key < node->key) node = node->left;
            else if (node->key < key) node = node->right;
            else return node;
        }
        return nullptr;
    }

    Node* minimum(Node* node) const
    {
        while (node != nullptr && node->left != nullptr) node = node->left;
        return node;
    }

    Node* removeNode(Node* node, const K& key, bool& removed)
    {
        if (node == nullptr) return nullptr;
        if (key < node->key) node->left = removeNode(node->left, key, removed);
        else if (node->key < key) node->right = removeNode(node->right, key, removed);
        else
        {
            removed = true;
            if (node->left == nullptr)
            {
                Node* replacement = node->right;
                delete node;
                return replacement;
            }
            if (node->right == nullptr)
            {
                Node* replacement = node->left;
                delete node;
                return replacement;
            }

            Node* successor = minimum(node->right);
            node->key = successor->key;
            node->value = successor->value;
            bool successorRemoved = false;
            node->right = removeNode(node->right, successor->key, successorRemoved);
        }
        return node;
    }

    void destroy(Node* node)
    {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void copyInOrder(const Node* node)
    {
        if (node == nullptr) return;
        copyInOrder(node->left);
        insert(node->key, node->value);
        copyInOrder(node->right);
    }

    void collectKeysInOrder(const Node* node, MyArrayList<K>& keys) const
    {
        if (node == nullptr) return;
        collectKeysInOrder(node->left, keys);
        keys.pushBack(node->key);
        collectKeysInOrder(node->right, keys);
    }

public:
    BST() : root(nullptr), nodeCount(0) {}

    BST(const BST& other) : root(nullptr), nodeCount(0)
    {
        copyInOrder(other.root);
    }

    BST& operator=(const BST& other)
    {
        if (this == &other) return *this;
        clear();
        copyInOrder(other.root);
        return *this;
    }

    ~BST() { clear(); }

    bool insert(const K& key, const V& value)
    {
        bool inserted = false;
        root = insertNode(root, key, value, inserted);
        if (inserted) ++nodeCount;
        return inserted;
    }

    V* find(const K& key)
    {
        Node* node = findNode(root, key);
        return node == nullptr ? nullptr : &node->value;
    }

    const V* find(const K& key) const
    {
        Node* node = findNode(root, key);
        return node == nullptr ? nullptr : &node->value;
    }

    bool contains(const K& key) const { return findNode(root, key) != nullptr; }

    bool remove(const K& key)
    {
        bool removed = false;
        root = removeNode(root, key, removed);
        if (removed) --nodeCount;
        return removed;
    }

    std::size_t size() const { return nodeCount; }
    bool isEmpty() const { return root == nullptr; }

    MyArrayList<K> getKeysInOrder() const
    {
        MyArrayList<K> keys;
        collectKeysInOrder(root, keys);
        return keys;
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
        nodeCount = 0;
    }
};

#endif
