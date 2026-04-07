#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <termios.h>
#include <stdbool.h>

// Structure pour un tableau
typedef struct {
    int *tableau;
    int nb_elements;
    char nom[10];
} Tableau;

// Structure pour les paramètres de recherche d'inclusion
typedef struct {
    Tableau *t1;
    Tableau *t2;
    int resultat;
} InclusionParams;

// Variable globale pour le flag d'annulation
volatile bool annulation = false;
pthread_mutex_t mutex_annulation = PTHREAD_MUTEX_INITIALIZER;

// Fonction pour configurer l'entrée non-bloquante
void configurer_entree_non_bloquante() {
    struct termios term;
    tcgetattr(STDIN_FILENO, &term);
    term.c_lflag &= ~ICANON;  // Mode non canonique
    term.c_lflag &= ~ECHO;    // Désactiver l'écho
    tcsetattr(STDIN_FILENO, TCSANOW, &term);
}

// Fonction pour restaurer l'entrée normale
void restaurer_entree() {
    struct termios term;
    tcgetattr(STDIN_FILENO, &term);
    term.c_lflag |= ICANON;
    term.c_lflag |= ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &term);
}

// Fonction du thread qui initialise un tableau avec des valeurs aléatoires
void* initialiser_tableau(void* arg) {
    Tableau *tab = (Tableau*)arg;
    
    srand(time(NULL) ^ (pthread_self() * 12345));
    
    printf("[%s] Début de l'initialisation de %d éléments\n", tab->nom, tab->nb_elements);
    
    for(int i = 0; i < tab->nb_elements; i++) {
        tab->tableau[i] = rand() % 100;
    }
    
    printf("[%s] Initialisation terminée\n", tab->nom);
    printf("[%s] Contenu : ", tab->nom);
    for(int i = 0; i < tab->nb_elements; i++) {
        printf("%d ", tab->tableau[i]);
    }
    printf("\n");
    
    return NULL;
}

// Fonction qui vérifie si T1 est inclus dans T2
int est_inclus(Tableau *t1, Tableau *t2) {
    // Pour chaque élément de T1
    for(int i = 0; i < t1->nb_elements; i++) {
        bool trouve = false;
        
        // Chercher l'élément dans T2
        for(int j = 0; j < t2->nb_elements; j++) {
            if(t1->tableau[i] == t2->tableau[j]) {
                trouve = true;
                break;
            }
        }
        
        // Si un élément n'est pas trouvé, T1 n'est pas inclus
        if(!trouve) {
            return 0;
        }
    }
    return 1;
}

// Thread de recherche d'inclusion
void* rechercher_inclusion(void* arg) {
    InclusionParams *params = (InclusionParams*)arg;
    
    printf("\n=== DÉBUT DE LA RECHERCHE D'INCLUSION ===\n");
    printf("Vérification si %s est inclus dans %s\n", params->t1->nom, params->t2->nom);
    
    params->resultat = est_inclus(params->t1, params->t2);
    
    return NULL;
}

// Thread qui surveille la touche 'A'
void* surveiller_annulation(void* arg) {
    char c;
    
    while(1) {
        if(read(STDIN_FILENO, &c, 1) > 0) {
            if(c == 'A' || c == 'a') {
                pthread_mutex_lock(&mutex_annulation);
                annulation = true;
                pthread_mutex_unlock(&mutex_annulation);
                
                printf("\n\n=== ANNULATION DEMANDÉE PAR L'UTILISATEUR ===\n");
                printf("Appui sur la touche 'A' détecté. Arrêt du programme...\n");
                exit(0);
            }
        }
        usleep(100000); // Vérifier toutes les 100ms
    }
    return NULL;
}

