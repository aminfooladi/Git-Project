#ifndef VCS_EXCEPTION_H
#define VCS_EXCEPTION_H

#include <stdexcept>
#include <string>
using namespace std;

class VcsException : public runtime_error
{
public:
    explicit VcsException(const string& message)
        : runtime_error(message) {
    }
};

class RepositoryException : public VcsException
{
public:
    explicit RepositoryException(const string& message)
        : VcsException(message) {
    }
};

class WorkspaceException : public VcsException
{
public:
    explicit WorkspaceException(const string& message)
        : VcsException(message) {
    }
};

class CommitException : public VcsException
{
public:
    explicit CommitException(const string& message)
        : VcsException(message) {
    }
};

class BranchException : public VcsException
{
public:
    explicit BranchException(const string& message)
        : VcsException(message) {
    }
};

class MergeException : public VcsException
{
public:
    explicit MergeException(const string& message)
        : VcsException(message) {
    }
};

class RemoteException : public VcsException
{
public:
    explicit RemoteException(const string& message)
        : VcsException(message) {
    }
};

class FileManagerException : public VcsException
{
public:
    explicit FileManagerException(const string& message)
        : VcsException(message) {
    }
};

#endif