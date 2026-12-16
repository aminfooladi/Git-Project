#ifndef HASHER_H
#define HASHER_H

#include <string>
#include "../Core/Commit.h"
using namespace std;

class Hasher
{
public:
    static string hashObject(const string& type, const string& content);
    static string hashBlob(const string& content);
    static string hashFile(const string& filePath);
    static string hashCommit(const Commit& commit);
};

#endif
