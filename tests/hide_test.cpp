#include <dirent.h>
#include <cstdio>
#include <cstring>

int main() {
    int count = 0;
    if (DIR *dir = opendir("/home")) {
        while (dirent *e = readdir(dir))
            if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) ++count;
        closedir(dir);
    }
    puts(count ? "Home folders READABLE" : "Home folders HIDDEN");
}
