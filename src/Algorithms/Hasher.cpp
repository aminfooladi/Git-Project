#include "Hasher.h"
#include <openssl/evp.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

string Hasher::hashObject(const string& type, const string& content)
{
    if (type.empty())
    {
        throw invalid_argument("Object type cannot be empty");
    }

    string input = type + " " + to_string(content.size());
    input.push_back('\0');
    input += content;

    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr)
    {
        throw runtime_error("Could not create SHA-1 context");
    }

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLength = 0;

    bool success = EVP_DigestInit_ex(context, EVP_sha1(), nullptr) == 1 &&
                   EVP_DigestUpdate(context, input.data(), input.size()) == 1 &&
                   EVP_DigestFinal_ex(context, digest, &digestLength) == 1;

    EVP_MD_CTX_free(context);

    if (!success || digestLength != 20)
    {
        throw runtime_error("SHA-1 calculation failed");
    }

    ostringstream result;
    result << hex << setfill('0');

    for (unsigned int i = 0; i < digestLength; i++)
    {
        result << setw(2) << static_cast<unsigned int>(digest[i]);
    }

    return result.str();
}

string Hasher::hashBlob(const string& content)
{
    return hashObject("blob", content);
}

string Hasher::hashFile(const string& filePath)
{
    ifstream file(filePath, ios::binary);
    if (!file)
    {
        throw runtime_error("Could not open file: " + filePath);
    }

    ostringstream content;
    content << file.rdbuf();

    if (file.bad())
    {
        throw runtime_error("Could not read file: " + filePath);
    }

    return hashBlob(content.str());
}

string Hasher::hashCommit(const Commit& commit)
{
    string content;
    content += commit.getParentHash();
    content.push_back('\n');
    content += commit.getSecondParentHash();
    content.push_back('\n');

    MyArrayList<string> paths = commit.getFiles().getKeysInOrder();

    for (size_t i = 0; i < paths.size(); i++)
    {
        const TrackedFile* file = commit.findFile(paths[i]);
        if (file == nullptr)
        {
            throw runtime_error("Commit contains an invalid file entry");
        }

        content += paths[i];
        content.push_back('\n');
        content += file->getHash();
        content.push_back('\n');
    }

    content += to_string(commit.getTimestamp());
    content.push_back('\n');
    content += commit.getAuthor();
    content.push_back('\n');
    content += commit.getMessage();

    return hashObject("commit", content);
}
