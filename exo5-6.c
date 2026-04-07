#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

#define N 100

// Variables globales
double tableau[N];
int programme_actif = 1;

// Mutex pour protéger l'accès au tableau
pthread_mutex_t mutex_tableau = PTHREAD_MUTEX_INITIALIZER;

// Fonction pour générer un nombre aléatoire entre min et max
double aleatoire_double(double min, double max) {
    return min + ((double)rand() / RAND_MAX) * (max - min);
}

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Fonction pour initialiser le tableau
void initialiser_tableau() {
    // Initialiser le générateur aléatoire
    srand(time(NULL));
    
    // Remplir le tableau avec des valeurs aléatoires entre 0 et 100
    for(int i = 0; i < N; i++) {
        tableau[i] = aleatoire_double(0.0, 100.0);
    }
    
    // Mettre à 0 les extrémités
    tableau[0] = 0.0;
    tableau[N-1] = 0.0;
}

// Fonction pour afficher le tableau
void afficher_tableau() {
    printf("\n[");
    for(int i = 0; i < N; i++) {
        printf("%.2f", tableau[i]);
        if(i < N-1) printf(", ");
        if((i+1) % 10 == 0 && i < N-1) {
            printf("\n ");
        }
    }
    printf("]\n");
}

// Thread 1 : Remplace chaque élément par la moyenne de ses voisins
void* thread_moyenne(void* arg) {
    double nouveau_tableau[N];
    
    while(programme_actif) {
        // Attendre un temps aléatoire entre 1 et 3 secondes
        int attente = temps_aleatoire(1, 3);
        printf("[MOYENNE] Début du calcul des moyennes (attente préalable: %d sec)\n", attente);
        sleep(attente);
        
        // Protéger l'accès au tableau pour la lecture
        pthread_mutex_lock(&mutex_tableau);
        
        // Calculer les nouvelles valeurs dans un tableau temporaire
        printf("[MOYENNE] Calcul des moyennes en cours...\n");
        for(int i = 1; i < N-1; i++) {
            nouveau_tableau[i] = (tableau[i-1] + tableau[i] + tableau[i+1]) / 3.0;
        }
        
        // Appliquer les modifications
        for(int i = 1; i < N-1; i++) {
            tableau[i] = nouveau_tableau[i];
        }
        
        printf("[MOYENNE] Mise à jour terminée\n");
        
        pthread_mutex_unlock(&mutex_tableau);
        
        // Petite pause pour éviter de surcharger le CPU
        usleep(100000);
    }
    
    return NULL;
}

// Thread 2 : Affiche le tableau toutes les 4 secondes
void* thread_affichage(void* arg) {
    int iteration = 1;
    
    while(programme_actif) {
        // Attendre 4 secondes
        sleep(4);
        
        // Protéger l'accès au tableau pour l'affichage
        pthread_mutex_lock(&mutex_tableau);
        
        printf("\n╔════════════════════════════════════════════════════════════════╗\n");
        printf("║                    AFFICHAGE DU TABLEAU (itération %d)              ║\n", iteration++);
        printf("╚════════════════════════════════════════════════════════════════╝\n");
        printf("Taille du tableau: %d éléments\n", N);
        printf("Valeurs extrêmes: tableau[0] = %.2f, tableau[99] = %.2f\n", tableau[0], tableau[N-1]);
        
        afficher_tableau();
        
        // Afficher quelques statistiques
        double somme = 0;
        for(int i = 0; i < N; i++) {
            somme += tableau[i];
        }
        printf("Moyenne du tableau: %.2f\n", somme / N);
        
        pthread_mutex_unlock(&mutex_tableau);
    }
    
    return NULL;
}

// Fonction pour gérer l'arrêt propre du programme
void arret_propre(int signum) {
    printf("\n\n[SIGNAL] Arrêt demandé par l'utilisateur (Ctrl+C)\n");
    programme_actif = 0;
}

int main() {
    pthread_t thread_moy, thread_aff;
    
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║     PROGRAMME DE LISSAGE DE TABLEAU PAR MOYENNE MOBILE        ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    // Initialiser le tableau
    printf("Initialisation du tableau de %d éléments...\n", N);
    initialiser_tableau();
    
    printf("Tableau initialisé avec succès !\n");
    printf("  • tableau[0] = %.2f\n", tableau[0]);
    printf("  • tableau[99] = %.2f\n", tableau[N-1]);
    printf("  • Autres valeurs: aléatoires entre 0 et 100\n\n");
    
    // Afficher le tableau initial
    printf("=== TABLEAU INITIAL ===\n");
    afficher_tableau();
    printf("\n");
    
    // Créer le thread de calcul des moyennes
    if(pthread_create(&thread_moy, NULL, thread_moyenne, NULL) != 0) {
        printf("Erreur lors de la création du thread de calcul des moyennes\n");
        return 1;
    }
    
    // Créer le thread d'affichage
    if(pthread_create(&thread_aff, NULL, thread_affichage, NULL) != 0) {
        printf("Erreur lors de la création du thread d'affichage\n");
        return 1;
    }
    
    printf("=== THREADS CRÉÉS AVEC SUCCÈS ===\n");
    printf("• Thread 1: Calcule les moyennes toutes les 1-3 secondes\n");
    printf("• Thread 2: Affiche le tableau toutes les 4 secondes\n");
    printf("• Appuyez sur Ctrl+C pour arrêter le programme\n\n");
    
    // Attendre que l'utilisateur arrête le programme
    printf("Le programme tourne...\n");
    
    // Boucle principale (on attend indéfiniment)
    while(programme_actif) {
        sleep(1);
    }
    
    // Attendre la fin des threads
    pthread_join(thread_moy, NULL);
    pthread_join(thread_aff, NULL);
    
    printf("\n=== FIN DU PROGRAMME ===\n");
    
    // Détruire le mutex
    pthread_mutex_destroy(&mutex_tableau);
    
    return 0;
}