#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        write(2, "usage: child <output_file>\n", 27);
        exit(1);
    }
    int fout = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fout < 0) { 
        write(2, "open file error\n", 16); 
        exit(1); 
    }
    int shm_fd = shm_open("/my_shm", O_RDWR, 0600);
    if (shm_fd < 0) { 
        write(2, "shm_open error\n", 15); 
        exit(1); 
    }
    char *shm_ptr = mmap(NULL, 1024, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) { 
        write(2, "mmap error\n", 11); 
        exit(1); 
    }

    sem_t *sem_parent = sem_open("/sem_parent", 0);
    sem_t *sem_child = sem_open("/sem_child", 0);

    while (1) {
        sem_wait(sem_child); 
        if (strncmp(shm_ptr, "exit\n", 5) == 0) break;

        if (shm_ptr[0] >= 'A' && shm_ptr[0] <= 'Z') {
            write(fout, shm_ptr, strlen(shm_ptr));
        } else {
            write(1, "Not available:  ", 16);
            write(1, shm_ptr, strlen(shm_ptr));
        }

        sem_post(sem_parent); 
    }

    close(fout);
    munmap(shm_ptr, 1024);
    return 0;
}
