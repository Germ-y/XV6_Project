#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "memlayout.h"
#include "mmu.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "proc.h"
#include "syscall.h"

int
main()
{
    char buf[BSIZE];
    int fd, blocks;

    fd = open("big.file", O_CREATE | O_WRONLY);

    if (fd < 0) {
        printf(1, "bigfile: cannnot open big.file for writing\n");
        exit();
    }

    blocks = 0;
    while (1) {
        *(int *)buf = blocks;
        int cc = write(fd, buf, sizeof(buf));
        if (cc <= 0)
            break;
        blocks++;
        if (blocks % 100 == 0)
            printf(1, ".");
    }

    printf(1, "\nwrote %d blocks\n", blocks);
    if (blocks != 16523) {
        printf(1, "bigfile: file is too small\n");
        exit();
    }

    close(fd);
    exit();
}
