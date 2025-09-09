#include <fcntl.h>
#define FUSE_USE_VERSION 26

#include "../libWad/Wad.h"
#include <cstdlib>
#include <fuse/fuse.h>
#include <unistd.h>
#include <sys/types.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

static int getattr_callback(const char *path, struct stat *stbuf) 
{
    Wad *wad = ((Wad*)fuse_get_context()->private_data);

    stbuf->st_uid = getuid();
    stbuf->st_gid = getgid();
    stbuf->st_atime = time(NULL);
    stbuf->st_mtime = time(NULL);

    if (wad->isDirectory(path))
    {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    else if (wad->isContent(path))
    {
        stbuf->st_mode = S_IFREG | 0777;
        stbuf->st_nlink = 1;
        stbuf->st_size = wad->getSize(path);
        return 0;
    }

    return -ENOENT;
}

static int readdir_callback(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) 
{
    Wad *wad = ((Wad*)fuse_get_context()->private_data);
    (void) offset;
    (void) fi;

    filler(buf, ".", NULL, 0);
    filler(buf, "..", NULL, 0);

    std::vector<std::string> dir;
    int ret = wad->getDirectory(path, &dir);

    for (auto &d : dir)
    {
        std::cout << d.c_str() << std::endl;
        filler(buf, d.c_str(), NULL, 0);
    }

    return 0;
}

static int read_callback(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi) 
{
    Wad *wad = ((Wad*)fuse_get_context()->private_data);

    int ret = wad->getContents(path, buf, size, offset);

    if (ret != -1)
    {   
        return ret;
    }

    return -ENOENT;
}

static int mkdir_callback( const char *path, mode_t mode )
{
    Wad *wad = ((Wad*)fuse_get_context()->private_data);
    wad->createDirectory(path);

    return 0;
}

static int mknod_callback( const char *path, mode_t mode, dev_t rdev )
{
	Wad *wad = ((Wad*)fuse_get_context()->private_data);
	wad->createFile(path);
	
	return 0;
}

static int write_callback( const char *path, const char *buffer, size_t size, off_t offset, struct fuse_file_info *info )
{
	Wad *wad = ((Wad*)fuse_get_context()->private_data);
    wad->writeToFile(path, buffer, size, offset);
	
	return size;
}

static int open_callback(const char *path, struct fuse_file_info *fi)
{
    return 0;
}

static struct fuse_operations operations = {
    .getattr = getattr_callback,
    .mknod = mknod_callback,
    .mkdir = mkdir_callback,
    .open = open_callback,
    .read = read_callback,
    .write = write_callback,
    .readdir = readdir_callback,
};

int main(int argc, char* argv[])
{
    if(argc < 3)
    {
        std::cout << "Not enough arguments." << std::endl;
        exit(EXIT_SUCCESS);
    }

    std::string wadPath = argv[argc - 2];

    if (wadPath.at(0) != '/')
    {
        wadPath = std::string(get_current_dir_name()) + "/" + wadPath;
    }
    Wad* myWad = Wad::loadWad(wadPath);

    argv[argc - 2] = argv[argc - 1];
    argc--;

    return fuse_main( argc, argv, &operations, myWad);
}