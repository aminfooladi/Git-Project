#ifndef MY_TRIE_H
#define MY_TRIE_H

#include <string>
#include "MyArrayList.h"
#include "MyHashMap.h"
using namespace std;

class MyTrie
{
private:
    struct TrieNode
    {
        MyHashMap<string, TrieNode*> children;
        bool isEndOfWord;
        MyArrayList<string> commitIds;

        TrieNode()
            : isEndOfWord(false)
        {
        }
    };

    TrieNode* root;

    TrieNode* findNode(const string& word) const;
    void collectCommitIds(TrieNode* node, MyArrayList<string>& result) const;
    void destroy(TrieNode* node);

public:
    MyTrie();
    ~MyTrie();

    void insert(const string& word, const string& commitId);
    MyArrayList<string> searchPrefix(const string& prefix) const;
    bool contains(const string& word) const;
    void clear();
};

#endif