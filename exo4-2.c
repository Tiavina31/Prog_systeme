#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/wait.h>

#define TAILLE_MAX 256
int main(int argc, char *argv[])
{
    int tube[2] ;
    pid_t pid ;
    FILE *fichier ;
    char mot_recherche[TAILLE_MAX] ;
    char mot_fichier[TAILLE_MAX] ;
    int trouve = 0 ;
    if(argc != 2)
    {
        printf("Manque d'argument\n") ;
        exit(1) ;
    }
    
    //Creation du tube
    if(pipe(tube) == -1)
    {
        printf("Erreur tube\n") ;
        exit(1) ;
    }

    pid = fork() ;
    if(pid == -1)
    {
        printf("Erreur fork\n") ;
        exit(1) ;
    }
    if(pid == 0)
    {
        close(tube[0]) ;
        printf("Entrez le mot a rechercher: ");
        if(fgets(mot_recherche, TAILLE_MAX, stdin)==NULL)
        {
            printf("Erreur de la saisie\n") ;
            exit(1) ;
        }
    

        //Enlever le "\n"
        mot_recherche[strcspn(mot_recherche, "\n")] = '\0' ;
        write(tube[1], mot_recherche, strlen(mot_recherche) + 1) ;

        //Attendre la reponse du pere
        int resultat;
        read(tube[0], &resultat, sizeof(int)) ;

        if(resultat == 1)
        {
            printf("Resultat: le mot '%s' a ete trouve dans le fichier\n", mot_recherche) ;
        }
        else
        {
            printf("Resultat: le mot '%s' n'a pas ete trouve dans le fichier\n", mot_recherche) ;
        }
        close(tube[1]) ;
        exit(0) ; 
    }
    else
    {
        close(tube[1]) ;

        read(tube[0], mot_recherche, TAILLE_MAX) ;

        fichier = fopen(argv[1], "r") ;
        if(fichier == NULL)
        {
            printf("Erreur de l'ouverture de fichier\n");
            int erreur = 0;
            write(tube[1], &erreur, sizeof(int)) ;
            exit(1) ; 
        }
        trouve = 0 ;
        while(fscanf(fichier, "%s", mot_fichier) == 1)
        {
            if(strcmp(mot_fichier, mot_recherche) == 0)
            {
                trouve = 1 ;
                break ;
            }
        }
        fclose(fichier) ;
        write(tube[1], &trouve, sizeof(int)) ;

        wait(NULL) ;
        close(tube[0]) ;
    }   
    return(0) ;
}