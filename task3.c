#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <signal.h>
#include <time.h>



int main (int argc ,char *argv[]){

      
   if(argc==1){
        printf("%s","I need at least an integer\n");
        return 1;
   }
   
   char *endptr;
   errno=0;
   long v = strtol(argv[1],&endptr,10);
   int N =(int)v;

   if(errno!=0||*endptr!='\0'||v<=0){
       printf("%s","I need an integer\n");
       return 1;
   }

   enum {ROUND_ROBIN,RANDOM} mode = ROUND_ROBIN;

   if(argc==2 || (argc==3 & strcmp(argv[2],"-round-robin")==0)){
         printf("round-robin\n");
	 mode =ROUND_ROBIN;
   }else if(argc==3 & strcmp(argv[2],"-random")==0){
        printf("random\n");
	mode = RANDOM;
   }else {
 	printf("I don't know the order you gave me\n");
   } 
   
   srand(time(NULL));
   //δέσμευση μνήμης για πίνακα με pid
   pid_t *child_pids =malloc(N*sizeof(pid_t));
   if(child_pids==NULL){
       printf("%s","Malloc failled");
       return 1;
   }
   int to_child[N][2];
   int from_child[N][2];

   for(int i=0;i<N;i++){

      if(pipe(to_child[i])==-1||pipe(from_child[i])==-1){
         perror("Had trouble with pipes");
	 exit(1);
      }



      pid_t child=fork();
      if(child<0){
        printf("%s","fork failed\n");
	free(child_pids);
	return 1;
      }else if(child==0){
         
	 pid_t pid=getpid();
         printf("my pid is %d\n",pid);
	 close(from_child[i][0]);
	 close(to_child[i][1]);
	 int current =-1;
	 while(1){

		 fd_set readfds;
		 FD_ZERO(&readfds);
		 FD_SET(to_child[i][0],&readfds);

		 struct timeval timeout;
		 timeout.tv_sec =5;
		 timeout.tv_usec =0;

		 int activity = select(to_child[i][0]+1,&readfds,NULL,NULL,&timeout);
		 if(activity>0&&FD_ISSET(to_child[i][0],&readfds)){
		 	ssize_t r=read(to_child[i][0],&current,sizeof(int));
			if(r<0) break;
		 }else if(activity==0&&current!=-1){
		 	current*=2;
			write(from_child[i][1],&current,sizeof(int));
		 }
	 }
	 close(to_child[i][0]);
	 close(from_child[i][1]);
         exit(0);
      
      
      }else{
         child_pids[i]=child;
	 close(to_child[i][0]);
	 close(from_child[i][1]);
      }

   }

  for(int j=0;j<N;j++){
        printf("%d - %d\n",j,child_pids[j]);
  }

     



  char input[100];
  int helper=0;



  while(1){   
   fd_set readfds;
   FD_ZERO(&readfds);
   FD_SET(STDIN_FILENO,&readfds);
   int maxfd = STDIN_FILENO;

   for(int a=0;a<N;a++){
   	FD_SET(from_child[a][0],&readfds);
	if(from_child[a][0]>maxfd){
		maxfd=from_child[a][0];
	}
   }
   int activity =select(maxfd+1,&readfds,NULL,NULL,NULL);
   if(activity==-1){
   	printf("Had trouble with select");
	break;
   }
   if(FD_ISSET(STDIN_FILENO,&readfds)){
    if(fgets(input,sizeof(input),stdin)==NULL){
       break;
    }
    input[strcspn(input,"\n")]='\0';

    if(strcmp(input,"help")==0){
   	printf("Type a number to send job to a child\n");
    }else if(strcmp(input,"exit")==0){
   	for(int j=0;j<N;j++){
	      if(kill(child_pids[j],SIGTERM)==0){
	          printf("sent to %d sigterm\n ",child_pids[j]);
	      }else{
	        printf("Had trouble to kill child with pid %d\n",child_pids[j]);
	      }
	}
	for(int k=0;k<N;k++){
		int status;
		waitpid(child_pids[k],&status,0);
		printf("child with pid %d died\n",child_pids[k]);
	}
	printf("All the children are dead\n");
	      break;
    }else{
   	char *endptr2;
	long order =strtol(input,&endptr2,10);
	if(*endptr2=='\0'){
		int selected_child;
		if(mode==ROUND_ROBIN){
			selected_child=helper;
			helper=(helper+1) %N;
		}else{
			selected_child=rand() %N;
		}

		write(to_child[selected_child][1],&order,sizeof(int));
		printf("[Parent] Assigned %ld to child %d\n",order,selected_child);


	}
   
       else{
        	printf("Unknown command\n");
       }
    }
   }
   for(int d=0;d<N;d++){
   	if(FD_ISSET(from_child[d][0],&readfds)){
		int result;
		ssize_t r=read(from_child[d][0],&result,sizeof(int));
		if(r>0){
	 		printf("[Parent] Received result %d from child %d\n",result,d);
		}
        }
   }

 }

  free(child_pids);
  printf("The parent is dead too\n");
  return 0;
}
                                                                                                      


      
