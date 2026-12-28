#ifndef FILE_TREE_H
#define FILE_TREE_H

#include <string>
#include "MyArrayList.h"
using namespace std;

class FileTree
{
public:
    struct FileNode
    {
        string name;
        bool isDirectory;
        MyArrayList<FileNode*> children;

        FileNode(const string& nodeName, bool directory)
            : name(nodeName), isDirectory(directory) {
        }
    };

private:
    FileNode* root;

    FileNode* findChild(FileNode* parent, const string& name) const;
    void destroy(FileNode* node);
    void collectTree(FileNode* node, const string& prefix, bool isLast,
        MyArrayList<string>& lines) const;

public:
    FileTree();
    ~FileTree();

    void setRoot(const string& name);
    bool addPath(const string& path, bool isDirectory);
    FileNode* getRoot() const;

    MyArrayList<string> buildTreeLines() const;
    void clear();
};

#endif