cmake_minimum_required(VERSION 3.16)

set(CMAKE_TOOLCHAIN_FILE "C:/src/vcpkg/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "Vcpkg toolchain file")

project(mygit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(OPENSSL_ROOT_DIR "C:/src/vcpkg/installed/x64-windows")

find_package(OpenSSL REQUIRED)

set(CURL_ROOT "C:/src/vcpkg/installed/x64-windows")

find_path(CURL_INCLUDE_DIR
    NAMES curl/curl.h
    PATHS "${CURL_ROOT}/include"
    NO_DEFAULT_PATH
)

find_library(CURL_LIBRARY
    NAMES libcurl curl
    PATHS "${CURL_ROOT}/lib"
    NO_DEFAULT_PATH
)

if(NOT CURL_INCLUDE_DIR OR NOT CURL_LIBRARY)
    message(FATAL_ERROR "CURL not found under ${CURL_ROOT}")
endif()

add_executable(mygit
    src/main.cpp
    src/Algorithms/Hasher.cpp
    src/Algorithms/DiffEngine.cpp
    src/Algorithms/MerkleTree.cpp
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
    src/DataStructures/MyTrie.cpp
    src/DataStructures/FileTree.cpp
    src/Storage/RepositoryStorage.cpp
    src/Storage/FileManager.cpp
    src/Service/RepositoryService.cpp
    src/Service/WorkspaceService.cpp
    src/Service/CommitService.cpp
    src/Service/BranchService.cpp
    src/Service/HistoryService.cpp
    src/Service/MergeService.cpp
    src/Service/RemoteService.cpp
    src/Service/ResetService.cpp
    src/Service/FileManagerService.cpp
    src/Service/HttpClient.cpp
    src/Service/BotService.cpp
    src/Service/AiService.cpp
    src/View/ConsoleView.cpp
)

target_compile_definitions(mygit PRIVATE NOMINMAX _HAS_STD_BYTE=0)
target_include_directories(mygit PRIVATE
    src
    "${CURL_INCLUDE_DIR}"
)
target_link_libraries(mygit PRIVATE
    OpenSSL::Crypto
    OpenSSL::SSL
    "${CURL_LIBRARY}"
)