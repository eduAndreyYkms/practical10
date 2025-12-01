#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <string.h>
#include <math.h>

#define PERMS 0644
struct my_msgbuf {
   long mtype;
   char mtext[200];
};

int main(void) {
   struct my_msgbuf buf;
   struct my_msgbuf buf_resp;
   int msqid;
   int msq_resp_id;
   int toend;
   key_t key;
   key_t key_resp;
   //получаем ключ получения запроса
   if ((key = ftok("msgq.txt", 'B')) == -1) {
      perror("ftok");
      exit(1);
   }

   //получаем ключ отправления ответа
   if ((key_resp = ftok("msgq_resp.txt", 'B')) == -1) {
      perror("ftok");
      exit(1);
   }

   //получаем очередь сообщений для получения запросов
   if ((msqid = msgget(key, PERMS)) == -1) { 
      perror("msgget");
      exit(1);
   }


   //Получаем очередь сообщения для ответов
   if((msq_resp_id = msgget(key_resp, PERMS)) == -1) { 
      perror("msgget");
      exit(1);
   }
   printf("СЕРВИС 2 ЗАПУЩЕН - отправка html страницы.\n");
   
   for(;;) { 
      //получаем сообщение из очереди запросов в буффер
      if (msgrcv(msqid, &buf, sizeof(buf.mtext), 0, 0) == -1) {
         perror("msgrcv");
         exit(1);
      }
      //выводим полученное сообщение
      if(!is_queue(buf.mtext)) {
         printf("СЕРВИС 2: запрос не к нам, перенаправляем дальше\n");
         int len = strlen(buf.mtext);
         msgsnd(msq_resp_id, &buf, len+1, 0);
         continue;
      }
      char message[200] = "";
      int window = 9;
      int buf_len = strlen(buf.mtext);
      strncpy(message, buf.mtext + window, sizeof(message) - 1);
      message[sizeof(message) - 1] = '\0';

      char answer[1024] = "";
      sprintf(answer, "<html><head>\n\t<title>Сервис 2</title>\n<style>\nbody {display: flex;justify-content: center;align-items: center;width: 100vw;height: 100vh;font-family: sans-serif;font-size: 24px;}\n\t</style>\n</head>\n<body>\n\t<h1>%d</h1>\n</body>\n</html>", message);
      sleep(5);
      int answer_len = strlen(answer);
      strcpy(buf_resp.mtext, answer);

      int len_resp = strlen(buf_resp.mtext);
      printf("СЕРВИС 2: отправляем ответ %s\n", "ответ");
      msgsnd(msq_resp_id, &buf_resp, len_resp+1, 0);
   }
   printf("ОЧЕРЕДЬ: закончено получение сообщений.\n");
   system("rm msgq.txt");
   system("rm msgq.txt");
   return 0;
}

int is_queue(char* message) {
  char* start = "service2?";
  int len = strlen(start);
  int i = 0;
  while(i < len) {
    if(message[i] != start[i]) {
      printf("%d - %d\n", message[i], start[i]);
      return 0;
    }
    i += 1;
  }
  return 1;
}

