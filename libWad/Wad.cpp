#include "Wad.h"
#include <memory>
#include <regex>

Wad::Wad(const std::string &path)
{   
    file = std::make_shared<std::fstream>();

    file->open(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!file->is_open()) return;
    header = std::make_shared<Header>();

    header->file_magic[4] = '\0';
    file->read(header->file_magic, 4);
    file->read((char*)&header->num_of_descriptors, 4);
    file->read((char*)&header->offset, 4);

    file_structure_root = std::make_shared<FileTree>();
    file_structure_root->file_name = "/";
    file_structure_root->length = 0;
    file_structure_root->offset = 0;

    initializeDirectory(file_structure_root);
}

void Wad::readFile(std::shared_ptr<FileTree> file_structure)
{
    if (!file->is_open()) return;
    
    file->read((char*)&file_structure->offset, 4);
    file->read((char*)&file_structure->length, 4);
    char file_name[9];
    file_name[8] = '\0';
    file->read(file_name, 8);
    file_structure->file_name = file_name;
}

void Wad::initializeDirectory(std::shared_ptr<FileTree> file_structure)
{
    file->seekg(header->offset);
    file_structure->children.clear();
    file_structure->children_ordered.clear();
    file_positions.clear();
    
    std::regex regex_em(R"(^E\dM\d$)"); // check for E#M#     
    std::regex regex_start(R"((_START$))"); // check for _START
    std::regex regex_end(R"((_END$))"); // check for _END
    
    std::stack<std::shared_ptr<FileTree>> current_ptr;
    current_ptr.push(file_structure);

    for (int i = 0; i < header->num_of_descriptors; i++)
    {
        std::shared_ptr<FileTree> child = std::make_shared<FileTree>();
        readFile(child);

        //std::cout << child->file_name << ": " << file->tellg() << " Offset: " << child->offset << " Length: " << child->length << std::endl;

        child->children.clear();
        child->children_ordered.clear();

        if (std::regex_search(child->file_name, regex_em))
        {
            
            file_positions.push_back(child);
            current_ptr.top()->children.insert({child->file_name, child});
            current_ptr.top()->children_ordered.push_back(child);


            for (int j = 0; j < 10; j++)
            {
                std::shared_ptr<FileTree> child_EM = std::make_shared<FileTree>();
                readFile(child_EM);

                child->children.insert({child_EM->file_name, child_EM});
                child->children_ordered.push_back(child_EM);
                file_positions.push_back(child_EM);
            }

            i += 10;
            continue;
        }

        if (std::regex_search(child->file_name, regex_start))
        {
            int file_name_size = child->file_name.size() - 6;
            std::string short_file_name = child->file_name.substr(0, file_name_size); 

            //std::cout << child->file_name << std::endl;

            current_ptr.top()->children.insert({short_file_name, child});
            current_ptr.top()->children_ordered.push_back(child);
            current_ptr.push(child);
            file_positions.push_back(child);

            continue;
        }

        if (std::regex_search(child->file_name, regex_end))
        {
            //std::cout << child->file_name << std::endl;
            file_positions.push_back(child);
            current_ptr.pop();
            continue;
        }

        //std::cout << child->file_name << ": " << child->length << std::endl;

        file_positions.push_back(child);
        current_ptr.top()->children.insert({child->file_name, child});
        current_ptr.top()->children_ordered.push_back(child);
    }
}

void Wad::getPathVector(const std::string &path, std::vector<std::string> &vector_str_names)
{
    if (path == "/")
    {
        vector_str_names.push_back("/");
        return;
    }

    if (path == "") return;
    
    std::stringstream ss(path);
    std::string result;

    char del = '/';

    while (std::getline(ss, result, del))
    {
        if (result == "") continue;

        vector_str_names.push_back(result);
    }
}

bool Wad::isValidPath(const std::string &path)
{
    if (path == "") return false;
    
    std::vector<std::string> path_vec;
    std::shared_ptr<FileTree> current_ptr = file_structure_root;

    getPathVector(path, path_vec);
    
    for (int i = 0; i < path_vec.size(); i++)
    {
        auto it = current_ptr->children.find(path_vec[i]);

        if (it != current_ptr->children.end())
        {
            current_ptr = current_ptr->children.at(path_vec[i]);
        }
        else return false;
    }

    return true;
}

std::string Wad::getPath(std::vector<std::string> &vector_str_names)
{
    std::string new_path = "";
    
    for (auto &str : vector_str_names)
    {
        new_path.append(str);
        new_path.append("/");
    }

    return new_path;
}

