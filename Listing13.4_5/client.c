#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Ключ разделяемой памяти
#define SHMKEY (key_t)4321
// Ключ семафора
#define SEMKEY (key_t)9876
// Размер разделяемой памяти
#define SHMSIZE 256
#define PERMS 0600


main()
{
  // Идентификаторы разделяемой памяти и семафора
  int shmid, semid;
  // Указатель на разделяемую память
  char *shmem;

  // Операция семафора, номер семафоре = 0, операция P -1, флаг 0
  struct sembuf oper[1] = {0, -1, 0};

  /* получение разделяемой памяти*/
  if ((shmid = shmget(SHMKEY, SHMSIZE, PERMS)) < 0)
  {
    perror("shmget");
    exit(1);
  }
  printf("Разделяемая память, id: %d\n", shmid);
  /* получение семафора*/
  if ((semid = semget(SEMKEY, 1, PERMS)) < 0)
  {
    perror("Не удалось подключить семафор\n");
    exit(1);
  }
  printf("Семафор, id: %d \n", semid);

  /* присоединение разделяемой памяти*/
  if ((shmem = shmat(shmid, (char *)0, 0)) == (char *)-1)
  {
    perror("Не удалось подключить разделяемую память\n");
    exit(1);
  }
  printf("Attaching shared memory segment\n");
  printf("Asking for access to shared memory region \n");

  // Операция семафора, P, блокировка
  if (semop(semid, &oper[0], 1) < 0)
  {
    perror("semop");
    exit(1);
  }

  // Вывод содержимого разделяемой памяти
  printf("Reading from shared memory region: %s\n", shmem);
  
  // Отсоединение разделяемой памяти
  shmdt(shmem);
  /* уничтожение разделяемой памяти*/
  if (shmctl(shmid, IPC_RMID, (struct shmid_ds *)0) < 0)
  {
    perror("semctl");
    exit(1);
  }
  printf("Releasing shared segment with identifier %d\n", shmid);
  
  /* уничтожение семафора*/
  if (semctl(semid, 0, IPC_RMID, 0) < 0)
  {
    perror("semctl");
    exit(1);
  }
  printf("Releasing semaphore with identifier %d\n", semid);
}