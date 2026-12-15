#ifndef BRANCH_H
#define BRANCH_H

#include <string>
#include "../DataStructures/MyLinkedList.h"
using namespace std;

class Branch
{
private:
    string name;
    string parentName;
    string forkCommitId;
    string headCommitId;
    MyLinkedList<string> commits;

public:
    Branch();
    Branch(const string& branchName, const string& parent,
           const string& forkId, const string& headId);

    string getName() const;
    string getParentName() const;
    string getForkCommitId() const;
    string getHeadCommitId() const;

    void setName(const string& branchName);
    void setParentName(const string& parent);
    void setForkCommitId(const string& forkId);
    void setHeadCommitId(const string& headId);

    bool addCommit(const string& commitId);
    bool removeCommit(const string& commitId);
    int getCommitCount() const;
    bool hasCommits() const;
    MyLinkedList<string>::Node* getFirstCommit() const;
    MyLinkedList<string>::Node* getLastCommit() const;

    bool isValid() const;
};

#endif
