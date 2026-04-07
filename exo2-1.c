#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
int main()
{
    pid_t pid_fils ;
    pid_fils = fork() ;
    if (pid_fils == -1)
    {
        puts("Erreur de création du nouveau processus");
        exit (1);
    }
    if (pid_fils == 0)
    {
        printf("Je suis le fils\n") ;
    }
    else 
    {
        printf("Je suis le père\n") ;
    }
    
    return(0) ;
}