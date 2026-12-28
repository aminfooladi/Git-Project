#include "FileTree.h"

FileTree::FileTree()
    : root(new FileNode("", true))
{
}

FileTree::~FileTree()
{
    clear();
}

void FileTree::destroy(FileNode* node)
{
    if (node == nullptr)
    {
        return;
    }

    for (size_t i = 0; i < node->children.size(); ++i)
    {
        destroy(node->children[i]);
    }

    delete node;
}

void FileTree::clear()
{
    destroy(root);
    root = new FileNode("", true);
}

void FileTree::setRoot(const string& name)
{
    root->name = name;
}

FileTree::FileNode* FileTree::getRoot() const
{
    return root;
}

FileTree::FileNode* FileTree::findChild(FileNode* parent, const string& name) const
{
    for (size_t i = 0; i < parent->children.size(); ++i)
    {
        if (parent->children[i]->name == name)
        {
            return parent->children[i];
        }
    }

    return nullptr;
}

bool FileTree::addPath(const string& path, bool isDirectory)
{
    if (path.empty())
    {
        return false;
    }

    FileNode* current = root;
    string segment;
    size_t start = 0;

    while (start <= path.size())
    {
        size_t slash = path.find('/', start);

        if (slash == string::npos)
        {
            segment = path.substr(start);
        }
        else
        {
            segment = path.substr(start, slash - start);
        }

        if (!segment.empty())
        {
            FileNode* child = findChild(current, segment);

            if (child == nullptr)
            {
                child = new FileNode(segment, false);
                current->children.pushBack(child);
            }

            current = child;
        }

        if (slash == string::npos)
        {
            break;
        }

        start = slash + 1;
    }

    current->isDirectory = isDirectory;
    return true;
}

void FileTree::collectTree(FileNode* node, const string& prefix, bool isLast,
    MyArrayList<string>& lines) const
{
    if (node == nullptr)
    {
        return;
    }

    string line = prefix;

    if (isLast)
    {
        line += "└── ";
    }
    else
    {
        line += "├── ";
    }

    line += node->name;

    if (node->isDirectory)
    {
        line += "/";
    }

    lines.pushBack(line);

    string childPrefix = prefix + (isLast ? "    " : "│   ");

    for (size_t i = 0; i < node->children.size(); ++i)
    {
        bool childIsLast = (i + 1 == node->children.size());
        collectTree(node->children[i], childPrefix, childIsLast, lines);
    }
}

MyArrayList<string> FileTree::buildTreeLines() const
{
    MyArrayList<string> lines;

    if (root->name.empty())
    {
        for (size_t i = 0; i < root->children.size(); ++i)
        {
            bool childIsLast = (i + 1 == root->children.size());
            collectTree(root->children[i], "", childIsLast, lines);
        }
    }
    else
    {
        collectTree(root, "", true, lines);
    }

    return lines;
}