#include "MergeState.h"

MergeState::MergeState()
    : sourceBranch(""), baseCommitId(""), sourceHeadCommitId(""), active(false)
{
}

MergeState::MergeState(const string& source, const string& base,
                       const string& sourceHead)
    : sourceBranch(source), baseCommitId(base),
      sourceHeadCommitId(sourceHead), active(true)
{
}

string MergeState::getSourceBranch() const
{
    return sourceBranch;
}

string MergeState::getBaseCommitId() const
{
    return baseCommitId;
}

string MergeState::getSourceHeadCommitId() const
{
    return sourceHeadCommitId;
}

bool MergeState::isActive() const
{
    return active;
}

void MergeState::setSourceBranch(const string& source)
{
    sourceBranch = source;
}

void MergeState::setBaseCommitId(const string& base)
{
    baseCommitId = base;
}

void MergeState::setSourceHeadCommitId(const string& sourceHead)
{
    sourceHeadCommitId = sourceHead;
}

void MergeState::start(const string& source, const string& base, const string& sourceHead)
{
    conflicts.clear();
    sourceBranch = source;
    baseCommitId = base;
    sourceHeadCommitId = sourceHead;
    active = true;
}

bool MergeState::addConflict(const Conflict& conflict)
{
    if (!active || !conflict.isValid() || findConflict(conflict.getFilePath()) != nullptr)
    {
        return false;
    }

    conflicts.addLast(conflict);
    return true;
}

Conflict* MergeState::findConflict(const string& filePath)
{
    MyLinkedList<Conflict>::Node* current = conflicts.getHead();

    while (current != nullptr)
    {
        if (current->data.getFilePath() == filePath)
        {
            return &current->data;
        }

        current = current->next;
    }

    return nullptr;
}

const Conflict* MergeState::findConflict(const string& filePath) const
{
    MyLinkedList<Conflict>::Node* current = conflicts.getHead();

    while (current != nullptr)
    {
        if (current->data.getFilePath() == filePath)
        {
            return &current->data;
        }

        current = current->next;
    }

    return nullptr;
}

bool MergeState::removeConflict(const string& filePath)
{
    MyLinkedList<Conflict>::Node* current = conflicts.getHead();
    int position = 0;

    while (current != nullptr)
    {
        if (current->data.getFilePath() == filePath)
        {
            conflicts.removeAt(position);
            return true;
        }

        current = current->next;
        position++;
    }

    return false;
}

int MergeState::getConflictCount() const
{
    return static_cast<int>(conflicts.size());
}

bool MergeState::hasConflicts() const
{
    return !conflicts.isEmpty();
}

MyLinkedList<Conflict>::Node* MergeState::getFirstConflict() const
{
    return conflicts.getHead();
}

bool MergeState::areAllResolved() const
{
    MyLinkedList<Conflict>::Node* current = conflicts.getHead();

    while (current != nullptr)
    {
        if (!current->data.isResolved())
        {
            return false;
        }

        current = current->next;
    }

    return true;
}

void MergeState::finish()
{
    conflicts.clear();
    sourceBranch = "";
    baseCommitId = "";
    sourceHeadCommitId = "";
    active = false;
}
