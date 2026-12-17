#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include "../DataStructures/AVLTree.h"
#include "TrackedFile.h"
using namespace std;

class Commit
{
private:
    string hash;
    string parentHash;
    string author;
    long long timestamp;
    string message;
    AVLTree<string, TrackedFile> files;

public:
    Commit();
    Commit(const string& commitHash, const string& previousHash,
           const string& commitAuthor, long long commitTimestamp,
           const string& commitMessage);

    string getHash() const;
    string getParentHash() const;
    string getAuthor() const;
    long long getTimestamp() const;
    string getMessage() const;

    void setHash(const string& commitHash);
    void setParentHash(const string& previousHash);
    void setAuthor(const string& commitAuthor);
    void setTimestamp(long long commitTimestamp);
    void setMessage(const string& commitMessage);

    bool addFile(const TrackedFile& file);
    bool removeFile(const string& filePath);
    TrackedFile* findFile(const string& filePath);
    const TrackedFile* findFile(const string& filePath) const;
    bool hasFile(const string& filePath) const;
    int getFileCount() const;
    bool hasFiles() const;
    const AVLTree<string, TrackedFile>& getFiles() const;
    void clearFiles();

    bool isValid() const;
};

#endif
