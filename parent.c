#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>


int main() {
    int shm_fd = shm_open("/my_shm", O_CREAT | O_RDWR, 0600);
    if (shm_fd < 0) { 
        write(2, "shm_open error\n", 15); 
        exit(1); 
    }
    ftruncate(shm_fd, 1024);
    char *shm_ptr = mmap(NULL, 1024, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) { 
        write(2, "mmap error\n", 11); 
        exit(1); 
    }

    sem_t *sem_parent = sem_open("/sem_parent", O_CREAT, 0600, 0);
    sem_t *sem_child = sem_open("/sem_child", O_CREAT, 0600, 0);

    char filename[256];
    int len = read(0, filename, sizeof(filename) - 1);
    if (len <= 0) {
        exit(1);
    }
    filename[len - 1] = '\0';

    pid_t pid = fork();
    if (pid < 0) { 
        write(2, "fork error\n", 11); 
        exit(1); 
    }
    else if (pid == 0) {
        execl("./child", "child", filename, NULL);
        write(2, "child exec error\n", 17);
        exit(1);
    } else {
        while (1) {
            char buffer[1024];
            int n = read(0, buffer, 1024 - 1);
            if (n <= 0) break;
            buffer[n] = '\0';

            if (strcmp(buffer, "exit\n") == 0) {
                strncpy(shm_ptr, "exit\n", 1024);
                sem_post(sem_child); 
                break;
            }

            strncpy(shm_ptr, buffer, 1024);
            sem_post(sem_child);  
            sem_wait(sem_parent);
        }

        wait(NULL);
        munmap(shm_ptr, 1024);
        shm_unlink("/my_shm");
        sem_close(sem_parent);
        sem_close(sem_child);
        sem_unlink("/sem_parent");
        sem_unlink("/sem_child");
    }
    return 0;
}
