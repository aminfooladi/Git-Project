#ifndef MY_TRIE_H
#define MY_TRIE_H

#include <string>
#include "MyArrayList.h"
using namespace std;

class MyTrie
{
private:
    struct TrieNode
    {
        TrieNode* children[26];
        bool isEndOfWord;
        MyArrayList<string> commitIds;

        TrieNode()
            : isEndOfWord(false)
        {
            for (int i = 0; i < 26; ++i)
            {
                children[i] = nullptr;
            }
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