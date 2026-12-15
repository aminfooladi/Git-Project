#include "RefTable.h"

bool RefTable::set(const string& branchName, const string& commitId)
{
    if (branchName.empty() || commitId.empty())
    {
        return false;
    }

    references.insert(branchName, commitId);
    return true;
}

string* RefTable::get(const string& branchName)
{
    return references.get(branchName);
}

const string* RefTable::get(const string& branchName) const
{
    return references.get(branchName);
}

bool RefTable::contains(const string& branchName) const
{
    return references.contains(branchName);
}

bool RefTable::remove(const string& branchName)
{
    return references.remove(branchName);
}

int RefTable::getSize() const
{
    return static_cast<int>(references.size());
}

bool RefTable::isEmpty() const
{
    return references.isEmpty();
}

void RefTable::clear()
{
    references.clear();
}
