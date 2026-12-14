#ifndef BRANCH_TREE_H
#define BRANCH_TREE_H

#include <cstddef>
#include <string>
#include "MyLinkedList.h"
#include "MyArrayList.h"

class BranchTree
{
public:
    struct BranchNode
    {
        std::string name;
        std::string parentName;
        std::string forkCommitId;
        std::string headCommitId;
        MyLinkedList<std::string> commits;
        BranchNode* firstChild;
        BranchNode* nextSibling;

        BranchNode(const std::string& branchName,
                   const std::string& parent,
                   const std::string& forkId,
                   const std::string& headId)
            : name(branchName), parentName(parent), forkCommitId(forkId),
              headCommitId(headId), firstChild(nullptr), nextSibling(nullptr) {}
    };

private:
    BranchNode* root;
    std::size_t branchCount;

    BranchNode* findInSiblings(BranchNode* node, const std::string& name) const
    {
        while (node != nullptr)
        {
            if (node->name == name) return node;
            BranchNode* found = findInSiblings(node->firstChild, name);
            if (found != nullptr) return found;
            node = node->nextSibling;
        }
        return nullptr;
    }

    void destroySiblings(BranchNode* node)
    {
        while (node != nullptr)
        {
            BranchNode* next = node->nextSibling;
            destroySiblings(node->firstChild);
            delete node;
            node = next;
        }
    }

    BranchNode* cloneSiblings(const BranchNode* source, BranchNode* parent)
    {
        if (source == nullptr) return nullptr;
        BranchNode* first = nullptr;
        BranchNode* last = nullptr;
        while (source != nullptr)
        {
            BranchNode* copy = new BranchNode(source->name, source->parentName,
                                               source->forkCommitId, source->headCommitId);
            copy->commits = source->commits;
            if (first == nullptr) first = copy;
            else last->nextSibling = copy;
            last = copy;
            copy->firstChild = cloneSiblings(source->firstChild, copy);
            source = source->nextSibling;
        }
        (void)parent;
        return first;
    }

    void collectNames(BranchNode* node, MyArrayList<std::string>& output) const
    {
        while (node != nullptr)
        {
            output.pushBack(node->name);
            collectNames(node->firstChild, output);
            node = node->nextSibling;
        }
    }

public:
    BranchTree() : root(nullptr), branchCount(0) {}

    BranchTree(const BranchTree& other) : root(nullptr), branchCount(other.branchCount)
    {
        if (other.root != nullptr)
        {
            root = new BranchNode(other.root->name, other.root->parentName,
                                  other.root->forkCommitId, other.root->headCommitId);
            root->commits = other.root->commits;
            root->firstChild = cloneSiblings(other.root->firstChild, root);
        }
    }

    BranchTree& operator=(const BranchTree& other)
    {
        if (this == &other) return *this;
        clear();
        branchCount = other.branchCount;
        if (other.root != nullptr)
        {
            root = new BranchNode(other.root->name, other.root->parentName,
                                  other.root->forkCommitId, other.root->headCommitId);
            root->commits = other.root->commits;
            root->firstChild = cloneSiblings(other.root->firstChild, root);
        }
        return *this;
    }

    ~BranchTree() { clear(); }

    bool createRoot(const std::string& name, const std::string& initialCommitId = "")
    {
        if (root != nullptr || name.empty()) return false;
        root = new BranchNode(name, "", "", initialCommitId);
        branchCount = 1;
        return true;
    }

    bool createBranch(const std::string& name,
                      const std::string& parentName,
                      const std::string& forkCommitId)
    {
        if (name.empty() || find(name) != nullptr) return false;
        BranchNode* parent = find(parentName);
        if (parent == nullptr) return false;

        BranchNode* child = new BranchNode(name, parentName, forkCommitId, forkCommitId);
        child->nextSibling = parent->firstChild;
        parent->firstChild = child;
        ++branchCount;
        return true;
    }

    BranchNode* find(const std::string& name) const
    {
        return findInSiblings(root, name);
    }

    bool updateHead(const std::string& branchName, const std::string& commitId)
    {
        BranchNode* branch = find(branchName);
        if (branch == nullptr) return false;
        branch->headCommitId = commitId;
        return true;
    }

    bool addCommit(const std::string& branchName, const std::string& commitId)
    {
        BranchNode* branch = find(branchName);
        if (branch == nullptr || commitId.empty()) return false;
        branch->commits.addLast(commitId);
        branch->headCommitId = commitId;
        return true;
    }

    std::size_t size() const { return branchCount; }
    bool isEmpty() const { return root == nullptr; }

    MyArrayList<std::string> getBranchNames() const
    {
        MyArrayList<std::string> names;
        collectNames(root, names);
        return names;
    }

    BranchNode* getRoot() const { return root; }

    void clear()
    {
        if (root != nullptr)
        {
            destroySiblings(root->firstChild);
            delete root;
            root = nullptr;
        }
        branchCount = 0;
    }
};

#endif
