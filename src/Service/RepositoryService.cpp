#include "RepositoryService.h"
#include "ServiceUtils.h"

RepositoryService::RepositoryService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

void RepositoryService::init()
{
    if (storage.isInitialized())
    {
        throw RepositoryException("Repository already exists.");
    }

    if (!storage.initialize())
    {
        throw RepositoryException("Could not create repository metadata directories.");
    }

    repository = Repository(repository.getRootPath());

    if (!repository.getBranches().createRoot("main"))
    {
        throw RepositoryException("Could not create main branch.");
    }

    if (!repository.setHeadBranch("main"))
    {
        throw RepositoryException("Could not set HEAD.");
    }

    ServiceUtils::save(repository, storage);
}

void RepositoryService::registerUser(const string& name, const string& email)
{
    if (!storage.isInitialized())
    {
        throw RepositoryException("Not a mygit repository.");
    }

    if (name.empty() || email.find('@') == string::npos)
    {
        throw RepositoryException("A non-empty name and valid email are required.");
    }

    repository.getConfig().setUserName(name);
    repository.getConfig().setUserEmail(email);
    ServiceUtils::save(repository, storage);
}

void RepositoryService::reload()
{
    if (!storage.loadRepository(repository))
    {
        throw RepositoryException("Could not load repository.");
    }
}

bool RepositoryService::isInitialized() const
{
    return storage.isInitialized();
}