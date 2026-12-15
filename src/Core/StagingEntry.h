#ifndef STAGING_ENTRY_H
#define STAGING_ENTRY_H

#include <string>
using namespace std;

class StagingEntry
{
private:
    string path;
    string changeType;
    string hash;

public:
    StagingEntry();
    StagingEntry(const string& filePath, const string& type, const string& fileHash);

    string getPath() const;
    string getChangeType() const;
    string getHash() const;

    void setPath(const string& filePath);
    void setHash(const string& fileHash);
    bool setChangeType(const string& type);

    bool isValid() const;
};

#endif
