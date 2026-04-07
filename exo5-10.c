#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define TAILLE_BUFFER 10

// Structure du buffer LIFO (stack)
typedef struct {
    unsigned char buffer[TAILLE_BUFFER];
    int sommet;  // Indice du sommet (-1 = vide)
} BufferLIFO;

// Variables globales
BufferLIFO buffer;
int programme_actif = 1;

// Sémaphores pour la synchronisation
sem_t sem_plein;     // Compte le nombre d'objets disponibles
sem_t sem_vide;      // Compte le nombre de places libres

// Mutex pour protéger l'accès au buffer (nécessaire pour LIFO)
pthread_mutex_t mutex_buffer = PTHREAD_MUTEX_INITIALIZER;

// Statistiques globales
int total_produits = 0;
int total_consommes = 0;
int producteurs_actifs = 0;
int consommateurs_actifs = 0;

// Mutex pour les statistiques
pthread_mutex_t mutex_stats = PTHREAD_MUTEX_INITIALIZER;

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Initialiser le buffer LIFO
void buffer_init() {
    buffer.sommet = -1;
}

// Ajouter un octet dans le buffer LIFO (stack)
int buffer_push(unsigned char valeur) {
    if(buffer.sommet >= TAILLE_BUFFER - 1) {
        return -1;  // Buffer plein
    }
    buffer.sommet++;
    buffer.buffer[buffer.sommet] = valeur;
    return 0;  // Succès
}

// Retirer un octet du buffer LIFO (stack)
int buffer_pop(unsigned char* valeur) {
    if(buffer.sommet < 0) {
        return -1;  // Buffer vide
    }
    *valeur = buffer.buffer[buffer.sommet];
    buffer.sommet--;
    return 0;  // Succès
}

// Afficher l'état actuel du buffer
void afficher_buffer() {
    printf("Buffer [");
    for(int i = 0; i <= buffer.sommet; i++) {
        printf("%3d", buffer.buffer[i]);
        if(i < buffer.sommet) printf(", ");
    }
    for(int i = buffer.sommet + 1; i < TAILLE_BUFFER; i++) {
        printf("   ");
        if(i < TAILLE_BUFFER - 1) printf(", ");
    }
    printf("] (sommet=%d, %d/%d places utilisées)\n", 
           buffer.sommet, buffer.sommet + 1, TAILLE_BUFFER);
}

// Thread producteur
void* producteur(void* arg) {
    int id = *(int*)arg;
    free(arg);
    int produits_locaux = 0;
    
    printf("[P%d] Producteur créé\n", id);
    
    while(programme_actif) {
        // Attendre un temps aléatoire
        int attente = temps_aleatoire(1, 3);
        printf("[P%d] Attente de %d secondes avant de produire...\n", id, attente);
        
        for(int i = 0; i < attente && programme_actif; i++) {
            sleep(1);
        }
        if(!programme_actif) break;
        
        // Produire un octet aléatoire
        unsigned char produit = rand() % 256;
        
        // Attendre qu'une place soit disponible
        printf("[P%d] Demande de place dans le buffer...\n", id);
        sem_wait(&sem_vide);
        
        // Accéder au buffer en exclusion mutuelle
        pthread_mutex_lock(&mutex_buffer);
        
        if(buffer_push(produit) == 0) {
            produits_locaux++;
            
            pthread_mutex_lock(&mutex_stats);
            total_produits++;
            printf("[P%d] ✅ Produit #%d : %3d (0x%02X) - ", 
                   id, total_produits, produit, produit);
            pthread_mutex_unlock(&mutex_stats);
            
            afficher_buffer();
        } else {
            printf("[P%d] ❌ Erreur : Buffer plein alors que sem_vide > 0 !\n", id);
            sem_post(&sem_vide);  // Rendre la place
        }
        
        pthread_mutex_unlock(&mutex_buffer);
        
        // Signaler qu'un objet est disponible
        sem_post(&sem_plein);
    }
    
    printf("[P%d] Producteur terminé après %d productions\n", id, produits_locaux);
    
    pthread_mutex_lock(&mutex_stats);
    producteurs_actifs--;
    pthread_mutex_unlock(&mutex_stats);
    
    return NULL;
}

