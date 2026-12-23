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

    for (int i = 0; i < 26; ++i)
    {
        destroy(node->children[i]);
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

        if (ch < 'a' || ch > 'z')
        {
            continue;
        }

        int index = ch - 'a';

        if (current->children[index] == nullptr)
        {
            current->children[index] = new TrieNode();
        }

        current = current->children[index];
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

        if (ch < 'a' || ch > 'z')
        {
            return nullptr;
        }

        int index = ch - 'a';

        if (current->children[index] == nullptr)
        {
            return nullptr;
        }

        current = current->children[index];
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

    for (int i = 0; i < 26; ++i)
    {
        collectCommitIds(node->children[i], result);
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