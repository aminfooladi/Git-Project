#ifndef MY_AVL_TREE_H
#define MY_AVL_TREE_H

#include <algorithm>
#include <cstddef>
#include "MyArrayList.h"
#include <stdexcept>

template <typename K, typename V>
class AVLTree
{
private:
    struct Node
    {
        K key;
        V value;
        Node* left;
        Node* right;
        int height;
        Node(const K& k, const V& v)
            : key(k), value(v), left(nullptr), right(nullptr), height(1) {
        }
    };

    Node* root;
    std::size_t nodeCount;

    int heightOf(Node* node) const { return node == nullptr ? 0 : node->height; }
    int balanceOf(Node* node) const
    {
        return node == nullptr ? 0 : heightOf(node->left) - heightOf(node->right);
    }
    void updateHeight(Node* node)
    {
        if (node != nullptr)
            node->height = 1 + std::max(heightOf(node->left), heightOf(node->right));
    }

    Node* rotateRight(Node* top)
    {
        Node* newTop = top->left;
        Node* middle = newTop->right;
        newTop->right = top;
        top->left = middle;
        updateHeight(top);
        updateHeight(newTop);
        return newTop;
    }

    Node* rotateLeft(Node* top)
    {
        Node* newTop = top->right;
        Node* middle = newTop->left;
        newTop->left = top;
        top->right = middle;
        updateHeight(top);
        updateHeight(newTop);
        return newTop;
    }

    Node* rebalance(Node* node)
    {
        if (node == nullptr) return nullptr;
        updateHeight(node);
        int factor = balanceOf(node);

        if (factor > 1)
        {
            if (balanceOf(node->left) < 0) node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (factor < -1)
        {
            if (balanceOf(node->right) > 0) node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    Node* insertNode(Node* node, const K& key, const V& value, bool& inserted)
    {
        if (node == nullptr)
        {
            inserted = true;
            return new Node(key, value);
        }
        if (key < node->key) node->left = insertNode(node->left, key, value, inserted);
        else if (node->key < key) node->right = insertNode(node->right, key, value, inserted);
        else
        {
            node->value = value;
            return node;
        }
        return rebalance(node);
    }

    Node* minimum(Node* node) const
    {
        while (node->left != nullptr) node = node->left;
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
            if (node->left == nullptr || node->right == nullptr)
            {
                Node* child = node->left != nullptr ? node->left : node->right;
                delete node;
                return child;
            }

            Node* successor = minimum(node->right);
            node->key = successor->key;
            node->value = successor->value;
            bool successorRemoved = false;
            node->right = removeNode(node->right, successor->key, successorRemoved);
        }
        return rebalance(node);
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

    void destroy(Node* node)
    {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void copyNodes(const Node* node)
    {
        if (node == nullptr) return;
        insert(node->key, node->value);
        copyNodes(node->left);
        copyNodes(node->right);
    }

    void collectKeysInOrder(const Node* node, MyArrayList<K>& keys) const
    {
        if (node == nullptr) return;
        collectKeysInOrder(node->left, keys);
        keys.pushBack(node->key);
        collectKeysInOrder(node->right, keys);
    }

public:
    AVLTree() : root(nullptr), nodeCount(0) {}

    AVLTree(const AVLTree& other) : root(nullptr), nodeCount(0)
    {
        copyNodes(other.root);
    }

    AVLTree& operator=(const AVLTree& other)
    {
        if (this == &other) return *this;
        clear();
        copyNodes(other.root);
        return *this;
    }

    ~AVLTree() { clear(); }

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
    int getHeight() const { return heightOf(root); }

    MyArrayList<K> getKeysInOrder() const
    {
        MyArrayList<K> keys;
        collectKeysInOrder(root, keys);
        return keys;
    }

    int getBalanceFactor(const K& key) const
    {
        Node* node = findNode(root, key);
        if (node == nullptr) throw std::out_of_range("AVLTree key not found");
        return balanceOf(node);
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
        nodeCount = 0;
    }
};

#endif