// Thread consommateur
void* consommateur(void* arg) {
    int id = *(int*)arg;
    free(arg);
    int consommations_locales = 0;
    
    printf("[C%d] Consommateur créé\n", id);
    
    while(programme_actif) {
        // Attendre un temps aléatoire
        int attente = temps_aleatoire(1, 3);
        printf("[C%d] Attente de %d secondes avant de consommer...\n", id, attente);
        
        for(int i = 0; i < attente && programme_actif; i++) {
            sleep(1);
        }
        if(!programme_actif) break;
        
        // Attendre qu'un objet soit disponible
        printf("[C%d] Demande d'objet dans le buffer...\n", id);
        sem_wait(&sem_plein);
        
        // Accéder au buffer en exclusion mutuelle
        pthread_mutex_lock(&mutex_buffer);
        
        unsigned char consomme;
        if(buffer_pop(&consomme) == 0) {
            consommations_locales++;
            
            pthread_mutex_lock(&mutex_stats);
            total_consommes++;
            printf("[C%d] 📥 Consommation #%d : %3d (0x%02X) - ", 
                   id, total_consommes, consomme, consomme);
            pthread_mutex_unlock(&mutex_stats);
            
            afficher_buffer();
        } else {
            printf("[C%d] ❌ Erreur : Buffer vide alors que sem_plein > 0 !\n", id);
            sem_post(&sem_plein);  // Rendre l'objet
        }
        
        pthread_mutex_unlock(&mutex_buffer);
        
        // Signaler qu'une place est libre
        sem_post(&sem_vide);
    }
    
    printf("[C%d] Consommateur terminé après %d consommations\n", id, consommations_locales);
    
    pthread_mutex_lock(&mutex_stats);
    consommateurs_actifs--;
    pthread_mutex_unlock(&mutex_stats);
    
    return NULL;
}

// Thread d'affichage des statistiques
void* thread_stats(void* arg) {
    int dernier_produits = 0;
    int dernier_consommes = 0;
    
    while(programme_actif) {
        sleep(5);
        
        pthread_mutex_lock(&mutex_stats);
        pthread_mutex_lock(&mutex_buffer);
        
        printf("\n╔════════════════════════════════════════════════════════════════════╗\n");
        printf("║                        STATISTIQUES                               ║\n");
        printf("╠════════════════════════════════════════════════════════════════════╣\n");
        printf("║ Total produits     : %-42d ║\n", total_produits);
        printf("║ Total consommés    : %-42d ║\n", total_consommes);
        printf("║ Différence (stock) : %-42d ║\n", total_produits - total_consommes);
        printf("║ État buffer        : %d/%d places occupées                          ║\n", 
               buffer.sommet + 1, TAILLE_BUFFER);
        printf("║ Producteurs actifs : %-42d ║\n", producteurs_actifs);
        printf("║ Consommateurs actifs: %-42d ║\n", consommateurs_actifs);
        printf("║ Débit (5s)         : Prod: %3d, Cons: %3d                         ║\n",
               total_produits - dernier_produits, total_consommes - dernier_consommes);
        printf("╚════════════════════════════════════════════════════════════════════╝\n\n");
        
        dernier_produits = total_produits;
        dernier_consommes = total_consommes;
        
        pthread_mutex_unlock(&mutex_buffer);
        pthread_mutex_unlock(&mutex_stats);
    }
    
    return NULL;
}

