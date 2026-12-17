#ifndef STAGING_AREA_H
#define STAGING_AREA_H

#include <string>
#include "../DataStructures/AVLTree.h"
#include "StagingEntry.h"
using namespace std;

class StagingArea
{
private:
    AVLTree<string, StagingEntry> entries;

public:
    bool add(const StagingEntry& entry);
    bool remove(const string& path);
    StagingEntry* find(const string& path);
    const StagingEntry* find(const string& path) const;
    bool contains(const string& path) const;
    int getSize() const;
    bool isEmpty() const;
    void clear();
    MyArrayList<string> getPathsInOrder() const;
};

#endif
