#include "MerkleTree.h"
#include "Hasher.h"
#include <cmath>

MerkleTree::MerkleTree()
    : root(nullptr), blockCount(0), blockSize(0)
{
}

MerkleTree::~MerkleTree()
{
    clear();
}

void MerkleTree::destroy(Node* node)
{
    if (node == nullptr)
    {
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

void MerkleTree::clear()
{
    destroy(root);
    root = nullptr;
    blockCount = 0;
    blockSize = 0;
}

MerkleTree::Node* MerkleTree::build(const MyArrayList<string>& leafHashes)
{
    if (leafHashes.isEmpty())
    {
        return new Node(Hasher::hashBlob(""));
    }

    MyArrayList<Node*> currentLevel;

    for (size_t i = 0; i < leafHashes.size(); ++i)
    {
        currentLevel.pushBack(new Node(leafHashes[i]));
    }

    while (currentLevel.size() > 1)
    {
        MyArrayList<Node*> nextLevel;

        for (size_t i = 0; i < currentLevel.size(); i += 2)
        {
            Node* left = currentLevel[i];
            Node* right = (i + 1 < currentLevel.size())
                ? currentLevel[i + 1]
                : new Node(currentLevel[i]->hash);

            string combined = left->hash + right->hash;
            string parentHash = Hasher::hashBlob(combined);

            Node* parent = new Node(parentHash);
            parent->left = left;
            parent->right = right;
            nextLevel.pushBack(parent);
        }

        currentLevel = nextLevel;
    }

    return currentLevel[0];
}

void MerkleTree::buildFromContent(const string& content, size_t blockSize)
{
    clear();

    if (blockSize == 0)
    {
        blockSize = 1024;
    }

    this->blockSize = blockSize;

    MyArrayList<string> leafHashes;

    for (size_t i = 0; i < content.size(); i += blockSize)
    {
        size_t length = min(blockSize, content.size() - i);
        string block = content.substr(i, length);
        leafHashes.pushBack(Hasher::hashBlob(block));
    }

    blockCount = leafHashes.size();
    root = build(leafHashes);
}

string MerkleTree::getRootHash() const
{
    if (root == nullptr)
    {
        return "";
    }

    return root->hash;
}

size_t MerkleTree::getBlockCount() const
{
    return blockCount;
}

size_t MerkleTree::getBlockSize() const
{
    return blockSize;
}

void MerkleTree::collectChangedBlocks(Node* node,
    const MyArrayList<string>& oldLeafHashes,
    const MyArrayList<string>& newLeafHashes,
    size_t startIndex,
    size_t endIndex,
    MyArrayList<size_t>& changedIndices) const
{
    if (node == nullptr || startIndex >= endIndex)
    {
        return;
    }

    if (startIndex + 1 == endIndex)
    {
        if (startIndex >= oldLeafHashes.size() ||
            startIndex >= newLeafHashes.size() ||
            oldLeafHashes[startIndex] != newLeafHashes[startIndex])
        {
            changedIndices.pushBack(startIndex);
        }

        return;
    }

    size_t mid = startIndex + (endIndex - startIndex) / 2;

    collectChangedBlocks(node->left, oldLeafHashes, newLeafHashes,
        startIndex, mid, changedIndices);
    collectChangedBlocks(node->right, oldLeafHashes, newLeafHashes,
        mid, endIndex, changedIndices);
}

MyArrayList<size_t> MerkleTree::getChangedBlocks(const string& oldContent,
    const string& newContent) const
{
    MyArrayList<size_t> changedIndices;

    size_t maxBlocks = (max(oldContent.size(), newContent.size()) + blockSize - 1) / blockSize;

    MyArrayList<string> oldLeafHashes;
    MyArrayList<string> newLeafHashes;

    for (size_t i = 0; i < maxBlocks; ++i)
    {
        size_t oldStart = i * blockSize;
        size_t newStart = i * blockSize;

        string oldBlock = (oldStart < oldContent.size())
            ? oldContent.substr(oldStart, min(blockSize, oldContent.size() - oldStart))
            : "";
        string newBlock = (newStart < newContent.size())
            ? newContent.substr(newStart, min(blockSize, newContent.size() - newStart))
            : "";

        oldLeafHashes.pushBack(Hasher::hashBlob(oldBlock));
        newLeafHashes.pushBack(Hasher::hashBlob(newBlock));
    }

    MerkleTree oldTree;
    oldTree.buildFromContent(oldContent, blockSize);

    collectChangedBlocks(oldTree.root, oldLeafHashes, newLeafHashes,
        0, maxBlocks, changedIndices);

    return changedIndices;
}