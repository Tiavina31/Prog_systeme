#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
int main()
{
    pid_t pid_fils1 ;
    pid_t pid_fils2 ;
    pid_fils1 = fork() ;
    if (pid_fils1 == -1)
    {
        puts("Erreur de création du nouveau processus");
        exit (1);
    }
    if (pid_fils1 == 0)
    {
        printf("Je suis le fils 1\n") ;
    }
    else 
    {
        pid_fils2 = fork() ;
        if (pid_fils2 < 0)
        {
            puts("Erreur de création du nouveau processus");
            return(0) ;
        }
        if (pid_fils2 == 0)
        {
            printf("Je suis le fils 2\n") ;
        }
        else
        {
            printf("Je suis le père\n") ;
        }
    }
    wait(NULL) ;
    wait(NULL) ;
    
    return(0) ;
}