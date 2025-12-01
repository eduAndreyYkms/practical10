#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>


#define SHM_KEY 0x12345
#define SEM_KEY 0x54321
#define MAX_TRIES 20


struct shmseg
{
  int cntr;
  int write_complete;
  int read_complete;
};


void shared_memory_cntr_increment(int, struct shmseg *, int);


void remove_semaphore();
int main(int argc, char *argv[])
{
  // Идентификатор разделяемой памяти
  int shmid;
  // Указатель на структуру из разделяемой памяти
  struct shmseg *shmp;
  
  // максимум счётчика
  int total_count;
  int sleep_time;
  pid_t pid;

  //Если не передан максимум счётчика в аргментах, 
  //устанавливаем его в 10000
  if (argc != 2)
    total_count = 10000;
  else
  {
    total_count = atoi(argv[1]);

    // Проверяем, что если максимум счётчика меньше 10000, то все равно ставим 10000
    if (total_count < 10000)
      total_count = 10000;
  }
  printf("Максимум счётчика %d\n", total_count);

  // Получаем идентификатор разделяемой памяти
  shmid = shmget(SHM_KEY, sizeof(struct shmseg), 0644 | IPC_CREAT);

  // Обрабатываем ошибку разделения памяти
  if (shmid == -1)
  {
    perror("Не удалось получить разделяемую память\n");
    return 1;
  }
  /* Доступ к разделяемой памяти, чтобы получить указатель на нее */
  shmp = shmat(shmid, NULL, 0);
  if (shmp == (void *)-1)
  {
    perror("Доступ к разделяемой памяти: \n");
    return 1;
  }

  // Ставим изначальное значение счётчика в 0
  shmp->cntr = 0;

  // Создаем дочерний процесс
  pid = fork();

  /* Родительский процесс – однажды запишет */
  if (pid > 0)
  {
    // Родитель
    shared_memory_cntr_increment(pid, shmp, total_count);
  }
  else if (pid == 0)
  {
    // Дочерний
    shared_memory_cntr_increment(pid, shmp, total_count);
    return 0;
  }
  else
  {
    perror("Ошибка разделения процессов\n");
    return 1;
  }

  // Ожидаем завершения чтения
  while (shmp->read_complete != 1)
    sleep(1);

  if (shmdt(shmp) == -1)
  {
    perror("Не удалось удалить разделяемую память для текущего процесса\n");
    return 1;
  }
  if (shmctl(shmid, IPC_RMID, 0) == -1)
  {
    perror("shmctl");
    return 1;
  }
  printf("Не удалось удалить разделяемую память\n");

  //удаляем семафор
  remove_semaphore();
  return 0;
}


/* Увеличить счетчик разделяемой памяти total_count с шагом 1*/
void shared_memory_cntr_increment(int pid, struct shmseg *shmp, int total_count)
{
  // Счетчик
  int cntr;

  // Количество раз перезаписи
  int numtimes;
  int sleep_time;

  // Идентификатор семафора
  int semid;

  // Структура семафора
  struct sembuf sem_buf;

  // Структура информации о семафоре
  struct semid_ds buf;
  int tries;
  int retval;

  //Создаем семафор
  //Указываем ключ семафора и количество семафоров (один семафор)
  //Указываем флаги на создание и исключение, если уже был создан
  semid = semget(SEM_KEY, 1, IPC_CREAT | IPC_EXCL | 0666);

  /* Получил семафор */
  if (semid >= 0)
  {
    printf("Первый процесс\n");
    // Установка семафора в 1, операция V
    sem_buf.sem_op = 1;
    sem_buf.sem_flg = 0;
    // Указываем номер семафора 0
    sem_buf.sem_num = 0;

    //Обновляем семафор
    retval = semop(semid, &sem_buf, 1);
    if (retval == -1)
    {
      perror("Операция над семафором: ");
      return;
    }
  }
  //Если семафор уже был создан
  else if (errno == EEXIST)
  {
    // Уже другой процесс это получил
    int ready = 0;
    printf("Второй процесс\n");

    // Получаем идентификатор семафора
    semid = semget(SEM_KEY, 1, 0);
    if (semid < 0)
    {
      perror("Семафор GET: ");
      return;
    }
    /* Ожидание ресурса */

    // Не делаем никаких операций над семафором
    sem_buf.sem_num = 0;
    sem_buf.sem_op = 0;
    sem_buf.sem_flg = SEM_UNDO;
    retval = semop(semid, &sem_buf, 1);
    if (retval == -1)
    {
      perror("Семафор закрыт!: ");
      return;
    }
  }
  sem_buf.sem_num = 0;

  //Операция P
  sem_buf.sem_op = -1; /* Распределение ресурсов */
  sem_buf.sem_flg = SEM_UNDO;
  retval = semop(semid, &sem_buf, 1);
  if (retval == -1)
  {
    perror("Семафор закрыт!: ");
    return;
  }
  cntr = shmp->cntr;
  shmp->write_complete = 0;
  if (pid == 0)
    printf("WRITE_SHM: CHILD: Now writing\n");
  else if (pid > 0)
    printf("WRITE_SHM: PARENT: Now writing\n");
  // printf("SHM_CNTR is %d\n", shmp->cntr);
  /*
  Увеличение счетчика в разделяемой памяти
  total_count с шагом 1 */
  for (numtimes = 0; numtimes < total_count; numtimes++)
  {
    cntr += 1;
    shmp->cntr = cntr;
  }
  shmp->write_complete = 1;

  //Операция V
  sem_buf.sem_op = 1; /* освобождение ресурса*/
  retval = semop(semid, &sem_buf, 1);
  if (retval == -1)
  {
    perror("Семафор закрыт!\n");
    return;
  }
  if (pid == 0)
    printf("WRITE_SHM: CHILD: Запись выполнена\n");
  else if (pid > 0)
    printf("WRITE_SHM: PARENT: Запись выполнена\n");
  return;
}


void remove_semaphore()
{
  int semid;
  int retval;
  semid = semget(SEM_KEY, 1, 0);
  if (semid < 0)
  {
    perror("Удаление семафора: Семафор GET: ");
    return;
  }
  retval = semctl(semid, 0, IPC_RMID);
  if (retval == -1)
  {
    perror("Удаление семафора: Семафор CTL: ");
    return;
  }
  return;
}