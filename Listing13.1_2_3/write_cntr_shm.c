#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define SHM_KEY 0x12345

// Структура разделяемой памяти
struct shmseg
{
  int cntr;
  // Флаг записи
  int write_complete;
  // Флаг чтения
  int read_complete;
};

int main(int argc, char *argv[])
{
  // Идентификатор разделяемой памяти
  int shmid;

  // Указатель на структуру из разделяемой памяти
  struct shmseg *shmp;

  // счётчик
  int total_count;

  // время прерывания
  int sleep_time;

  // идентификатор процесса
  pid_t pid;

  // Если не передан максимальное значение счётчика
  // Ставим изначально 10000
  if (argc != 2)
  {
    total_count = 10000;
  }
  else
  {
    total_count = atoi(argv[1]);

    // Проверяем, что если максимум счётчика меньше 10000, то
    // все равно ставим 10000
    if (total_count < 10000)
      total_count = 10000;
  }
  printf("Максимальное значение счётчика: %d\n", total_count);
  shmid = shmget(SHM_KEY, sizeof(struct shmseg), 0644 | IPC_CREAT);

  // Обрабатываем ошибку разделения памяти
  if (shmid == -1)
  {
    perror("Не удалось получить id разделяемой памяти\n");
    return 1;
  }
  // доступ к общему сегменту, чтобы получить указатель
  shmp = shmat(shmid, NULL, 0);
  if (shmp == (void *)-1)
  {
    perror("Не удалось получить доступ к разделяемой памяти\n");
    return 1;
  }

  // Ставим изначальное значение счётчика в 0
  shmp->cntr = 0;
  // создали дочерний процесс
  pid = fork();
  /* процесс родитель – однажды запишет */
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
  
  while (shmp->write_complete != 1)
  {
    if (shmp->cntr == -1)
    {
      perror("read");
      return 1;
    }
    sleep(3);
  }
  printf("Читающий процесс: Разделяемая память: 
  счетчик = %d\n", shmp->cntr); 
  printf("Читающий процесс: Чтение завершено, Доступ 
  к разделяемой памяти 
  \n"); 
  shmp->read_complete = 1; 

  // Удаляем разделяемую память из процесса
  if (shmdt(shmp) == -1)
  {
    perror("Не удалось удалить разделяемую память из процесса\n");
    return 1;
  }

  // Удаляем разделяемую память вообще
  if (shmctl(shmid, IPC_RMID, 0) == -1)
  {
    perror("Не удалось удалить разделяемую память\n");
    return 1;
  }
  printf("Пишущий процесс: завершено\n");
  return 0;
}

/* Увеличить счетчик в общей разделяемой памяти total_count с шагом 1 */
void shared_memory_cntr_increment(int pid, struct shmseg *shmp, int total_count)
{
  // Счетчик
  int cntr;
  // Количество раз перезаписи
  int numtimes;
  int sleep_time;

  // Получаем текущее значение счётчика
  cntr = shmp->cntr;

  // Флаг записи ставим в 0
  shmp->write_complete = 0;
  if (pid == 0)
    printf("WRITE_SHM: CHILD: сейчас записываю\n");
  else if (pid > 0)
    printf("WRITE_SHM: PARENT: сейчас записываю\n");

  /* Увеличить счетчик в общей разделяемой памяти
  total_count с шагом 1*/
  for (numtimes = 0; numtimes < total_count; numtimes++)
  {
    // Увеличиваем счётчик
    cntr += 1;
    // Записываем в разделяемую память
    shmp->cntr = cntr;

    /* засыпать на секунду на каждую тысячу раз */
    sleep_time = cntr % 1000;
    if (sleep_time == 0)
      sleep(1);
  }

  // Флаг записи ставим в 1
  shmp->write_complete = 1;
  if (pid == 0)
    printf("SHM_WRITE: CHILD: Запись выполнена\n");
  else if (pid > 0)
    printf("WRITE_SHM: PARENT: Запись выполнена\n");
  return;
}