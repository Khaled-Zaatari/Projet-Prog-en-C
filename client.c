/*
 * étudiants : El Zaatari Khaled, Ben Said Zaineb
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"


/************************************************************************
 * chaines possibles pour le premier paramètre de la ligne de commande
 ************************************************************************/
#define TK_STOP        "stop"             // arrêter le master
#define TK_HOW_MANY    "howmany"          // combien d'éléments dans l'ensemble
#define TK_MINIMUM     "min"              // valeur minimale de l'ensemble
#define TK_MAXIMUM     "max"              // valeur maximale de l'ensemble
#define TK_EXIST       "exist"            // test d'existence d'un élément, et nombre d'exemplaires
#define TK_SUM         "sum"              // somme de tous les éléments
#define TK_INSERT      "insert"           // insertion d'un élément
#define TK_INSERT_MANY "insertmany"       // insertions de plusieurs éléments aléatoires
#define TK_PRINT       "print"            // debug : demande aux master/workers d'afficher les éléments
#define TK_LOCAL       "local"            // lancer un calcul local (sans master) en multi-thread


/************************************************************************
 * structure stockant les paramètres du client
 * - les infos pour communiquer avec le master
 * - les infos pour effectuer le travail (cf. ligne de commande)
 *   (note : une union permettrait d'optimiser la place mémoire)
 ************************************************************************/
typedef struct {
    // communication avec le master
    //TODO
    int semId;
    int fdToMaster;
    int fdFromMaster;
    // infos pour le travail à faire (récupérées sur la ligne de commande)
    int order;     // ordre de l'utilisateur (cf. CM_ORDER_* dans client_master.h)
    float elt;     // pour CM_ORDER_EXIST, CM_ORDER_INSERT, CM_ORDER_LOCAL
    int nb;        // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float min;     // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float max;     // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    int nbThreads; // pour CM_ORDER_LOCAL
} Data;


/************************************************************************
 * Usage
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usages : %s <ordre> [[[<param1>] [<param2>] ...]]\n", exeName);
    fprintf(stderr, "   $ %s " TK_STOP "\n", exeName);
    fprintf(stderr, "          arrêt master\n");
    fprintf(stderr, "   $ %s " TK_HOW_MANY "\n", exeName);
    fprintf(stderr, "          combien d'éléments dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MINIMUM "\n", exeName);
    fprintf(stderr, "          plus petite valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MAXIMUM "\n", exeName);
    fprintf(stderr, "          plus grande valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_EXIST " <elt>\n", exeName);
    fprintf(stderr, "          l'élement <elt> est-il présent dans l'ensemble ?\n");
    fprintf(stderr, "   $ %s " TK_SUM "\n", exeName);
    fprintf(stderr, "           somme des éléments de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT " <elt>\n", exeName);
    fprintf(stderr, "          ajout de l'élement <elt> dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT_MANY " <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          ajout de <nb> élements (dans [<min>,<max>[) aléatoires dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_PRINT "\n", exeName);
    fprintf(stderr, "          affichage trié (dans la console du master)\n");
    fprintf(stderr, "   $ %s " TK_LOCAL " <nbThreads> <elt> <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          combien d'exemplaires de <elt> dans <nb> éléments (dans [<min>,<max>[)\n"
                    "          aléatoires avec <nbThreads> threads\n");

    if (message != NULL)
        fprintf(stderr, "message :\n    %s\n", message);

    exit(EXIT_FAILURE);
}


/************************************************************************
 * Analyse des arguments passés en ligne de commande
 ************************************************************************/
