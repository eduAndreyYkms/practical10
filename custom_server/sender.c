#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>


#define SHMKEY (key_t)4321
// Ключ семафора
#define SEMKEY (key_t)9876
// Размер разделяемой памяти
#define SHMSIZE 256
#define PERMS 0644

union semnum
{
  int val;
  struct semid_ds *buff;
  unsigned short *array;
};

struct my_msgbuf {
   long mtype;
   char mtext[200];
};

int main(void) {
   struct my_msgbuf buf;
   int msqid;
   int msqid_resp;
   int len;
   key_t key;
   key_t key_resp;

   int semid;
   struct sembuf oper[1] = {0, -1, 0};
   union semnum arg;

   if ((semid = semget(SEMKEY, 1, PERMS | IPC_CREAT)) < 0)
   {
      perror("semget");
      exit(1);
   }

   arg.val = 0;
   if (semctl(semid, 0, SETVAL, arg) < 0)
   {
      perror("semctl");
      exit(1);
   }

   //Создаем файл для очереди отправки
   system("touch msgq.txt");

   //Создаем файл для очереди получения
   system("touch msgq_resp.txt");

   //получаем ключ
   if ((key = ftok("msgq.txt", 'B')) == -1) {
      perror("не смогли получить очередь");
      exit(1);
   }

   if((key_resp = ftok("msgq_resp.txt", 'B')) == -1) {
      perror("не смогли получить очередь для получения ответов");
      exit(1);
   }

   //создаем очередь
   if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1) {
      perror("не удалось создать очередь");
      exit(1);
   }

   if((msqid_resp=msgget(key_resp, PERMS | IPC_CREAT )) == -1) {
      perror("не удалось создать очередь для получения ответов");
      exit(1);
   }

   //отправляем сообщения
   printf("ОЧЕРЕДЬ: готово к отправке.\n");
   printf("Это очередь сообщений в сервисе, для отправки сообщения в первый сервис начните сообщение с service1?\n");
   printf("Для отправки сообщения во второй сервис начните сообщение с service2?\n");
   printf("Для отправки сообщения в третий сервис начните сообщение с service3?\n");
   printf("Вводите текст через Enter, ^D для выхода:\n");
   
   buf.mtype = 1; /* we don't really care in this case */
   
   //Пока вводимые данные не пустые
   while(fgets(buf.mtext, sizeof buf.mtext, stdin) != NULL) {
      len = strlen(buf.mtext);
      buf.mtext[len] = '\0';
      printf("ОТПРАВИТЕЛЬ: отправлено сообщение - %s", buf.mtext);
      if (msgsnd(msqid, &buf, len+1, 0) == -1) /* +1 for '\0' */
      perror("msgsnd");
      // Операция семафора, P, блокировка
      if (semop(semid, &oper[0], 1) < 0)
      {
         perror("semop");
         exit(1);
      }
   }
   strcpy(buf.mtext, "end");
   len = strlen(buf.mtext);
   if (msgsnd(msqid, &buf, len+1, 0) == -1) /* +1 for '\0' */
   perror("msgsnd");
   
   if (msgctl(msqid, IPC_RMID, NULL) == -1) {
      perror("msgctl");
      exit(1);
   }
   printf("ОЧЕРЕДЬ: отправка сообщений окончена.\n");
   /* уничтожение семафора*/
   if (semctl(semid, 0, IPC_RMID, 0) < 0)
   {
      perror("semctl");
      exit(1);
   }
   return 0;
}
