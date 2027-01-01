// srs/VIFlatFile: the destructors, and finding and making a file in a directory.
#include "viflatfile.h"

extern "C" {
void free(void *p);
__SIZE_TYPE__ strlen(const char *s);
char *strtok(char *s, const char *separators);
int strcasecmp(const char *a, const char *b);
char *__wrap_strdup(const char *s);
char *strstr(const char *s, const char *wanted);
void *__wrap_malloc(unsigned int size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int printf(const char *format, ...);
}

// Expanded in this file, down to VIFlatFileDirectory::AddFile.
inline void VIFlatFile::Initialize(const char *newName, const char *newData, int newSize)
{
    if (newName && newData && newSize > 0) {
        if (name)
            free(name);
        name = __wrap_strdup(newName);
        if (data)
            free(data);
        data = (char *)__wrap_malloc(newSize);
        memcpy(data, newData, newSize);
        size = newSize;
        printf("Adding flat file %s\n", newName);
    }
}

inline VIFlatFileDirectory::VIFlatFileDirectory() : VIFlatFile(VIFLATFILE_DIRECTORY)
{
    parent = 0;
}

inline void VIFlatFileDirectory::Initialize(VIFlatFileDirectory *newParent, const char *newName)
{
    if (newName) {
        parent = newParent;
        if (name)
            free(name);
        name = __wrap_strdup(newName);
    }
}

inline void VIFlatFileDirectory::AddFile(VIFlatFile *file)
{
    if (file)
        files.Add(file);
}

VIFlatFile::VIFlatFile(VIFlatFileType newType)
{
    name = 0;
    data = 0;
    size = -1;
    type = newType;
}

VIFlatFile::~VIFlatFile()
{
    if (name) {
        free(name);
        name = 0;
    }
    if (data) {
        free(data);
        data = 0;
    }
    size = -1;
    type = (VIFlatFileType)0;
}

VIFlatFileDirectory::~VIFlatFileDirectory()
{
    for (ptrint i = files.Begin(); i != files.End();) {
        VIFlatFile *file = ((VIList<VIFlatFile *>::Node *)i)->item;
        ptrint next = files.Erase(i);
        delete file;
        i = next;
    }
}

VIFlatFile *VIFlatFileDirectory::FindFile(const char *path)
{
    if (!path)
        return 0;
    char *copy = __wrap_strdup(path);
    VIFlatFile *found = 0;
    char *part = strtok(copy, "/");
    if (part) {
        for (ptrint i = files.Begin(); i != files.End(); i = files.Next(i)) {
            VIFlatFile *file = ((VIList<VIFlatFile *>::Node *)i)->item;
            if (file && file->name && strcasecmp(part, file->name) == 0) {
                if (file->type == VIFLATFILE_FILE) {
                    found = file;
                    break;
                } else if (file->type == VIFLATFILE_DIRECTORY) {
                    found = ((VIFlatFileDirectory *)file)->FindFile(part + strlen(part) + 1);
                    break;
                }
            }
        }
    }
    free(copy);
    return found;
}

// Makes the directories that are missing on the way to it.
VIFlatFile *VIFlatFileDirectory::MakeFile(const char *path, const char *data, int size)
{
    if (!path)
        return 0;
    char *copy = __wrap_strdup(path);
    VIFlatFile *found = 0;
    char *part = strtok(copy, "/");
    if (part) {
        for (ptrint i = files.Begin(); i != files.End(); i = files.Next(i)) {
            VIFlatFile *file = ((VIList<VIFlatFile *>::Node *)i)->item;
            if (file && file->name && strcasecmp(part, file->name) == 0) {
                if (file->type == VIFLATFILE_FILE) {
                    found = file;
                    break;
                }
                if (file->type == VIFLATFILE_DIRECTORY) {
                    found = ((VIFlatFileDirectory *)file)->MakeFile(part + strlen(part) + 1, data, size);
                    break;
                }
            }
        }
        if (!found) {
            if (!strstr(path, "/")) {
                VIFlatFile *file = new VIFlatFile(VIFLATFILE_FILE);
                file->Initialize(part, data, size);
                AddFile(file);
                found = file;
            } else {
                VIFlatFileDirectory *directory = new VIFlatFileDirectory;
                directory->Initialize(this, part);
                AddFile(directory);
                found = directory->MakeFile(part + strlen(part) + 1, data, size);
            }
        }
    }
    free(copy);
    return found;
}
