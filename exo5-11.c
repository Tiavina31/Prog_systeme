#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define TAILLE_BASE 15

// Base de données (tableau d'octets)
unsigned char base_donnees[TAILLE_BASE];

// Variables de synchronisation
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_ecriture = PTHREAD_MUTEX_INITIALIZER;
int nb_lecteurs = 0;  // Compteur de lecteurs actifs

// Statistiques
int total_lectures = 0;
int total_ecritures = 0;
int lectures_actives = 0;
int ecriture_active = 0;

// Mutex pour statistiques
pthread_mutex_t mutex_stats = PTHREAD_MUTEX_INITIALIZER;

// Flag pour arrêt
int programme_actif = 1;

// Fonction pour générer un temps aléatoire
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Initialiser la base de données
void initialiser_base() {
    for(int i = 0; i < TAILLE_BASE; i++) {
        base_donnees[i] = 0;
    }
    printf("Base de données initialisée avec %d octets à 0\n", TAILLE_BASE);
}

// Afficher la base de données
void afficher_base() {
    printf("Base: [");
    for(int i = 0; i < TAILLE_BASE; i++) {
        printf("%3d", base_donnees[i]);
        if(i < TAILLE_BASE - 1) printf(", ");
    }
    printf("]\n");
}

// Fonction de lecture
void lire_base(int id_lecteur, int position) {
    unsigned char valeur = base_donnees[position];
    
    pthread_mutex_lock(&mutex_stats);
    total_lectures++;
    printf("[L%d] 📖 Lecture à position %2d : %3d (0x%02X) - ", 
           id_lecteur, position, valeur, valeur);
    pthread_mutex_unlock(&mutex_stats);
    
    afficher_base();
}

// Fonction d'écriture
void ecrire_base(int id_ecrivain, int position) {
    unsigned char nouvelle_valeur = rand() % 256;
    base_donnees[position] = nouvelle_valeur;
    
    pthread_mutex_lock(&mutex_stats);
    total_ecritures++;
    printf("[E%d] ✏️ Écriture à position %2d : %3d (0x%02X) - ", 
           id_ecrivain, position, nouvelle_valeur, nouvelle_valeur);
    pthread_mutex_unlock(&mutex_stats);
    
    afficher_base();
}

// Thread lecteur (priorité aux lecteurs - famine des écrivains)
void* lecteur(void* arg) {
    int id = *(int*)arg;
    free(arg);
    int lectures_locales = 0;
    
    printf("[L%d] Lecteur créé\n", id);
    
    while(programme_actif) {
        // Attendre un temps aléatoire
        int attente = temps_aleatoire(1, 3);
        printf("[L%d] Attente de %d secondes avant lecture...\n", id, attente);
        
        for(int i = 0; i < attente && programme_actif; i++) {
            sleep(1);
        }
        if(!programme_actif) break;
        
        // Début de la section de lecture
        pthread_mutex_lock(&mutex);
        nb_lecteurs++;
        if(nb_lecteurs == 1) {
            // Premier lecteur : bloque les écrivains
            pthread_mutex_lock(&mutex_ecriture);
        }
        pthread_mutex_unlock(&mutex);
        
        // Lecture effective
        int position = rand() % TAILLE_BASE;
        
        pthread_mutex_lock(&mutex_stats);
        lectures_actives++;
        printf("[L%d] 🔍 Début lecture (position %d) - %d lecteur(s) actif(s)\n", 
               id, position, lectures_actives);
        pthread_mutex_unlock(&mutex_stats);
        
        lire_base(id, position);
        lectures_locales++;
        
        pthread_mutex_lock(&mutex_stats);
        lectures_actives--;
        pthread_mutex_unlock(&mutex_stats);
        
        // Fin de la section de lecture
        pthread_mutex_lock(&mutex);
        nb_lecteurs--;
        if(nb_lecteurs == 0) {
            // Dernier lecteur : libère pour les écrivains
            pthread_mutex_unlock(&mutex_ecriture);
        }
        pthread_mutex_unlock(&mutex);
        
        printf("[L%d] ✅ Fin lecture - Reste %d lecteur(s)\n", id, nb_lecteurs);
    }
    
    printf("[L%d] Lecteur terminé après %d lectures\n", id, lectures_locales);
    return NULL;
}

// Thread écrivain (peut souffrir de famine)
void* ecrivain(void* arg) {
    int id = *(int*)arg;
    free(arg);
    int ecritures_locales = 0;
    
    printf("[E%d] Écrivain créé\n", id);
    
    while(programme_actif) {
        // Attendre un temps aléatoire plus long
        int attente = temps_aleatoire(1, 10);
        printf("[E%d] Attente de %d secondes avant écriture...\n", id, attente);
        
        for(int i = 0; i < attente && programme_actif; i++) {
            sleep(1);
        }
        if(!programme_actif) break;
        
        // Demande d'accès en écriture exclusive
        printf("[E%d] 🔒 Demande d'accès en écriture exclusive...\n", id);
        pthread_mutex_lock(&mutex_ecriture);
        
        // Écriture effective
        int position = rand() % TAILLE_BASE;
        
        pthread_mutex_lock(&mutex_stats);
        ecriture_active = 1;
        printf("[E%d] ✍️ Début écriture (position %d) - ACCÈS EXCLUSIF\n", id, position);
        pthread_mutex_unlock(&mutex_stats);
        
        ecrire_base(id, position);
        ecritures_locales++;
        
        pthread_mutex_lock(&mutex_stats);
        ecriture_active = 0;
        pthread_mutex_unlock(&mutex_stats);
        
        // Libération de l'accès
        pthread_mutex_unlock(&mutex_ecriture);
        
        printf("[E%d] ✅ Fin écriture - Accès libéré\n", id);
    }
    
    printf("[E%d] Écrivain terminé après %d écritures\n", id, ecritures_locales);
    return NULL;
}

