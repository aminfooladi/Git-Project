#ifndef MERKLE_TREE_H
#define MERKLE_TREE_H

#include <string>
#include "../DataStructures/MyArrayList.h"
using namespace std;

class MerkleTree
{
private:
    struct Node
    {
        string hash;
        Node* left;
        Node* right;

        Node(const string& h) : hash(h), left(nullptr), right(nullptr) {}
    };

    Node* root;
    size_t blockCount;
    size_t blockSize;

    Node* build(const MyArrayList<string>& leafHashes);
    void destroy(Node* node);
    void collectChangedBlocks(Node* node, const MyArrayList<string>& oldLeafHashes,
        const MyArrayList<string>& newLeafHashes,
        size_t startIndex, size_t endIndex,
        MyArrayList<size_t>& changedIndices) const;

public:
    MerkleTree();
    ~MerkleTree();

    void buildFromContent(const string& content, size_t blockSize);
    string getRootHash() const;
    size_t getBlockCount() const;
    size_t getBlockSize() const;

    MyArrayList<size_t> getChangedBlocks(const string& oldContent,
        const string& newContent) const;
    void clear();
};

#endif