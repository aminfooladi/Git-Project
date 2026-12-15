#ifndef REF_TABLE_H
#define REF_TABLE_H

#include <string>
#include "../DataStructures/MyHashMap.h"
using namespace std;

class RefTable
{
private:
    MyHashMap<string, string> references;

public:
    bool set(const string& branchName, const string& commitId);
    string* get(const string& branchName);
    const string* get(const string& branchName) const;
    bool contains(const string& branchName) const;
    bool remove(const string& branchName);
    int getSize() const;
    bool isEmpty() const;
    void clear();
};

#endif
