#include "HistoryService.h"
#include "ServiceUtils.h"
#include "../DataStructures/MyPriorityQueue.h"
#include <sstream>
#include <cctype>
#include "../Algorithms/DiffEngine.h"
#include "../Storage/FileManager.h"
#include "../DataStructures/MyTrie.h"
#include "../DataStructures/MyHashMap.h"

namespace
{
    struct SearchHit
    {
        int score;
        long long time;
        string id;
        string message;

        bool operator<(const SearchHit& other) const
        {
            if (score != other.score)
            {
                return score < other.score;
            }

            return time < other.time;
        }
    };

    struct LogEntry
    {
        long long time;
        string id;

        bool operator<(const LogEntry& other) const
        {
            return time < other.time;
        }
    };
}

namespace
{
    string formatDiff(const string& path, const string& type,
        const string& oldContent, const string& newContent)
    {
        string result = path + " (" + type + ")\n";

        if (type == "ADDED")
        {
            string line;
            istringstream input(newContent);

            while (getline(input, line))
            {
                result += "+" + line + "\n";
            }
        }
        else if (type == "DELETED")
        {
            string line;
            istringstream input(oldContent);

            while (getline(input, line))
            {
                result += "-" + line + "\n";
            }
        }
        else
        {
            result += DiffEngine::createLineDiff(oldContent, newContent);
        }

        result += "\n";
        return result;
    }
}

HistoryService::HistoryService(const Repository& repo, const StorageInterface& store)
    : repository(repo), storage(store)
{
}

string HistoryService::log() const
{
    if (!storage.isInitialized())
    {
        throw RepositoryException("Not a mygit repository.");
    }

    if (!repository.hasCommits())
    {
        return "No commits yet\n";
    }

    MyPriorityQueue<LogEntry> queue;
    MyHashMap<string, bool> visited;

    string headId = repository.getHeadCommitId();
    const Commit* head = repository.findCommit(headId);

    if (head)
    {
        LogEntry entry;
        entry.time = head->getTimestamp();
        entry.id = headId;
        queue.push(entry);
    }

    ostringstream out;

    while (!queue.isEmpty())
    {
        LogEntry entry = queue.pop();

        if (visited.contains(entry.id))
        {
            continue;
        }

        visited.insert(entry.id, true);

        const Commit* commit = repository.findCommit(entry.id);

        if (!commit)
        {
            continue;
        }

        out << "commit " << commit->getHash() << '\n';
        out << "Author: " << commit->getAuthor() << '\n';
        out << "Date: " << commit->getTimestamp() << '\n';
        out << "    " << commit->getMessage() << "\n\n";

        if (!commit->getParentHash().empty())
        {
            const Commit* parent = repository.findCommit(commit->getParentHash());

            if (parent)
            {
                LogEntry parentEntry;
                parentEntry.time = parent->getTimestamp();
                parentEntry.id = commit->getParentHash();
                queue.push(parentEntry);
            }
        }

        if (!commit->getSecondParentHash().empty())
        {
            const Commit* secondParent = repository.findCommit(commit->getSecondParentHash());

            if (secondParent)
            {
                LogEntry secondEntry;
                secondEntry.time = secondParent->getTimestamp();
                secondEntry.id = commit->getSecondParentHash();
                queue.push(secondEntry);
            }
        }
    }

    return out.str();
}

string HistoryService::show(const string& commitId) const
{
    const Commit* commit = repository.findCommit(commitId);

    if (!commit)
    {
        throw RepositoryException("Commit not found: " + commitId);
    }

    ostringstream out;
    out << "commit " << commit->getHash() << '\n';
    out << "parent " << commit->getParentHash() << '\n';
    out << "Author: " << commit->getAuthor() << '\n';
    out << "Timestamp: " << commit->getTimestamp() << '\n';
    out << '\n';
    out << commit->getMessage() << '\n';
    out << '\n';
    out << "Files:\n";

    MyArrayList<string> paths = commit->getFiles().getKeysInOrder();

    for (size_t i = 0; i < paths.size(); ++i)
    {
        const TrackedFile* file = commit->findFile(paths[i]);
        out << "  " << paths[i] << "  " << file->getHash() << '\n';
    }

    return out.str();
}

