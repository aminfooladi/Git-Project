#include "Conflict.h"

Conflict::Conflict()
    : filePath(""), baseHash(""), oursHash(""), theirsHash(""),
      conflictType(""), resolved(false), resolution("")
{
}

Conflict::Conflict(const string& path, const string& base, const string& ours,
                   const string& theirs, const string& type)
    : filePath(path), baseHash(base), oursHash(ours), theirsHash(theirs),
      conflictType(type), resolved(false), resolution("")
{
}

string Conflict::getFilePath() const
{
    return filePath;
}

string Conflict::getBaseHash() const
{
    return baseHash;
}

string Conflict::getOursHash() const
{
    return oursHash;
}

string Conflict::getTheirsHash() const
{
    return theirsHash;
}

string Conflict::getConflictType() const
{
    return conflictType;
}

bool Conflict::isResolved() const
{
    return resolved;
}

string Conflict::getResolution() const
{
    return resolution;
}

bool Conflict::setResolved(const string& selectedResolution)
{
    if (selectedResolution != "ours" && selectedResolution != "theirs" &&
        selectedResolution != "manual")
    {
        return false;
    }

    resolution = selectedResolution;
    resolved = true;
    return true;
}

bool Conflict::isValid() const
{
    return !filePath.empty() && !conflictType.empty();
}