std::shared_ptr<FileTree> Wad::getFilePtr(const std::string &path)
{
    if (!isValidPath(path)) return nullptr;
    
    std::vector<std::string> path_vec;
    std::shared_ptr<FileTree> current_ptr = file_structure_root;

    getPathVector(path, path_vec);
    
    for (int i = 0; i < path_vec.size(); i++)
    {
        auto it = current_ptr->children.find(path_vec[i]);

        if (it != current_ptr->children.end())
        {
            current_ptr = current_ptr->children.at(path_vec[i]);
        }
    }

    return current_ptr;
}

void Wad::moveDescriptors(const std::string& parent_dir_end_name, int space_to_add)
{
    int new_offset;
    //int space_to_add = 32; // amount in bytes
    // multipied by amount of bytes in each descriptor 
    //std::cout << "Header Offset:" << header->offset << std::endl;
    int current_position = header->offset + header->num_of_descriptors * 16 + space_to_add - 16;

    for (auto it = file_positions.rbegin(); it != file_positions.rend(); it++)
    {        
        // root
        if (parent_dir_end_name == "")
        {
            new_offset = current_position - space_to_add + 16;
            break;
        }
        
        std::shared_ptr<FileTree> current_ptr = *it;

        if (current_ptr->file_name == parent_dir_end_name)
        {
            new_offset = current_position - space_to_add;
        }

        file->seekp(current_position);
        file->write((char*)&current_ptr->offset, 4);
        file->write((char*)&current_ptr->length, 4);
        file->write(current_ptr->file_name.c_str(), 8);
        //std::cout << current_ptr->file_name << ": " << file->tellp() << std::endl;

        current_position -= 16;

        if (current_ptr->file_name == parent_dir_end_name) break;
    }

    file->seekg(new_offset);
}

Wad* Wad::loadWad(const std::string &path)
{
    Wad *wad = new Wad(path);
    return wad;
}

std::string Wad::getMagic()
{
    return header->file_magic;
}

bool Wad::isContent(const std::string &path)
{
    if (path == "") return false;
    
    if (!isValidPath(path)) return false;

    return !isDirectory(path);
}

bool Wad::isDirectory(const std::string &path)
{    
    if (path == "/") return true;
    
    std::vector<std::string> path_vec;
    std::regex regex(R"((^E\dM\d$)|(_START$))");
    std::shared_ptr<FileTree> current_ptr = file_structure_root;
    
    getPathVector(path, path_vec);

    for (int i = 0; i < path_vec.size(); i++)
    {
        auto it = current_ptr->children.find(path_vec[i]);

        if (it != current_ptr->children.end())
        {
            current_ptr = current_ptr->children.at(path_vec[i]);
            if (i == path_vec.size() - 1)
            {
                if (std::regex_search(current_ptr->file_name, regex)) return true;
            }
        }
        else
        {
            return false;
        }
    }

    return false;
}

int Wad::getSize(const std::string &path)
{
    if (!isContent(path)) return -1;
    std::shared_ptr<FileTree> current_ptr = getFilePtr(path);

    return current_ptr->length;
}

int Wad::getContents(const std::string &path, char *buffer, int length, int offset)
{
    if (!isValidPath(path) || isDirectory(path)) return -1;

    std::shared_ptr<FileTree> file_ptr = std::make_shared<FileTree>();
    file_ptr = getFilePtr(path);

    int amount_to_read = 0;

    if ((file_ptr->length == length) && offset < length)
    {
        amount_to_read = length - offset;
    }
    else if (file_ptr->length > length && offset < file_ptr->length - length)
    {
        amount_to_read = length;    
    }
    else if (file_ptr->length < length && offset < length)
    {
        amount_to_read = file_ptr->length - offset;       
    }

    file->seekg(file_ptr->offset + offset);
    file->read(buffer, amount_to_read); 
    
    return amount_to_read;
}

int Wad::getDirectory(const std::string &path, std::vector<std::string> *directory)
{
    if (!isDirectory(path)) return -1;
    
    std::vector<std::string> path_vec;
    getPathVector(path, path_vec);

    std::shared_ptr<FileTree> current_ptr = file_structure_root;

    if (path != "/") {
        for (int i = 0; i < path_vec.size(); i++)
        {
            auto it = current_ptr->children.find(path_vec[i]);

            if (it != current_ptr->children.end())
            {
                current_ptr = current_ptr->children.at(path_vec[i]);
            }
            else return -1;
        }
    }

    //if (current_ptr->children.empty()) return -1;

    for (auto &child : current_ptr->children_ordered)
    {
        std::regex regex(R"((_START$))"); // check for _START
        std::string short_file_name;
        if (std::regex_search(child->file_name, regex))
        {
            int file_name_size = child->file_name.size() - 6;
            short_file_name = child->file_name.substr(0, file_name_size);
            directory->push_back(short_file_name);
            continue;
        }

        directory->push_back(child->file_name);
    }

    return current_ptr->children_ordered.size();
}

