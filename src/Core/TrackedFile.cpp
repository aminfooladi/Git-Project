#include "TrackedFile.h"

TrackedFile::TrackedFile()
    : path(""), hash(""), sourceCommitId(""), hasPhysicalCopy(false)
{
}

TrackedFile::TrackedFile(const string& filePath, const string& fileHash,
                         const string& sourceId, bool physicalCopy)
    : path(filePath), hash(fileHash), sourceCommitId(sourceId),
      hasPhysicalCopy(physicalCopy)
{
}

string TrackedFile::getPath() const
{
    return path;
}

string TrackedFile::getHash() const
{
    return hash;
}

string TrackedFile::getSourceCommitId() const
{
    return sourceCommitId;
}

bool TrackedFile::hasCopy() const
{
    return hasPhysicalCopy;
}

void TrackedFile::setPath(const string& filePath)
{
    path = filePath;
}

void TrackedFile::setHash(const string& fileHash)
{
    hash = fileHash;
}

void TrackedFile::setPhysicalCopy()
{
    hasPhysicalCopy = true;
    sourceCommitId = "";
}

void TrackedFile::setSourceCommitId(const string& sourceId)
{
    sourceCommitId = sourceId;
    hasPhysicalCopy = false;
}

bool TrackedFile::isValid() const
{
    if (path.empty() || hash.empty())
    {
        return false;
    }

    if (hasPhysicalCopy)
    {
        return sourceCommitId.empty();
    }

    return !sourceCommitId.empty();
}
