#include "Branch.h"

Branch::Branch()
    : name(""), parentName(""), forkCommitId(""), headCommitId("")
{
}

Branch::Branch(const string& branchName, const string& parent,
               const string& forkId, const string& headId)
    : name(branchName), parentName(parent), forkCommitId(forkId),
      headCommitId(headId)
{
}

string Branch::getName() const
{
    return name;
}

string Branch::getParentName() const
{
    return parentName;
}

string Branch::getForkCommitId() const
{
    return forkCommitId;
}

string Branch::getHeadCommitId() const
{
    return headCommitId;
}

void Branch::setName(const string& branchName)
{
    name = branchName;
}

void Branch::setParentName(const string& parent)
{
    parentName = parent;
}

void Branch::setForkCommitId(const string& forkId)
{
    forkCommitId = forkId;
}

void Branch::setHeadCommitId(const string& headId)
{
    headCommitId = headId;
}

bool Branch::addCommit(const string& commitId)
{
    if (commitId.empty())
    {
        return false;
    }

    commits.addLast(commitId);
    headCommitId = commitId;
    return true;
}

bool Branch::removeCommit(const string& commitId)
{
    return commits.removeValue(commitId);
}

int Branch::getCommitCount() const
{
    return static_cast<int>(commits.size());
}

bool Branch::hasCommits() const
{
    return !commits.isEmpty();
}

MyLinkedList<string>::Node* Branch::getFirstCommit() const
{
    return commits.getHead();
}

MyLinkedList<string>::Node* Branch::getLastCommit() const
{
    return commits.getTail();
}

bool Branch::isValid() const
{
    return !name.empty();
}