int main() {
    pthread_t thread_t1, thread_t2, thread_inclusion, thread_surveillance;
    Tableau T1, T2;
    InclusionParams inclusion_params;
    int taille1, taille2;
    
    printf("=== PROGRAMME DE VÉRIFICATION D'INCLUSION DE TABLEAUX ===\n");
    printf("Appuyez sur 'A' à tout moment pour annuler le programme\n\n");
    
    // Saisie des tailles des tableaux
    printf("Entrez la taille du tableau T1 (plus petit) : ");
    scanf("%d", &taille1);
    printf("Entrez la taille du tableau T2 (plus grand) : ");
    scanf("%d", &taille2);
    
    // Vérification que T1 est plus petit que T2
    if(taille1 >= taille2) {
        printf("Erreur : T1 doit être plus petit que T2 !\n");
        return 1;
    }
    
    // Initialisation des structures
    T1.nb_elements = taille1;
    T2.nb_elements = taille2;
    snprintf(T1.nom, sizeof(T1.nom), "T1");
    snprintf(T2.nom, sizeof(T2.nom), "T2");
    
    // Allocation mémoire
    T1.tableau = (int*)malloc(taille1 * sizeof(int));
    T2.tableau = (int*)malloc(taille2 * sizeof(int));
    
    if(T1.tableau == NULL || T2.tableau == NULL) {
        printf("Erreur d'allocation mémoire\n");
        free(T1.tableau);
        free(T2.tableau);
        return 1;
    }
    
    // Configurer l'entrée non-bloquante pour la surveillance
    configurer_entree_non_bloquante();
    
    // Créer le thread de surveillance de la touche 'A'
    if(pthread_create(&thread_surveillance, NULL, surveiller_annulation, NULL) != 0) {
        printf("Erreur lors de la création du thread de surveillance\n");
        restaurer_entree();
        free(T1.tableau);
        free(T2.tableau);
        return 1;
    }
    
    printf("\n=== CRÉATION DES TABLEAUX EN PARALLÈLE ===\n");
    
    // Créer les threads pour initialiser les deux tableaux en parallèle
    if(pthread_create(&thread_t1, NULL, initialiser_tableau, &T1) != 0) {
        printf("Erreur lors de la création du thread pour T1\n");
        restaurer_entree();
        free(T1.tableau);
        free(T2.tableau);
        return 1;
    }
    
    if(pthread_create(&thread_t2, NULL, initialiser_tableau, &T2) != 0) {
        printf("Erreur lors de la création du thread pour T2\n");
        restaurer_entree();
        free(T1.tableau);
        free(T2.tableau);
        return 1;
    }
    
    // Attendre que les deux tableaux soient initialisés
    pthread_join(thread_t1, NULL);
    pthread_join(thread_t2, NULL);
    
    printf("\n=== LES DEUX TABLEAUX SONT INITIALISÉS ===\n");
    
    // Vérifier si annulation a été demandée
    pthread_mutex_lock(&mutex_annulation);
    if(annulation) {
        pthread_mutex_unlock(&mutex_annulation);
        restaurer_entree();
        free(T1.tableau);
        free(T2.tableau);
        return 0;
    }
    pthread_mutex_unlock(&mutex_annulation);
    
    // Préparer les paramètres pour le thread d'inclusion
    inclusion_params.t1 = &T1;
    inclusion_params.t2 = &T2;
    inclusion_params.resultat = 0;
    
    // Créer le thread pour vérifier l'inclusion
    if(pthread_create(&thread_inclusion, NULL, rechercher_inclusion, &inclusion_params) != 0) {
        printf("Erreur lors de la création du thread d'inclusion\n");
        restaurer_entree();
        free(T1.tableau);
        free(T2.tableau);
        return 1;
    }
    
    // Attendre la fin de la recherche
    pthread_join(thread_inclusion, NULL);
    
    // Afficher le résultat
    printf("\n=== RÉSULTAT DE L'INCLUSION ===\n");
    if(inclusion_params.resultat == 1) {
        printf("✓ Le tableau %s est COMPLÈTEMENT inclus dans %s\n", T1.nom, T2.nom);
        printf("RÉPONSE : 1\n");
    } else {
        printf("✗ Le tableau %s n'est PAS inclus dans %s\n", T1.nom, T2.nom);
        printf("RÉPONSE : 0\n");
    }
    
    // Nettoyer
    restaurer_entree();
    free(T1.tableau);
    free(T2.tableau);
    
    printf("\n=== FIN NORMALE DU PROGRAMME ===\n");
    return 0;
}