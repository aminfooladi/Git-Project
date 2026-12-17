#ifndef MERGE_STATE_H
#define MERGE_STATE_H

#include <string>
#include "../DataStructures/MyLinkedList.h"
#include "Conflict.h"
using namespace std;

class MergeState
{
private:
    string sourceBranch;
    string baseCommitId;
    string sourceHeadCommitId;
    MyLinkedList<Conflict> conflicts;
    bool active;

public:
    MergeState();
    MergeState(const string& source, const string& base, const string& sourceHead);

    string getSourceBranch() const;
    string getBaseCommitId() const;
    string getSourceHeadCommitId() const;
    bool isActive() const;

    void setSourceBranch(const string& source);
    void setBaseCommitId(const string& base);
    void setSourceHeadCommitId(const string& sourceHead);
    void start(const string& source, const string& base, const string& sourceHead);

    bool addConflict(const Conflict& conflict);
    Conflict* findConflict(const string& filePath);
    const Conflict* findConflict(const string& filePath) const;
    bool removeConflict(const string& filePath);
    int getConflictCount() const;
    bool hasConflicts() const;
    MyLinkedList<Conflict>::Node* getFirstConflict() const;
    bool areAllResolved() const;
    void finish();
};

#endif
