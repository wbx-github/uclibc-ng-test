#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <time.h>
#include <unistd.h>

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

struct timespec ts = {
  .tv_sec = 3468960000,  // 3468960000 2075-12-05 Destination timestamp
  .tv_nsec = 0
};

void print_semid_ds(struct semid_ds *ds) {
    printf("sem_perm.uid: %d\n", ds->sem_perm.uid);
    printf("sem_perm.gid: %d\n", ds->sem_perm.gid);
    printf("sem_perm.cuid: %d\n", ds->sem_perm.cuid);
    printf("sem_perm.cgid: %d\n", ds->sem_perm.cgid);
    printf("sem_perm.mode: %o\n", ds->sem_perm.mode);
    printf("sem_nsems: %d\n", ds->sem_nsems);
    printf("sem_otime: %s", ctime(&ds->sem_otime));
    printf("sem_ctime: %s \n", ctime(&ds->sem_ctime));
}

int main() {
    int semid;
    union semun arg;
    struct semid_ds ds;
    struct timespec ts_init, ts_final;

    /* The post-2038 date only fits into a 64-bit time_t; the ctl mechanics
       below are checked either way.  */
    int time64 = sizeof(time_t) >= 8;
    time_t ref;

    // Save system time
    if (clock_gettime(CLOCK_REALTIME, &ts_init) == -1) {
        perror("Error getting time");
        return 1;
    }
    ref = ts_init.tv_sec;

    if (time64) {
        if (clock_settime(CLOCK_REALTIME, &ts) == -1) { // Set the time to after 2038
            perror("Error setting time");
            return 1;
        }
        ref = ts.tv_sec;
    } else {
        printf("32-bit time_t: skipping the post-2038 part\n");
    }

    // Create a semaphore set
    if ((semid = semget(IPC_PRIVATE, 1, 0666 | IPC_CREAT)) == -1) {
        perror("semget failed");
        exit(1);
    }

    // Get the semid_ds structure
    arg.buf = &ds;
    if (semctl(semid, 0, IPC_STAT, arg) == -1) {
        perror("semctl IPC_STAT failed");
        exit(1);
    }

    // Print the structure contents
    printf("=== semid_ds structure values ===\n");
    print_semid_ds(&ds);

    /* semget() asked for exactly one semaphore.  Reading anything else means
       semid_ds does not match the kernel's layout -- which is how riscv64 was
       found, where sem_nsems read a pad word.  */
    if (ds.sem_nsems != 1) {
        printf("sem_nsems is %lu, expected 1\n", (unsigned long) ds.sem_nsems);
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }

    /* semget() was given 0666 and no umask applies to SysV IPC, so this is
       exactly what has to come back.  */
    if ((ds.sem_perm.mode & 0777) != 0666) {
        printf("sem_perm.mode is %o, expected 666 from semget\n",
               ds.sem_perm.mode & 0777);
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }


    /* One semop, so that sem_otime is set at all -- it printed the epoch in
       every run so far because nothing in this suite ever operated on a
       semaphore.  */
    struct sembuf op = { .sem_num = 0, .sem_op = 1, .sem_flg = 0 };
    if (semop(semid, &op, 1) == -1) {
        perror("semop");
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }
    if (semctl(semid, 0, IPC_STAT, arg) == -1) {
        perror("semctl IPC_STAT after semop failed");
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }
    if ((ds.sem_otime - ref > 60) || (ref - ds.sem_otime > 60)) {
        printf("sem_otime is %ld after semop, reference is %ld\n",
               (long) ds.sem_otime, (long) ref);
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }

    /* Three values that cannot arise by accident: not zero, not what the
       fields held before, and different from each other.  */
    ds.sem_perm.uid  = 1234;
    ds.sem_perm.gid  = 5678;
    ds.sem_perm.mode = 0642;

    if (semctl(semid, 0, IPC_SET, arg) == -1) {
        perror("semctl IPC_SET failed");
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }

    if (semctl(semid, 0, IPC_STAT, arg) == -1) {
        perror("semctl IPC_STAT after IPC_SET failed");
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }
    if ((ds.sem_perm.mode & 0777) != 0642
        || ds.sem_perm.uid != 1234 || ds.sem_perm.gid != 5678) {
        printf("\nafter IPC_SET: uid %d gid %d mode %o, expected 1234 5678 642\n",
               (int) ds.sem_perm.uid, (int) ds.sem_perm.gid,
               ds.sem_perm.mode & 0777);
        semctl(semid, 0, IPC_RMID);
        exit(EXIT_FAILURE);
    }

    // Print the structure contents
    printf("=== semid_ds structure values ===\n");
    print_semid_ds(&ds);

    if ((ds.sem_ctime - ref > 60) || (ref - ds.sem_ctime > 60)) {
        printf("\nSemctl get a error time! \n");
        exit(EXIT_FAILURE);
    }

    // Delete a semaphore
    if (semctl(semid, 0, IPC_RMID) == -1) {
        perror("semctl IPC_RMID failed");
        exit(1);
    }

    // Restore system time
    if (time64) {
        clock_gettime(CLOCK_REALTIME, &ts_final);
        ts_init.tv_sec = ts_init.tv_sec + ts_final.tv_sec - ts.tv_sec;
        clock_settime(CLOCK_REALTIME, &ts_init);
    }

    return 0;
}
