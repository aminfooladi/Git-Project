#ifndef TRACKED_FILE_H
#define TRACKED_FILE_H

#include <string>
using namespace std;

class TrackedFile
{
private:
    string path;
    string hash;
    string sourceCommitId;
    bool hasPhysicalCopy;

public:
    TrackedFile();
    TrackedFile(const string& filePath, const string& fileHash,
                const string& sourceId, bool physicalCopy);

    string getPath() const;
    string getHash() const;
    string getSourceCommitId() const;
    bool hasCopy() const;

    void setPath(const string& filePath);
    void setHash(const string& fileHash);
    void setPhysicalCopy();
    void setSourceCommitId(const string& sourceId);

    bool isValid() const;
};

#endif