static void parseArgs(int argc, char * argv[], Data *data)
{
    data->order = CM_ORDER_NONE;

    if (argc == 1)
        usage(argv[0], "Il faut préciser une commande");

    // première vérification : la commande est-elle correcte ?
    if (strcmp(argv[1], TK_STOP) == 0)
        data->order = CM_ORDER_STOP;
    else if (strcmp(argv[1], TK_HOW_MANY) == 0)
        data->order = CM_ORDER_HOW_MANY;
    else if (strcmp(argv[1], TK_MINIMUM) == 0)
        data->order = CM_ORDER_MINIMUM;
    else if (strcmp(argv[1], TK_MAXIMUM) == 0)
        data->order = CM_ORDER_MAXIMUM;
    else if (strcmp(argv[1], TK_EXIST) == 0)
        data->order = CM_ORDER_EXIST;
    else if (strcmp(argv[1], TK_SUM) == 0)
        data->order = CM_ORDER_SUM;
    else if (strcmp(argv[1], TK_INSERT) == 0)
        data->order = CM_ORDER_INSERT;
    else if (strcmp(argv[1], TK_INSERT_MANY) == 0)
        data->order = CM_ORDER_INSERT_MANY;
    else if (strcmp(argv[1], TK_PRINT) == 0)
        data->order = CM_ORDER_PRINT;
    else if (strcmp(argv[1], TK_LOCAL) == 0)
        data->order = CM_ORDER_LOCAL;
    else
        usage(argv[0], "commande inconnue");

    // deuxième vérification : nombre de paramètres correct ?
    if ((data->order == CM_ORDER_STOP) && (argc != 2))
        usage(argv[0], TK_STOP " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_HOW_MANY) && (argc != 2))
        usage(argv[0], TK_HOW_MANY " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MINIMUM) && (argc != 2))
        usage(argv[0], TK_MINIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MAXIMUM) && (argc != 2))
        usage(argv[0], TK_MAXIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_EXIST) && (argc != 3))
        usage(argv[0], TK_EXIST " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_SUM) && (argc != 2))
        usage(argv[0], TK_SUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_INSERT) && (argc != 3))
        usage(argv[0], TK_INSERT " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_INSERT_MANY) && (argc != 5))
        usage(argv[0], TK_INSERT_MANY " : il faut 3 arguments après la commande");
    if ((data->order == CM_ORDER_PRINT) && (argc != 2))
        usage(argv[0], TK_PRINT " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_LOCAL) && (argc != 7))
        usage(argv[0], TK_LOCAL " : il faut 5 arguments après la commande");

    // extraction des arguments
    if (data->order == CM_ORDER_EXIST)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT_MANY)
    {
        data->nb = strtol(argv[2], NULL, 10);
        data->min = strtof(argv[3], NULL);
        data->max = strtof(argv[4], NULL);
        if (data->nb < 1)
            usage(argv[0], TK_INSERT_MANY " : nb doit être strictement positif");
        if (data->max < data->min)
            usage(argv[0], TK_INSERT_MANY " : max ne doit pas être inférieur à min");
    }
    else if (data->order == CM_ORDER_LOCAL)
    {
        data->nbThreads = strtol(argv[2], NULL, 10);
        data->elt = strtof(argv[3], NULL);
        data->nb = strtol(argv[4], NULL, 10);
        data->min = strtof(argv[5], NULL);
        data->max = strtof(argv[6], NULL);
        if (data->nbThreads < 1)
            usage(argv[0], TK_LOCAL " : nbThreads doit être strictement positif");
        if (data->nb < 1)
            usage(argv[0], TK_LOCAL " : nb doit être strictement positif");
        if (data->max <= data->min)
            usage(argv[0], TK_LOCAL " : max ne doit être strictement supérieur à min");
    }
}


/************************************************************************
 * Partie multi-thread
 ************************************************************************/
//TODO Une structure pour les arguments à passer à un thread (aucune variable globale autorisée)

typedef struct {
    float *tab;                     // tableau dont tous les threads listent mais aucun ne le modifie
    int start;                      //premiere case
    int end;                        //case qui suit la derniere case
    float elt;                      // element a compter
    int *result;                    // pointeur vers le compteur partage par tous les threads
    pthread_mutex_t *mutex;         // mutex pour protéger l'acces au compteur partage
} ThreadData;

//TODO
// Code commun à tous les threads
// Un thread s'occupe d'une portion du tableau et compte en interne le nombre de fois
// où l'élément recherché est présent dans cette portion. On ajoute alors,
// en section critique, ce nombre au compteur partagé par tous les threads.
// Le compteur partagé est la variable "result" de "lauchThreads".
// A vous de voir les paramètres nécessaires  (aucune variable globale autorisée)
//END TODO

void *codeThread(void *arg)
{
    ThreadData *threadData = (ThreadData *)arg;
    int compte = 0;
    int ret;

    for (int i = threadData->start; i < threadData->end; i++) {
        if (threadData->tab[i] == threadData->elt) {
            compte++;
        }
    }

    ret = pthread_mutex_lock(threadData->mutex);
    myassert(ret == 0, "Erreur lors du verrouillage du mutex");
    *(threadData->result) += compte;
    ret = pthread_mutex_unlock(threadData->mutex);
    myassert(ret == 0, "Erreur lors du déverrouillage du mutex");

    return NULL;
}

void lauchThreads(const Data *data)
{
    //TODO déclarations nécessaires : mutex, ...
    //TODO lancement des threads
    //TODO attente de la fin des threads

    //muted qui protege le compteur partage entre les threads
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    int result = 0;     // compteur partage entre les threads
    float *tab = ut_generateTab(data->nb, data->min, data->max, 0);


    // un identifiant (pthread_t) et une structure de paramètres par thread ;
    // le nombre de threads est choisi par l'utilisateur, donc on alloue avec malloc
    pthread_t *tabId = malloc(data->nbThreads * sizeof(pthread_t));
    myassert(tabId != NULL, "erreur lors de l'allocation du tableau de threads");
    ThreadData *datas = malloc(data->nbThreads * sizeof(ThreadData));
    myassert(datas != NULL, "erreur lors de l'allocation du tableau de données pour les threads");


    // découpage du tableau en portions disjointes : nb / nbThreads cases chacune,
    // et les premiers threads en prennent une de plus si la division ne tombe pas juste
    int taille = data->nb / data->nbThreads;
    int reste = data->nb % data->nbThreads;
    int debut = 0;
    for (int i = 0; i < data->nbThreads; i++)
    {
        int fin = debut + taille;
        if (i < reste)
            fin++;
        datas[i].tab = tab;         //tous les threads lisent le meme tableau
        datas[i].start = debut;
        datas[i].end = fin;
        datas[i].elt = data->elt;   //l'element a compter
        datas[i].result = &result;  //le compteur partage entre les threads
        datas[i].mutex = &mutex;    //le mutex partage
        debut = fin;                //la portion suivante commence ou celle d'avant s'est arrete
    }

    // lancement des threads
    for (int i = 0; i < data->nbThreads; i++)
    {
        int ret = pthread_create(&(tabId[i]), NULL, codeThread, &(datas[i]));
        myassert(ret == 0, "création d'un thread");
    }

    // attente de la fin des threads
    for (int i = 0; i < data->nbThreads; i++)
    {
        int ret = pthread_join(tabId[i], NULL);
        myassert(ret == 0, "attente d'un thread");
    }
    


    // résultat (result a été rempli par les threads)
    // affichage du tableau si pas trop gros
    if (data->nb <= 20)
    {
        printf("[");
        for (int i = 0; i < data->nb; i++)
        {
            if (i != 0)
                printf(" ");
            printf("%g", tab[i]);
        }
        printf("]\n");
    }
    // recherche linéaire pour vérifier
    int nbVerif = 0;
    for (int i = 0; i < data->nb; i++)
    {
        if (tab[i] == data->elt)
            nbVerif ++;
    }
    printf("Elément %g présent %d fois (%d attendu)\n", data->elt, result, nbVerif);
    if (result == nbVerif)
        printf("=> ok ! le résultat calculé par les threads est correct\n");
    else
        printf("=> PB ! le résultat calculé par les threads est incorrect\n");

    //TODO libération des ressources
    int ret = pthread_mutex_destroy(&mutex);
    myassert(ret == 0, "Erreur lors de la destruction du mutex");
    free(datas);
    free(tabId);
    free(tab);
}


/************************************************************************
 * Partie communication avec le master
 ************************************************************************/
// envoi des données au master
void sendData(const Data *data)
{
    //TODO
    // - envoi de l'ordre au master (cf. CM_ORDER_* dans client_master.h)
    // - envoi des paramètres supplémentaires au master (pour CM_ORDER_EXIST,
    //   CM_ORDER_INSERT et CM_ORDER_INSERT_MANY)
    //END TODO
    ut_write(data->fdToMaster, &data->order, sizeof(int));
    
    //envoie des parametres
    if(data->order == CM_ORDER_EXIST){
        ut_write(data->fdToMaster, &data->elt, sizeof(float));
    }
    else if(data->order == CM_ORDER_INSERT){
        ut_write(data->fdToMaster, &data->elt, sizeof(float));
    }
    else if(data->order == CM_ORDER_INSERT_MANY){
        float *tab = ut_generateTab(data->nb, data->min, data->max, 0);
        ut_write(data->fdToMaster, &data->nb, sizeof(int));
        ut_write(data->fdToMaster, tab, data->nb * sizeof(float));
        free(tab);
    }
}

//lit le code de reponse du master
static int recieveAnswerCode(const Data *data)
{
    int answer;

    ut_read(data->fdFromMaster, &answer, sizeof(int));
    return answer;
}

// attente de la réponse du master
void receiveAnswer(const Data *data)
{
    //TODO
    // - récupération de l'accusé de réception du master (cf. CM_ANSWER_* dans client_master.h)
    // - selon l'ordre et l'accusé de réception :
    //      . récupération de données supplémentaires du master si nécessaire
    // - affichage du résultat
    //END TODO

    switch(data->order){
        case CM_ORDER_STOP:
            myassert(recieveAnswerCode(data) == CM_ANSWER_STOP_OK, "Erreur lors de l'arrêt du master");
            printf("Master arrêté\n");
            break;
        case CM_ORDER_EXIST:
        {
            if(recieveAnswerCode(data) == CM_ANSWER_EXIST_NO){
                printf("element %g : absent \n", data->elt);
            }
            else{
                int card;
                ut_read(data->fdFromMaster, &card, sizeof(int));
                printf("element %g : present en %d exemplaire(s) \n", data->elt, card);
            }
        }
        break;
        case CM_ORDER_HOW_MANY:
        {
            myassert(recieveAnswerCode(data) == CM_ANSWER_HOW_MANY_OK, "reponse inattendue du master");
            int nb, distinct;
            ut_read(data->fdFromMaster, &nb, sizeof(int));
            ut_read(data->fdFromMaster, &distinct, sizeof(int));
            printf("Il y a %d elements \n", nb);
            printf("Il y a %d elements distincts \n", distinct);
        }
        break;
        case CM_ORDER_MINIMUM:
        {
            if(recieveAnswerCode(data) == CM_ANSWER_MINIMUM_EMPTY){
                printf("Minimum: l'senble est vide : \n");
            }
            else{
                float min;
                ut_read(data->fdFromMaster, &min, sizeof(float));
                printf("Minimum: %g \n", min);
            }
        }
        break;
        case CM_ORDER_MAXIMUM:
        {
            if(recieveAnswerCode(data) == CM_ANSWER_MAXIMUM_EMPTY){
                printf("Maximum: l'ensemble est vide :( \n");
            }
            else{
                float max;
                ut_read(data->fdFromMaster, &max, sizeof(float));
                printf("Maximum: %g \n", max);
            }
        }
        break;
        case CM_ORDER_SUM:
        {
            myassert(recieveAnswerCode(data) == CM_ANSWER_SUM_OK, "reponse inattendue du master");
            float sum;
            ut_read(data->fdFromMaster, &sum, sizeof(float));
            printf("somme des elements: %g \n", sum);
        }
        break;    
        case CM_ORDER_PRINT:
            myassert(recieveAnswerCode(data) == CM_ANSWER_PRINT_OK, "reponse inattendue du master");
            printf("affichage des elements (cf.console master) \n");
        break;
        case CM_ORDER_INSERT:
        {
            myassert(recieveAnswerCode(data) == CM_ANSWER_INSERT_OK, "reponse inattendu du master");
            printf("insertion de l'element %g : ok \n", data-> elt);
        }
        break;
        case CM_ORDER_INSERT_MANY:
        {
            myassert(recieveAnswerCode(data) == CM_ANSWER_INSERT_MANY_OK, "reponse inattendue du master");
            printf("inserttion des %d elements : ok \n", data->nb);
        }
        break;
        default:
            //TODO
        break;
    }
}

//entre en section critique puis overture des tubes
static void connectToMaster(Data *data)
{
    data->semId = cm_getSemaphores();
    cm_semWait(data->semId, CM_SEM_MUTEX); //on entre en sction critique

    //mm ordre d'ouverture que master.c
    data->fdToMaster = open(CM_PIPE_C2M, O_WRONLY);
    myassert(data->fdToMaster != -1, "Erreur lors de l'ouverture du tube d'entree");

    data->fdFromMaster = open(CM_PIPE_M2C, O_RDONLY);
    myassert(data->fdFromMaster != -1, "Erreur lors de l'ouverture du tube de sortie");
}

//sort de la section critique puis fermeture des tubes
static void disconnectFromMaster(Data *data){
    int ret;
    cm_semPost(data->semId, CM_SEM_MUTEX); //on sort de la section critique dcp un autre client peut entrer

    ret = close(data->fdToMaster);
    myassert(ret != -1, "Erreur lors de la fermeture du tube d'entree");

    ret = close(data->fdFromMaster);
    myassert(ret != -1, "Erreur lors de la fermeture du tube de sortie");

    cm_semPost(data->semId, CM_SEM_SYNC); //master peut continuer
}


/************************************************************************
 * Fonction principale
 ************************************************************************/
int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);

    if (data.order == CM_ORDER_LOCAL)
        lauchThreads(&data);
    else
    {
        //TODO
        // - entrer en section critique :
        //       . pour empêcher que 2 clients communiquent simultanément
        //       . le mutex est déjà créé par le master
        // - ouvrir les tubes nommés (ils sont déjà créés par le master)
        //       . les ouvertures sont bloquantes, il faut s'assurer que
        //         le master ouvre les tubes dans le même ordre
        //END TODO

        connectToMaster(&data);
        sendData(&data);
        receiveAnswer(&data);
        disconnectFromMaster(&data);

        //TODO
        // - sortir de la section critique
        // - libérer les ressources (fermeture des tubes, ...)
        // - débloquer le master grâce à un second sémaphore (cf. ci-dessous)
        //
        // Une fois que le master a envoyé la réponse au client, il se bloque
        // sur un sémaphore ; le dernier point permet donc au master de continuer
        //
        // N'hésitez pas à faire des fonctions annexes ; si la fonction main
        // ne dépassait pas une trentaine de lignes, ce serait bien.
    }
    
    return EXIT_SUCCESS;
}
