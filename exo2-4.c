#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
int main()
{
    pid_t pid_fils ;
    int i;
    for (i=1 ; i<=5 ; i++)
    { 
        pid_fils = fork() ;
        if (pid_fils == -1)
        {
            puts("Erreur de création du nouveau processus");
            exit (1);
        }
        if (pid_fils == 0)
        {
            printf("Je suis le fils %d\n", i) ;
            return(0) ;
        }
    }
    printf("Je suis le père\n") ;
    for(i=1 ; i<=5 ; i++)
    {
        wait(NULL) ;
    }
    
    return(0) ;
}