string HistoryService::search(const string& keyword) const
{
    if (keyword.empty())
    {
        throw RepositoryException("Search keyword cannot be empty.");
    }

    MyPriorityQueue<SearchHit> hits;
    MyArrayList<string> ids = repository.getCommits().getKeysInOrder();

    for (size_t i = 0; i < ids.size(); ++i)
    {
        const Commit* commit = repository.findCommit(ids[i]);

        if (!commit)
        {
            continue;
        }

        const string& message = commit->getMessage();
        int score = 0;
        size_t pos = 0;

        while ((pos = message.find(keyword, pos)) != string::npos)
        {
            score++;
            pos += keyword.size();
        }

        if (score > 0)
        {
            SearchHit hit;
            hit.score = score;
            hit.time = commit->getTimestamp();
            hit.id = ids[i];
            hit.message = message;
            hits.push(hit);
        }
    }

    ostringstream out;

    while (!hits.isEmpty())
    {
        SearchHit hit = hits.pop();
        out << hit.id << " (score " << hit.score << "): " << hit.message << '\n';
    }

    return out.str();
}

string HistoryService::searchPrefix(const string& prefix) const
{
    if (prefix.empty())
    {
        throw RepositoryException("Search prefix cannot be empty.");
    }

    MyTrie commitTrie;
    MyTrie branchTrie;

    MyArrayList<string> commitIds = repository.getCommits().getKeysInOrder();

    for (size_t i = 0; i < commitIds.size(); ++i)
    {
        const Commit* commit = repository.findCommit(commitIds[i]);

        if (!commit)
        {
            continue;
        }

        string message = commit->getMessage();
        string lowerMessage;

        for (size_t j = 0; j < message.size(); ++j)
        {
            lowerMessage += static_cast<char>(
                tolower(static_cast<unsigned char>(message[j])));
        }

        size_t pos = 0;

        while (pos < lowerMessage.size())
        {
            while (pos < lowerMessage.size() &&
                !isalpha(static_cast<unsigned char>(lowerMessage[pos])))
            {
                pos++;
            }

            size_t start = pos;

            while (pos < lowerMessage.size() &&
                isalpha(static_cast<unsigned char>(lowerMessage[pos])))
            {
                pos++;
            }

            if (pos > start)
            {
                string token = lowerMessage.substr(start, pos - start);
                commitTrie.insert(token, commitIds[i]);
            }
        }
    }

    MyArrayList<string> branchNames = repository.getBranches().getBranchNames();

    for (size_t i = 0; i < branchNames.size(); ++i)
    {
        branchTrie.insert(branchNames[i], branchNames[i]);
    }

    string lowerPrefix;

    for (size_t i = 0; i < prefix.size(); ++i)
    {
        lowerPrefix += static_cast<char>(
            tolower(static_cast<unsigned char>(prefix[i])));
    }

    MyArrayList<string> matchedBranches = branchTrie.searchPrefix(lowerPrefix);
    MyArrayList<string> matchedCommits = commitTrie.searchPrefix(lowerPrefix);

    ostringstream out;
    out << "Branches matching prefix '" << prefix << "':\n";

    if (matchedBranches.isEmpty())
    {
        out << "  (none)\n";
    }
    else
    {
        for (size_t i = 0; i < matchedBranches.size(); ++i)
        {
            out << "  " << matchedBranches[i] << "\n";
        }
    }

    out << "\nCommits matching prefix '" << prefix << "':\n";

    if (matchedCommits.isEmpty())
    {
        out << "  (none)\n";
    }
    else
    {
        MyHashMap<string, bool> seen;
        MyPriorityQueue<SearchHit> hits;

        for (size_t i = 0; i < matchedCommits.size(); ++i)
        {
            if (seen.contains(matchedCommits[i]))
            {
                continue;
            }

            seen.insert(matchedCommits[i], true);
            const Commit* commit = repository.findCommit(matchedCommits[i]);

            if (commit)
            {
                SearchHit hit;
                hit.score = 1;
                hit.time = commit->getTimestamp();
                hit.id = matchedCommits[i];
                hit.message = commit->getMessage();
                hits.push(hit);
            }
        }

        while (!hits.isEmpty())
        {
            SearchHit hit = hits.pop();
            out << "  " << hit.id << ": " << hit.message << "\n";
        }
    }

    return out.str();
}

