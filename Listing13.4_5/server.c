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


union semnum
{
  int val;
  struct semid_ds *buff;
  unsigned short *array;
};
main()
{
  // Объявление идентификаторов разделяемой памяти и семафора
  int shmid, semid;

  // Объявление указателя на разделяемую память
  char line[128], *shmem;
  // Объявление массива структур sembuf для операций с семафорами

  /*
    struct sembuf {
      unsigned short sem_num;  // Номер семафора в наборе (0 - первый)
      short sem_op;            // Операция: что делаем? (1 - операция V)
      short sem_flg;           // Флаги (0 - обычное поведение)
  };
  */
  struct sembuf oper[1] = {0, 1, 0};

  // Объявление переменной union semnum
  union semnum arg;

  /* создаем разделяемую память*/
  if ((shmid = shmget(SHMKEY, SHMSIZE, PERMS | IPC_CREAT)) < 0)
  {
    perror("Не удалось получить разделяемую память\n");
    exit(1);
  }
  printf("Разделяемая память, id: %d\n", shmid);
  /* создаем семафор*/
  if ((semid = semget(SEMKEY, 1, PERMS | IPC_CREAT)) < 0)
  {
    perror("semget");
    exit(1);
  }
  printf("Семафор, id: %d \n", semid);
  arg.val = 0;
  /* инициализация семафора перед захватом ресурса (locking) */
  if (semctl(semid, 0, SETVAL, arg) < 0)
  {
    perror("semctl");
    exit(1);
  }
  printf("Initializing semaphore to lock\n");

  /* присоединяем разделяемую память*/
  if ((shmem = shmat(shmid, (char *)0, 0)) == (char *)1)
  {
    perror("Не удалось подключить разделяемую память в процесс\n");
    exit(1);
  }
  printf("Добавляем строку в разделяемую память\n Введите строку:");

  //Получаем введённую строку в буффер line из стандартного ввода
  fgets(line, sizeof(line), stdin);

  // Добавляем символ конца строки в конец строки
  line[strlen(line) - 1] = '\0';

  /* записываем сообщение в разделяемую память*/
  strcpy(shmem, line);

  printf("Записано в разделяемую память: %s\n", line);

  /* Делаем разделяемую память доступной для чтения, операция V*/
  if (semop(semid, &oper[0], 1) < 0)
  {
    perror("semop");
    exit(1);
  }
  shmdt(shmem);
  printf("Releasing shared memory region\n");
}