#include "MyTrie.h"
#include <cctype>

MyTrie::MyTrie()
    : root(new TrieNode())
{
}

MyTrie::~MyTrie()
{
    clear();
}

void MyTrie::destroy(TrieNode* node)
{
    if (node == nullptr)
    {
        return;
    }

    MyArrayList<string> keys = node->children.getKeysInOrder();

    for (size_t i = 0; i < keys.size(); ++i)
    {
        TrieNode** child = node->children.get(keys[i]);

        if (child != nullptr)
        {
            destroy(*child);
        }
    }

    delete node;
}

void MyTrie::clear()
{
    destroy(root);
    root = new TrieNode();
}

void MyTrie::insert(const string& word, const string& commitId)
{
    TrieNode* current = root;

    for (size_t i = 0; i < word.size(); ++i)
    {
        char ch = static_cast<char>(tolower(static_cast<unsigned char>(word[i])));
        string key(1, ch);

        TrieNode** child = current->children.get(key);

        if (child == nullptr)
        {
            TrieNode* newChild = new TrieNode();
            current->children.insert(key, newChild);
            current = newChild;
        }
        else
        {
            current = *child;
        }
    }

    current->isEndOfWord = true;
    current->commitIds.pushBack(commitId);
}

MyTrie::TrieNode* MyTrie::findNode(const string& word) const
{
    TrieNode* current = root;

    for (size_t i = 0; i < word.size(); ++i)
    {
        char ch = static_cast<char>(tolower(static_cast<unsigned char>(word[i])));
        string key(1, ch);

        TrieNode** child = current->children.get(key);

        if (child == nullptr)
        {
            return nullptr;
        }

        current = *child;
    }

    return current;
}

void MyTrie::collectCommitIds(TrieNode* node, MyArrayList<string>& result) const
{
    if (node == nullptr)
    {
        return;
    }

    if (node->isEndOfWord)
    {
        for (size_t i = 0; i < node->commitIds.size(); ++i)
        {
            result.pushBack(node->commitIds[i]);
        }
    }

    MyArrayList<string> keys = node->children.getKeysInOrder();

    for (size_t i = 0; i < keys.size(); ++i)
    {
        TrieNode** child = node->children.get(keys[i]);

        if (child != nullptr)
        {
            collectCommitIds(*child, result);
        }
    }
}

MyArrayList<string> MyTrie::searchPrefix(const string& prefix) const
{
    MyArrayList<string> result;
    TrieNode* node = findNode(prefix);

    if (node == nullptr)
    {
        return result;
    }

    collectCommitIds(node, result);
    return result;
}

bool MyTrie::contains(const string& word) const
{
    TrieNode* node = findNode(word);
    return node != nullptr && node->isEndOfWord;
}