// Thread d'affichage des statistiques
void* thread_stats(void* arg) {
    int dernier_lectures = 0;
    int dernier_ecritures = 0;
    
    while(programme_actif) {
        sleep(5);
        
        pthread_mutex_lock(&mutex_stats);
        pthread_mutex_lock(&mutex);
        
        printf("\n╔════════════════════════════════════════════════════════════════╗\n");
        printf("║                      STATISTIQUES                             ║\n");
        printf("╠════════════════════════════════════════════════════════════════╣\n");
        printf("║ Lectures totales    : %-40d ║\n", total_lectures);
        printf("║ Écritures totales   : %-40d ║\n", total_ecritures);
        printf("║ Lectures actives    : %-40d ║\n", lectures_actives);
        printf("║ Écriture active     : %-40s ║\n", ecriture_active ? "OUI" : "NON");
        printf("║ Lecteurs dans file  : %-40d ║\n", 0);  // Pas de file d'attente dans cette version
        printf("║ Écrivains en attente: %-40d ║\n", 0);
        printf("║ Débit (5s)          : L: %3d, E: %3d                           ║\n",
               total_lectures - dernier_lectures, total_ecritures - dernier_ecritures);
        printf("╚════════════════════════════════════════════════════════════════╝\n\n");
        
        dernier_lectures = total_lectures;
        dernier_ecritures = total_ecritures;
        
        pthread_mutex_unlock(&mutex);
        pthread_mutex_unlock(&mutex_stats);
    }
    
    return NULL;
}

int main() {
    pthread_t* lecteurs;
    pthread_t* ecrivains;
    pthread_t stats_thread;
    int N, M;
    
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║     PROBLÈME DES LECTEURS ET RÉDACTEURS (Avec famine)         ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    // Saisie des nombres
    printf("Entrez le nombre de lecteurs (N) : ");
    scanf("%d", &N);
    printf("Entrez le nombre d'écrivains (M) : ");
    scanf("%d", &M);
    
    if(N <= 0 || M <= 0) {
        printf("Erreur: Les nombres doivent être positifs\n");
        return 1;
    }
    
    // Initialisation
    initialiser_base();
    srand(time(NULL));
    
    printf("\n📋 CONFIGURATION :\n");
    printf("   • Base de données : %d octets\n", TAILLE_BASE);
    printf("   • %d lecteur(s)\n", N);
    printf("   • %d écrivain(s)\n", M);
    printf("   • Lecteurs : délai 1-3 secondes\n");
    printf("   • Écrivains : délai 1-10 secondes\n\n");
    
    printf("⚠ SOLUTION AVEC FAMINE DES ÉCRIVAINS :\n");
    printf("   • Plusieurs lecteurs peuvent lire simultanément\n");
    printf("   • Un écrivain a un accès exclusif\n");
    printf("   • Les lecteurs ont la priorité : un écrivain peut attendre indéfiniment\n");
    printf("   • Si des lecteurs arrivent sans cesse, les écrivains ne passent jamais\n\n");
    
    // Allocation
    lecteurs = (pthread_t*)malloc(N * sizeof(pthread_t));
    ecrivains = (pthread_t*)malloc(M * sizeof(pthread_t));
    
    if(!lecteurs || !ecrivains) {
        printf("Erreur d'allocation mémoire\n");
        return 1;
    }
    
    // Création des threads
    printf("🚀 Création des threads...\n");
    
    for(int i = 0; i < N; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&lecteurs[i], NULL, lecteur, id);
    }
    
    for(int i = 0; i < M; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&ecrivains[i], NULL, ecrivain, id);
    }
    
    pthread_create(&stats_thread, NULL, thread_stats, NULL);
    
    printf("\n✓ Système démarré (Ctrl+C pour arrêter)\n");
    printf("════════════════════════════════════════════════════════════════\n\n");
    
    // Laisser tourner
    for(int i = 0; i < 30 && programme_actif; i++) {
        sleep(1);
    }
    
    programme_actif = 0;
    
    // Attente fin des threads
    for(int i = 0; i < N; i++) pthread_join(lecteurs[i], NULL);
    for(int i = 0; i < M; i++) pthread_join(ecrivains[i], NULL);
    pthread_join(stats_thread, NULL);
    
    // Résultats
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                        RÉSULTATS FINAUX                       ║\n");
    printf("╠════════════════════════════════════════════════════════════════╣\n");
    printf("║ Lectures totales  : %-40d ║\n", total_lectures);
    printf("║ Écritures totales : %-40d ║\n", total_ecritures);
    printf("║ Base finale       :                                             ║\n");
    printf("║ ");
    for(int i = 0; i < TAILLE_BASE; i++) {
        printf("%3d ", base_donnees[i]);
    }
    printf("   ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    // Nettoyage
    free(lecteurs);
    free(ecrivains);
    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&mutex_ecriture);
    pthread_mutex_destroy(&mutex_stats);
    
    return 0;
}