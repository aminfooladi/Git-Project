#ifndef DIFF_ENGINE_H
#define DIFF_ENGINE_H

#include <string>
using namespace std;

class DiffEngine
{
public:
    static string createConflict(const string& ours, const string& theirs);
    static string createLineDiff(const string& original, const string& modified);
};

#endif
