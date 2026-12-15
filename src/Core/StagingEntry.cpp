#include "StagingEntry.h"

StagingEntry::StagingEntry()
    : path(""), changeType(""), hash("")
{
}

StagingEntry::StagingEntry(const string& filePath, const string& type,
                           const string& fileHash)
    : path(filePath), changeType(type), hash(fileHash)
{
}

string StagingEntry::getPath() const
{
    return path;
}

string StagingEntry::getChangeType() const
{
    return changeType;
}

string StagingEntry::getHash() const
{
    return hash;
}

void StagingEntry::setPath(const string& filePath)
{
    path = filePath;
}

void StagingEntry::setHash(const string& fileHash)
{
    hash = fileHash;
}

bool StagingEntry::setChangeType(const string& type)
{
    if (type != "ADDED" && type != "MODIFIED" && type != "DELETED")
    {
        return false;
    }

    changeType = type;
    return true;
}

bool StagingEntry::isValid() const
{
    if (path.empty())
    {
        return false;
    }

    if (changeType != "ADDED" && changeType != "MODIFIED" && changeType != "DELETED")
    {
        return false;
    }

    if (changeType == "DELETED")
    {
        return true;
    }

    return !hash.empty();
}