string HistoryService::diff(const string& path, bool stagedOnly) const
{
    if (!storage.isInitialized())
    {
        throw RepositoryException("Not a mygit repository.");
    }

    const Commit* head = ServiceUtils::headCommit(repository);
    string result;

    if (stagedOnly)
    {
        MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

        for (size_t i = 0; i < stagedPaths.size(); ++i)
        {
            string currentPath = stagedPaths[i];

            if (!path.empty() && currentPath != path && currentPath.find(path + "/") != 0)
            {
                continue;
            }

            const StagingEntry* entry = repository.getStagingArea().find(currentPath);
            string oldContent;

            if (head)
            {
                const TrackedFile* oldFile = head->findFile(currentPath);

                if (oldFile)
                {
                    oldContent = ServiceUtils::readTracked(
                        storage, repository.getHeadCommitId(), *oldFile);
                }
            }

            string newContent;

            if (entry->getChangeType() != "DELETED")
            {
                string stagedPath = storage.getMetadataPath() + "/staging/files/" + currentPath;

                if (!FileManager::readFile(stagedPath, newContent))
                {
                    throw RepositoryException("Could not read staged file: " + currentPath);
                }
            }

            result += formatDiff(currentPath, entry->getChangeType(), oldContent, newContent);
        }
    }
    else
    {
        MyArrayList<string> allPaths;

        if (head)
        {
            MyArrayList<string> headPaths = head->getFiles().getKeysInOrder();

            for (size_t i = 0; i < headPaths.size(); ++i)
            {
                allPaths.pushBack(headPaths[i]);
            }
        }

        MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

        for (size_t i = 0; i < stagedPaths.size(); ++i)
        {
            bool exists = false;

            for (size_t j = 0; j < allPaths.size(); ++j)
            {
                if (allPaths[j] == stagedPaths[i])
                {
                    exists = true;
                }
            }

            if (!exists)
            {
                allPaths.pushBack(stagedPaths[i]);
            }
        }

        for (size_t i = 0; i < allPaths.size(); ++i)
        {
            string currentPath = allPaths[i];

            if (!path.empty() && currentPath != path && currentPath.find(path + "/") != 0)
            {
                continue;
            }

            const StagingEntry* staged = repository.getStagingArea().find(currentPath);
            const TrackedFile* tracked = head ? head->findFile(currentPath) : nullptr;
            string oldContent;
            string newContent;

            if (staged)
            {
                if (staged->getChangeType() != "DELETED")
                {
                    string stagedPath = storage.getMetadataPath() + "/staging/files/" + currentPath;

                    if (!FileManager::readFile(stagedPath, oldContent))
                    {
                        throw RepositoryException("Could not read staged file: " + currentPath);
                    }
                }
            }
            else if (tracked)
            {
                oldContent = ServiceUtils::readTracked(
                    storage, repository.getHeadCommitId(), *tracked);
            }

            string fullPath = repository.getRootPath() + "/" + currentPath;

            if (FileManager::exists(fullPath))
            {
                newContent = ServiceUtils::readWorking(fullPath);
            }

            if (staged && staged->getChangeType() == "DELETED")
            {
                newContent = "";
            }

            if (!tracked && !FileManager::exists(fullPath) && !staged)
            {
                continue;
            }

            if (oldContent == newContent && !staged)
            {
                continue;
            }

            string type;

            if (!tracked && FileManager::exists(fullPath))
            {
                type = "ADDED";
            }
            else if (tracked && !FileManager::exists(fullPath))
            {
                type = "DELETED";
            }
            else
            {
                type = "MODIFIED";
            }

            if (staged)
            {
                type = staged->getChangeType();
            }

            result += formatDiff(currentPath, type, oldContent, newContent);
        }
    }

    if (result.empty())
    {
        return "No changes.\n";
    }

    return result;
}