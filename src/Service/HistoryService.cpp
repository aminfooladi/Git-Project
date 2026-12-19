#include "HistoryService.h"
#include "ServiceUtils.h"
#include "../DataStructures/MyPriorityQueue.h"
#include <sstream>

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