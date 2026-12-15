#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>
using namespace std;

class Conflict
{
private:
    string filePath;
    string baseHash;
    string oursHash;
    string theirsHash;
    string conflictType;
    bool resolved;
    string resolution;

public:
    Conflict();
    Conflict(const string& path, const string& base, const string& ours,
             const string& theirs, const string& type);

    string getFilePath() const;
    string getBaseHash() const;
    string getOursHash() const;
    string getTheirsHash() const;
    string getConflictType() const;
    bool isResolved() const;
    string getResolution() const;

    bool setResolved(const string& selectedResolution);
    bool isValid() const;
};

#endif