void Wad::createDirectory(const std::string &path)
{    
    if (isValidPath(path)) return;

    std::vector<std::string> path_vec;
    getPathVector(path, path_vec);
    std::string file_name = path_vec.back();

    // check if file_name is too long
    if (path_vec.back().size() > 2) return;

    path_vec.pop_back();
    std::regex regex(R"(^E\dM\d$)"); // check for E#M#
    if (!path_vec.empty() && std::regex_search(path_vec.back(), regex)) return;

    std::string new_path = getPath(path_vec);
    if (!path_vec.empty() && !isDirectory(new_path)) return;
    
    std::string parent_dir_end_name;
    if (path_vec.empty()) parent_dir_end_name = "";
    else parent_dir_end_name = path_vec.back() + "_END";
    
    moveDescriptors(parent_dir_end_name, 32);

    std::shared_ptr<FileTree> new_directory_START = std::make_shared<FileTree>();
    new_directory_START->file_name = file_name + "_START";
    new_directory_START->length = 0;
    new_directory_START->offset = 0;

    std::shared_ptr<FileTree> new_directory_END = std::make_shared<FileTree>();
    new_directory_END->file_name = file_name + "_END";
    new_directory_END->length = 0;
    new_directory_END->offset = 0;

    //file->seekg(new_offset);
    file->write((char*)&new_directory_START->length, 4);
    file->write((char*)&new_directory_START->offset, 4);
    file->write(new_directory_START->file_name.c_str(), 8);

    file->write((char*)&new_directory_END->length, 4);
    file->write((char*)&new_directory_END->offset, 4);
    file->write(new_directory_END->file_name.c_str(), 8);

    header->num_of_descriptors += 2;
    file->seekp(4);
    file->write((char*)&header->num_of_descriptors, 4);

    initializeDirectory(file_structure_root);
}

void Wad::createFile(const std::string &path)
{
    if (isValidPath(path)) return;

    std::vector<std::string> path_vec;
    getPathVector(path, path_vec);
    std::string file_name = path_vec.back();

    // check if file_name is too long
    if (file_name.size() > 8) return;

    std::regex regex_dir(R"((E\dM\d$)|(_START$)|(_END$))"); // check for illegal dir names
    if (std::regex_search(file_name , regex_dir)) return;

    path_vec.pop_back();
    std::regex regex_EM(R"(^E\dM\d$)"); // check for E#M#
    if (!path_vec.empty() && std::regex_search(path_vec.back(), regex_EM)) return;

    std::string new_path = getPath(path_vec);
    if (!path_vec.empty() && !isDirectory(new_path)) return;
    
    std::string parent_dir_end_name;
    if (path_vec.empty()) parent_dir_end_name = "";
    else parent_dir_end_name = path_vec.back() + "_END";

    moveDescriptors(parent_dir_end_name, 16);

    std::shared_ptr<FileTree> new_file = std::make_shared<FileTree>();
    new_file->file_name = file_name;
    new_file->length = 0;
    new_file->offset = 0;

    file->write((char*)&new_file->length, 4);
    file->write((char*)&new_file->offset, 4);
    file->write(new_file->file_name.c_str(), 8);

    header->num_of_descriptors++;
    file->seekp(4);
    file->write((char*)&header->num_of_descriptors, 4);

    initializeDirectory(file_structure_root);
}

int Wad::writeToFile(const std::string &path, const char *buffer, int length, int offset)
{
    if (!isContent(path)) return -1;

    std::vector<std::string> path_vec;
    getPathVector(path, path_vec);
    std::shared_ptr<FileTree> current_ptr = getFilePtr(path);

    if (current_ptr->length != 0) return 0;

    std::string first_dir_name = file_structure_root->children_ordered.front()->file_name;
    moveDescriptors(first_dir_name, length);
    header->offset = (int)file->tellp() + length;
    //std::cout << "Current Header offset: " << header->offset << std::endl;
    
    current_ptr->length = length;
    current_ptr->offset = file->tellp();
    file->write(buffer, length);

    for (int i = 0; i < file_positions.size(); i++)
    {
        if (current_ptr == file_positions[i])
        {
            file->seekp(header->offset + i * 16);
            //std::cout << "New Offset: " << file->tellp() << std::endl;
            file->write((char*)&current_ptr->offset, 4);
            file->write((char*)&length, 4);
            break;
        }
    }

    file->seekp(8);
    file->write((char*)&header->offset, 4);

    return length;
}
