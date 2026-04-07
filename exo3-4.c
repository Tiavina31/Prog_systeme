#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
int main()
{
    char **args ;
    pid_t pid ;
    args = malloc (5 * sizeof(char*)) ;
    args[0] = "cp" ;
    args[1] = "-r" ;
    args[2] = "." ;
    args[4] = NULL ;
    char *destination ;
    char touche;
    do
    {
        printf("Entrez la destination de la copie: ") ;
        scanf("%s", destination) ;
        
        args[3] = destination;
        pid = fork() ;
        if(pid < 0)
        {
            printf("Erreur de creation de processus\n") ;
            exit(1) ;
        }
        if(pid == 0)
        {
            execvp("cp", args) ;
            return(0) ;
        }
        wait(NULL) ;
        printf("Saisir 'q' pour quitter ou 'c' pour continuer: ") ;
        scanf(" %c", &touche) ;
    } while(touche == 'c' || touche == 'C') ;
    return(0) ;
}