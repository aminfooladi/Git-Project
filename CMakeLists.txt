cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE "C:/src/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "Vcpkg toolchain file")

project(mygit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(OPENSSL_ROOT_DIR "C:/src/vcpkg/installed/x64-windows")

find_package(OpenSSL REQUIRED)

add_executable(mygit
    src/main.cpp
    src/Algorithms/Hasher.cpp
    src/Algorithms/DiffEngine.cpp
    src/Core/Repository.cpp
    src/Core/Commit.cpp
    src/Core/TrackedFile.cpp
    src/Core/Config.cpp
    src/Core/Branch.cpp
    src/Core/RefTable.cpp
    src/Core/StagingArea.cpp
    src/Core/StagingEntry.cpp
    src/Core/MergeState.cpp
    src/Core/Conflict.cpp
    src/Core/PullRequest.cpp
    src/Storage/RepositoryStorage.cpp
    src/Storage/FileManager.cpp
    src/Service/RepositoryService.cpp
    src/Service/WorkspaceService.cpp
    src/Service/CommitService.cpp
    src/Service/BranchService.cpp
    src/Service/HistoryService.cpp
    src/Service/MergeService.cpp
    src/Service/RemoteService.cpp
    src/View/ConsoleView.cpp
 "src/DataStructures/MyTrie.h" "src/DataStructures/MyTrie.cpp" "src/Algorithms/MerkleTree.h" "src/Algorithms/MerkleTree.cpp" "src/DataStructures/MyStack.h" "src/Service/ResetService.h" "src/Service/ResetService.cpp" "src/DataStructures/FileTree.h" "src/DataStructures/FileTree.cpp" "src/Service/FileManagerService.h" "src/Service/FileManagerService.cpp")

target_include_directories(mygit PRIVATE src)
target_link_libraries(mygit PRIVATE OpenSSL::Crypto OpenSSL::SSL)