#include <string>
#include <vector>
#include <map>
#include <stack>
#include <fstream>
#include <regex>
#include <memory>
#include <bits/stdc++.h>

// ! REMOVE THIS LATER
#include <iostream>

struct FileTree
{
    int offset, length;
    std::string file_name;
    std::map<std::string, std::shared_ptr<FileTree>> children;
    std::vector<std::shared_ptr<FileTree>> children_ordered;
};

struct Header
{
    char file_magic[5];
    uint32_t num_of_descriptors, offset;
};

class Wad
{
public:
    static Wad* loadWad(const std::string &path);
    std::string getMagic();
    bool isContent(const std::string &path);
    bool isDirectory(const std::string &path);
    int getSize(const std::string &path);
    int getContents(const std::string &path, char *buffer, int length, int offset = 0);
    int getDirectory(const std::string &path, std::vector<std::string> *directory);
    void createDirectory(const std::string &path);
    void createFile(const std::string &path);
    int writeToFile(const std::string &path, const char *buffer, int length, int offset = 0);
private:
    Wad(const std::string &path);
    void readFile(std::shared_ptr<FileTree> file_structure);
    void initializeDirectory(std::shared_ptr<FileTree> file_structure);
    void getPathVector(const std::string &path, std::vector<std::string> &vector_str_names);
    bool isValidPath(const std::string &path);
    std::string getPath(std::vector<std::string> &vector_str_names);
    std::shared_ptr<FileTree> getFilePtr(const std::string &path);
    void moveDescriptors(const std::string &parent_dir_end_name, int space_to_add);
    std::shared_ptr<std::fstream> file;
    std::shared_ptr<FileTree> file_structure_root;
    std::shared_ptr<Header> header;
    std::vector<std::shared_ptr<FileTree>> file_positions;
};