#include "PullRequest.h"

PullRequest::PullRequest()
    : id(0), sourceBranch(""), targetBranch(""), title(""), status("OPEN")
{
}

PullRequest::PullRequest(int requestId, const string& source,
                         const string& target, const string& requestTitle)
    : id(requestId), sourceBranch(source), targetBranch(target),
      title(requestTitle), status("OPEN")
{
}

int PullRequest::getId() const
{
    return id;
}

string PullRequest::getSourceBranch() const
{
    return sourceBranch;
}

string PullRequest::getTargetBranch() const
{
    return targetBranch;
}

string PullRequest::getTitle() const
{
    return title;
}

string PullRequest::getStatus() const
{
    return status;
}

void PullRequest::setTitle(const string& requestTitle)
{
    title = requestTitle;
}

bool PullRequest::setStatus(const string& newStatus)
{
    if (newStatus != "OPEN" && newStatus != "REJECTED" && newStatus != "MERGED")
    {
        return false;
    }

    status = newStatus;
    return true;
}

bool PullRequest::isOpen() const
{
    return status == "OPEN";
}

bool PullRequest::isValid() const
{
    return id > 0 && !sourceBranch.empty() && !targetBranch.empty() &&
           sourceBranch != targetBranch && !title.empty();
}