int main() {
    pthread_t* threads_producteurs;
    pthread_t* threads_consommateurs;
    pthread_t thread_stats_id;
    int N, M;
    
    printf("╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║     PROBLÈME DES PRODUCTEURS-CONSOMMATEURS (BUFFER LIFO)          ║\n");
    printf("╚════════════════════════════════════════════════════════════════════╝\n\n");
    
    // Saisie des nombres
    printf("Entrez le nombre de producteurs (N) : ");
    scanf("%d", &N);
    printf("Entrez le nombre de consommateurs (M) : ");
    scanf("%d", &M);
    
    if(N <= 0 || M <= 0) {
        printf("Erreur: Les nombres doivent être positifs\n");
        return 1;
    }
    
    // Initialisation
    buffer_init();
    sem_init(&sem_vide, 0, TAILLE_BUFFER);  // TAILLE_BUFFER places libres
    sem_init(&sem_plein, 0, 0);              // 0 objet disponible
    srand(time(NULL));
    
    producteurs_actifs = N;
    consommateurs_actifs = M;
    
    printf("\n📋 CONFIGURATION :\n");
    printf("   • Buffer LIFO de taille %d\n", TAILLE_BUFFER);
    printf("   • %d producteur(s)\n", N);
    printf("   • %d consommateur(s)\n", M);
    printf("   • Délai aléatoire : 1-3 secondes entre actions\n");
    printf("   • Synchronisation : Sémaphores (plein/vide) + Mutex\n\n");
    
    printf("✅ PRINCIPE DE SOLUTION :\n");
    printf("   • sem_vide = nombre de places libres (initialisé à %d)\n", TAILLE_BUFFER);
    printf("   • sem_plein = nombre d'objets disponibles (initialisé à 0)\n");
    printf("   • Mutex pour protéger l'accès au buffer (opérations LIFO)\n");
    printf("   • Producteur : sem_wait(vide) → push → sem_post(plein)\n");
    printf("   • Consommateur : sem_wait(plein) → pop → sem_post(vide)\n\n");
    
    // Allocation des tableaux de threads
    threads_producteurs = (pthread_t*)malloc(N * sizeof(pthread_t));
    threads_consommateurs = (pthread_t*)malloc(M * sizeof(pthread_t));
    
    if(!threads_producteurs || !threads_consommateurs) {
        printf("Erreur d'allocation mémoire\n");
        return 1;
    }
    
    // Création des threads producteurs
    printf("🚀 Création des %d producteurs...\n", N);
    for(int i = 0; i < N; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        if(pthread_create(&threads_producteurs[i], NULL, producteur, id) != 0) {
            printf("Erreur création producteur %d\n", i+1);
            return 1;
        }
    }
    
    // Création des threads consommateurs
    printf("🚀 Création des %d consommateurs...\n", M);
    for(int i = 0; i < M; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        if(pthread_create(&threads_consommateurs[i], NULL, consommateur, id) != 0) {
            printf("Erreur création consommateur %d\n", i+1);
            return 1;
        }
    }
    
    // Création du thread de statistiques
    pthread_create(&thread_stats_id, NULL, thread_stats, NULL);
    
    printf("\n✓ Tous les threads sont en cours d'exécution\n");
    printf("════════════════════════════════════════════════════════════════════\n");
    printf("                     DÉBUT DE L'EXÉCUTION\n");
    printf("════════════════════════════════════════════════════════════════════\n\n");
    
    // Laisser tourner pendant 30 secondes puis arrêter
    printf("Le programme va tourner pendant 30 secondes...\n");
    printf("Appuyez sur Ctrl+C pour arrêter plus tôt\n\n");
    
    for(int i = 0; i < 30 && programme_actif; i++) {
        sleep(1);
    }
    
    programme_actif = 0;
    
    // Attendre la fin des threads
    for(int i = 0; i < N; i++) {
        pthread_join(threads_producteurs[i], NULL);
    }
    for(int i = 0; i < M; i++) {
        pthread_join(threads_consommateurs[i], NULL);
    }
    pthread_join(thread_stats_id, NULL);
    
    // Résultats finaux
    printf("\n╔════════════════════════════════════════════════════════════════════╗\n");
    printf("║                        RÉSULTATS FINAUX                           ║\n");
    printf("╠════════════════════════════════════════════════════════════════════╣\n");
    printf("║ Total produits     : %-42d ║\n", total_produits);
    printf("║ Total consommés    : %-42d ║\n", total_consommes);
    printf("║ Objets restants    : %-42d ║\n", total_produits - total_consommes);
    printf("║ Buffer final       : %d/%d places occupées                          ║\n",
           buffer.sommet + 1, TAILLE_BUFFER);
    printf("╚════════════════════════════════════════════════════════════════════╝\n");
    
    // Nettoyage
    free(threads_producteurs);
    free(threads_consommateurs);
    sem_destroy(&sem_vide);
    sem_destroy(&sem_plein);
    pthread_mutex_destroy(&mutex_buffer);
    pthread_mutex_destroy(&mutex_stats);
    
    return 0;
}