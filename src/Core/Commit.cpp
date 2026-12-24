#include "Commit.h"

Commit::Commit()
    : hash(""), parentHash(""), secondParentHash(""), author(""),
    timestamp(0), message("")
{
}

Commit::Commit(const string& commitHash, const string& previousHash,
    const string& commitAuthor, long long commitTimestamp,
    const string& commitMessage)
    : hash(commitHash), parentHash(previousHash), secondParentHash(""),
    author(commitAuthor), timestamp(commitTimestamp), message(commitMessage)
{
}

Commit::Commit(const string& commitHash, const string& previousHash,
    const string& secondParent, const string& commitAuthor,
    long long commitTimestamp, const string& commitMessage)
    : hash(commitHash), parentHash(previousHash),
    secondParentHash(secondParent), author(commitAuthor),
    timestamp(commitTimestamp), message(commitMessage)
{
}

string Commit::getHash() const { return hash; }
string Commit::getParentHash() const { return parentHash; }
string Commit::getSecondParentHash() const { return secondParentHash; }
string Commit::getAuthor() const { return author; }
long long Commit::getTimestamp() const { return timestamp; }
string Commit::getMessage() const { return message; }

void Commit::setHash(const string& commitHash) { hash = commitHash; }
void Commit::setParentHash(const string& previousHash) { parentHash = previousHash; }
void Commit::setSecondParentHash(const string& secondParent) { secondParentHash = secondParent; }
void Commit::setAuthor(const string& commitAuthor) { author = commitAuthor; }
void Commit::setTimestamp(long long commitTimestamp) { timestamp = commitTimestamp; }
void Commit::setMessage(const string& commitMessage) { message = commitMessage; }

bool Commit::addFile(const TrackedFile& file)
{
    if (!file.isValid())
    {
        return false;
    }

    files.insert(file.getPath(), file);
    return true;
}

bool Commit::removeFile(const string& filePath)
{
    return files.remove(filePath);
}

TrackedFile* Commit::findFile(const string& filePath)
{
    return files.find(filePath);
}

const TrackedFile* Commit::findFile(const string& filePath) const
{
    return files.find(filePath);
}

bool Commit::hasFile(const string& filePath) const
{
    return files.contains(filePath);
}

int Commit::getFileCount() const
{
    return static_cast<int>(files.size());
}

bool Commit::hasFiles() const
{
    return !files.isEmpty();
}

const AVLTree<string, TrackedFile>& Commit::getFiles() const
{
    return files;
}

void Commit::clearFiles()
{
    files.clear();
}

bool Commit::isValid() const
{
    return !hash.empty() && !author.empty() && timestamp >= 0 && !message.empty();
}