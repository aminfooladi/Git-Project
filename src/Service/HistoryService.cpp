#include "HistoryService.h"
#include "ServiceUtils.h"
#include "../DataStructures/MyPriorityQueue.h"
#include <sstream>
#include "../Algorithms/DiffEngine.h"
#include "../Storage/FileManager.h"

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

    ostringstream out;
    string id = repository.getHeadCommitId();

    while (!id.empty())
    {
        const Commit* commit = repository.findCommit(id);

        if (!commit)
        {
            throw RepositoryException("Broken commit history: missing parent commit.");
        }

        out << "commit " << commit->getHash() << '\n';
        out << "Author: " << commit->getAuthor() << '\n';
        out << "Date: " << commit->getTimestamp() << '\n';
        out << "    " << commit->getMessage() << "\n\n";

        id = commit->getParentHash();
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

            // نسخه‌ی مبنا: اگر staged هست، از staging/files/؛ وگرنه از HEAD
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