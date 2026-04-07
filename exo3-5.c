#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
int main()
{
    char **args ;
    pid_t pid ;
    args = malloc (5 * sizeof(char*)) ;
    args[0] = "emacs" ;
    args[2] = NULL ;
    char *fichier ;
    char touche;
    do
    {
        printf("Entrez le nom de fichier a ouvrir: ") ;
        scanf("%s", fichier) ;
        
        args[1] = fichier;
        pid = fork() ;
        if(pid < 0)
        {
            printf("Erreur de creation de processus\n") ;
            exit(1) ;
        }
        if(pid == 0)
        {
            execv("/usr/bin/emacs", args) ;
            return(0) ;
        }
        wait(NULL) ;
        printf("Saisir 'q' pour quitter ou 'c' pour continuer: ") ;
        scanf(" %c", &touche) ;
    } while(touche == 'c' || touche == 'C') ;
    return(0) ;
}