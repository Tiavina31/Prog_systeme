#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<time.h>
int main()
{
    pid_t pid_fils1 ,pid_fils2 ;
    int duree_fils1, duree_fils2 ;
    time_t debut, fin ;
    srand(time(NULL)) ;
    duree_fils1 = (rand() % 10) + 1 ;    //Nombre aleatoire entre 1 et 10
    duree_fils2 = (rand() % 10) + 1 ;
    printf("La duree du sommeil fils 1: %d\n", duree_fils1) ;
    printf("La duree du sommeil fils 2: %d\n", duree_fils2) ;

    debut = time(NULL) ;

    pid_fils1 = fork() ;

    if (pid_fils1 == -1)
    {
        puts("Erreur de création du nouveau processus");
        exit (1);
    }
    if (pid_fils1 == 0)
    {
        printf("Je suis le fils 1\n") ;
        sleep(duree_fils1) ;
        return(0) ;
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
            sleep(duree_fils2) ;
            return(0) ;
        }
    }
    wait(NULL) ;
    wait(NULL) ;
    fin = time(NULL) ;
    printf("La duree totale est %ld\n", fin - debut) ;
    
    return(0) ;
}