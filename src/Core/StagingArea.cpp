#include "StagingArea.h"

bool StagingArea::add(const StagingEntry& entry)
{
    if (!entry.isValid()) return false;
    entries.insert(entry.getPath(), entry);
    return true;
}

bool StagingArea::remove(const string& path)
{
    return entries.remove(path);
}

StagingEntry* StagingArea::find(const string& path)
{
    return entries.find(path);
}

const StagingEntry* StagingArea::find(const string& path) const
{
    return entries.find(path);
}

bool StagingArea::contains(const string& path) const
{
    return entries.contains(path);
}

int StagingArea::getSize() const
{
    return static_cast<int>(entries.size());
}

bool StagingArea::isEmpty() const
{
    return entries.isEmpty();
}

void StagingArea::clear()
{
    entries.clear();
}

MyArrayList<string> StagingArea::getPathsInOrder() const
{
    return entries.getKeysInOrder();
}
