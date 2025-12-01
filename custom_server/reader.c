#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>

// Ключ разделяемой памяти
#define SHMKEY (key_t)4321
// Ключ семафора
#define SEMKEY (key_t)9876
// Размер разделяемой памяти
#define SHMSIZE 256

#define PERMS 0644
struct my_msgbuf {
   long mtype;
   char mtext[2048];
};

int main(void) {
   struct my_msgbuf buf;
   int msqid;
   int toend;
   key_t key;
    

   int semid;
   struct sembuf oper[1] = {0, 1, 0};

   if ((semid = semget(SEMKEY, 1, PERMS | IPC_CREAT)) < 0)
   {
      perror("semget");
      exit(1);
   }
   //получаем ключ
   if ((key = ftok("./msgq_resp.txt", 'B')) == -1) {
      perror("ftok");
      exit(1);
   }
   
   //получаем очередь сообщений
   if ((msqid = msgget(key, PERMS)) == -1) { 
      perror("msgget");
      exit(1);
   }
   printf("ОЧЕРЕДЬ: готово для получения сообщений.\n");
   
   for(;;) { 
      //получаем сообщение из очереди в буффер
      if (msgrcv(msqid, &buf, sizeof(buf.mtext), 0, 0) == -1) {
         perror("msgrcv");
         exit(1);
      }
      if(is_service(buf.mtext)) {
        int len = strlen(buf.mtext);
        msgsnd(msqid, &buf, len+1, 0);
        continue;
      }
      //выводим полученное сообщение
      printf("ПОЛУЧЕН ОТВЕТ: %s\n", buf.mtext);
      if (semop(semid, &oper[0], 1) < 0)
      {
         perror("semop");
         exit(1);
      }
      toend = strcmp(buf.mtext,"end");
      if (toend == 0)
      break;
   }
   printf("ОЧЕРЕДЬ: закончено получение сообщений.\n");
   system("rm msgq.txt");
   return 0;
}

int is_service(char* message) {
  char* start = "service";
  int i = 0;
  while(message[i] != '\0') {
      if(message[i] != start[i]) {
          return 0;
      }
      i += 1;
  }
  return 1;
}