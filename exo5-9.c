#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

// Variables globales
unsigned char buffer = 0;     // Variable globale pour l'octet
int octet_disponible = 0;     // Flag pour savoir si un octet est disponible

// Sémaphores pour la synchronisation
sem_t sem_plein;    // Compte le nombre d'octets disponibles (0 ou 1)
sem_t sem_vide;     // Compte le nombre de places libres (0 ou 1)

// Compteurs pour statistiques
int octets_emis = 0;
int octets_recus = 0;

// Fonction pour générer un temps aléatoire entre min et max secondes
int temps_aleatoire(int min_sec, int max_sec) {
    return (rand() % (max_sec - min_sec + 1)) + min_sec;
}

// Émetteur (producteur)
void* emetteur(void* arg) {
    int iteration = 1;
    
    while(1) {
        int attente = temps_aleatoire(1, 3);
        
        printf("[ÉMETTEUR] Attente de %d secondes avant d'émettre...\n", attente);
        sleep(attente);
        
        // Attendre qu'une place soit libre (buffer vide)
        sem_wait(&sem_vide);
        
        // Produire un octet aléatoire
        buffer = rand() % 256;  // Octet entre 0 et 255
        octets_emis++;
        
        printf("[ÉMETTEUR] ✉ Émission de l'octet #%d : %3d (0x%02X)\n", 
               iteration, buffer, buffer);
        
        // Signaler qu'un octet est disponible
        sem_post(&sem_plein);
        
        iteration++;
        
        // Petite pause pour éviter de surcharger l'affichage
        usleep(100000);
    }
    
    return NULL;
}

// Récepteur (consommateur)
void* recepteur(void* arg) {
    int iteration = 1;
    
    while(1) {
        int attente = temps_aleatoire(1, 3);
        
        printf("[RÉCEPTEUR] Attente de %d secondes avant de lire...\n", attente);
        sleep(attente);
        
        // Attendre qu'un octet soit disponible
        sem_wait(&sem_plein);
        
        // Lire l'octet
        unsigned char octet_lu = buffer;
        octets_recus++;
        
        printf("[RÉCEPTEUR] 📥 Lecture de l'octet #%d : %3d (0x%02X)\n", 
               iteration, octet_lu, octet_lu);
        
        // Vérifier la cohérence
        if(iteration != octets_recus) {
            printf("[RÉCEPTEUR] ⚠ Attention : Désynchronisation détectée !\n");
        }
        
        // Signaler que le buffer est à nouveau libre
        sem_post(&sem_vide);
        
        iteration++;
        
        usleep(100000);
    }
    
    return NULL;
}

// Thread d'affichage des statistiques
void* affichage_statistiques(void* arg) {
    while(1) {
        sleep(5);  // Afficher toutes les 5 secondes
        
        printf("\n╔════════════════════════════════════════════════════════════╗\n");
        printf("║                    STATISTIQUES                            ║\n");
        printf("╠════════════════════════════════════════════════════════════╣\n");
        printf("║ Octets émis   : %-36d ║\n", octets_emis);
        printf("║ Octets reçus  : %-36d ║\n", octets_recus);
        printf("║ Différence    : %-36d ║\n", octets_emis - octets_recus);
        printf("║ État buffer   : %-36s ║\n", 
               octet_disponible ? "occupé" : "libre");
        printf("╚════════════════════════════════════════════════════════════╝\n\n");
    }
    return NULL;
}

int main() {
    pthread_t thread_emetteur, thread_recepteur, thread_stats;
    
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║         PROBLÈME ÉMETTEUR-RÉCEPTEUR (Producteur-Consommateur)  ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    // Initialiser les sémaphores
    // sem_vide = 1 : une place libre au départ
    // sem_plein = 0 : aucun octet disponible au départ
    sem_init(&sem_vide, 0, 1);
    sem_init(&sem_plein, 0, 0);
    
    // Initialiser le générateur aléatoire
    srand(time(NULL));
    
    printf("Configuration :\n");
    printf("  • Buffer : 1 octet (taille = 1)\n");
    printf("  • Émetteur : intervalle aléatoire 1-3 secondes\n");
    printf("  • Récepteur : intervalle aléatoire 1-3 secondes\n");
    printf("  • Synchronisation : Sémaphores (producteur-consommateur)\n");
    printf("  • Garantie : Pas de perte, pas de double lecture\n\n");
    
    printf("Principe de fonctionnement :\n");
    printf("  • sem_vide = nombre de places libres (initialisé à 1)\n");
    printf("  • sem_plein = nombre d'octets disponibles (initialisé à 0)\n");
    printf("  • L'émetteur attend sem_vide avant d'écrire\n");
    printf("  • Le récepteur attend sem_plein avant de lire\n");
    printf("  • Chaque écriture est suivie d'une lecture avant la suivante\n\n");
    
    // Créer les threads
    printf("=== CRÉATION DES THREADS ===\n");
    
    if(pthread_create(&thread_emetteur, NULL, emetteur, NULL) != 0) {
        printf("Erreur lors de la création du thread émetteur\n");
        return 1;
    }
    
    if(pthread_create(&thread_recepteur, NULL, recepteur, NULL) != 0) {
        printf("Erreur lors de la création du thread récepteur\n");
        return 1;
    }
    
    if(pthread_create(&thread_stats, NULL, affichage_statistiques, NULL) != 0) {
        printf("Erreur lors de la création du thread statistiques\n");
        return 1;
    }
    
    printf("✓ Threads créés avec succès\n\n");
    
    printf("════════════════════════════════════════════════════════════════\n");
    printf("                     DÉBUT DE L'EXÉCUTION\n");
    printf("════════════════════════════════════════════════════════════════\n\n");
    
    // Attendre indéfiniment (ou jusqu'à Ctrl+C)
    pthread_join(thread_emetteur, NULL);
    pthread_join(thread_recepteur, NULL);
    pthread_join(thread_stats, NULL);
    
    // Nettoyer
    sem_destroy(&sem_vide);
    sem_destroy(&sem_plein);
    
    return 0;
}