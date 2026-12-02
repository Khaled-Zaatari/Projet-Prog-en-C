/*
 * étudiants : El Zaatari Khaled, Ben Said Zaineb
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"
#include "master_worker.h"

/************************************************************************
 * Données persistantes d'un master
 ************************************************************************/
typedef struct
{
    // communication avec le client
    // données internes
    // communication avec le premier worker (double tubes)
    // communication en provenance de tous les workers (un seul tube en lecture)
    //TODO
    int semId;  //TODO à enlever (présent pour éviter le warning)
    int fdC2M; // tube nommes client -> master (lecture)
    int fdM2C; // tube nommes master -> client (ecriture)
    bool hasWorker;

    //communication avec le premier worker
    int fdToFirst; // ecriture vers le premier worker
    int fdFromFirst; // lecture venant du premier worker

    //communication vc tous les workers
    int fdFromWorkers;
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s\n", exeName);
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}


/************************************************************************
 * initialisation complète
 ************************************************************************/
void init(Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO initialisation data
    data->hasWorker = false;
}

static void sendOrderToFirstWorker(Data *data, int order)
{
    ut_write(data->fdToFirst, &order, sizeof(int));
}

static int receiveAnswerFromWorker(const Data *data)
{
    int answer;

    ut_read(data->fdFromWorkers, &answer, sizeof(int));
    return answer;
}

static int receiveAnswerFromFirstWorker(const Data *data)
{
    int answer;

    ut_read(data->fdFromFirst, &answer, sizeof(int));
    return answer;
}

static void launchFirstWorker(Data *data, float elt)
{
    int common[2]; //common[0] : lecture(master), common[1] : ecriture(worker)
    int ret;

    ret = pipe(common);
    myassert(ret != -1, "Erreur lors de la création du tube commun workers vers master");
    data->fdFromWorkers = common[0];

    mw_launchWorker(elt, common[1], &data->fdToFirst, &data->fdFromFirst);

    ret = close(common[1]); //le master n ecrit pas dedans(seul le workers le font)
    myassert(ret != -1, "Erreur lors de la fermeture du tube commun workers vers master");
    data->hasWorker = true;
}

static void sendAnswerToClient(Data *data, int answer)
{
    //quand on repond le master a fini de lire cque le client envoie
    //dcp on ferme le tube client ->master pour le liberer pour le prochain client
    int ret;
    ret = close(data->fdC2M);
    myassert(ret != -1, "Erreur lors de la fermeture du tube client -> master");
    ut_write(data->fdM2C, &answer, sizeof(int));
}

/************************************************************************
 * fin du master
 ************************************************************************/
void orderStop(Data *data)
{
    TRACE0("[master] ordre stop\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre de fin (cf. master_worker.h)
    // - attendre sa fin
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    if(data->hasWorker){
        sendOrderToFirstWorker(data, MW_ORDER_STOP);
        pid_t retWait = wait(NULL);
        myassert(retWait != -1, "Erreur lors de l'attente de la fin du premier worker");
        close(data->fdToFirst);
        close(data->fdFromFirst);
        close(data->fdFromWorkers);
        data->hasWorker = false;
    }

    sendAnswerToClient(data, CM_ANSWER_STOP_OK);

}


/************************************************************************
 * quel est la cardinalité de l'ensemble
 ************************************************************************/
void orderHowMany(Data *data)
{
    TRACE0("[master] ordre how many\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre howmany (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    // - recevoir résultats (deux quantités) venant du premier worker
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    // - envoyer les résultats au client
    //END TODO
    if (!data->hasWorker){
        int nb = 0;
        int distinct = 0;
        sendAnswerToClient(data, CM_ANSWER_HOW_MANY_OK);
        ut_write(data->fdM2C, &nb, sizeof(int));
        ut_write(data->fdM2C, &distinct, sizeof(int));
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_HOW_MANY);
        //la reponse vient du worker concerne via le tube commun
        int answerCode = receiveAnswerFromFirstWorker(data);
        myassert(answerCode == MW_ANSWER_HOW_MANY, "reponse inattendue du worker");
        int nb, distinct;
        ut_read(data->fdFromFirst, &nb, sizeof(int));
        ut_read(data->fdFromFirst, &distinct, sizeof(int));
        sendAnswerToClient(data, CM_ANSWER_HOW_MANY_OK);
        ut_write(data->fdM2C, &nb, sizeof(int));
        ut_write(data->fdM2C, &distinct, sizeof(int));
    }
}


/************************************************************************
 * quel est la minimum de l'ensemble
 ************************************************************************/
void orderMinimum(Data *data)
{
    TRACE0("[master] ordre minimum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si ensemble vide (pas de premier worker)
    //       . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    // - sinon
    //       . envoyer au premier worker ordre minimum (cf. master_worker.h)
    //       . recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    //       . recevoir résultat (la valeur) venant du worker concerné
    //       . envoyer l'accusé de réception au client (cf. client_master.h)
    //       . envoyer le résultat au client
    //END TODO
    if(!data->hasWorker){
        sendAnswerToClient(data, CM_ANSWER_MINIMUM_EMPTY);
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_MINIMUM);
        int answerCode = receiveAnswerFromWorker(data); // le worker leplus à gauche repond
        myassert(answerCode == MW_ANSWER_MINIMUM, "reponse inattendue du worker");
        float min;
        ut_read(data->fdFromWorkers, &min, sizeof(float));
        sendAnswerToClient(data, CM_ANSWER_MINIMUM_OK);
        ut_write(data->fdM2C, &min, sizeof(float));
    }
}


/************************************************************************
 * quel est la maximum de l'ensemble
 ************************************************************************/
void orderMaximum(Data *data)
{
    TRACE0("[master] ordre maximum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // cf. explications pour le minimum
    //END TODO
    if(!data->hasWorker){
        sendAnswerToClient(data, CM_ANSWER_MAXIMUM_EMPTY);
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_MAXIMUM);
        int answerCode = receiveAnswerFromWorker(data); // le worker leplus à gauche repond
        myassert(answerCode == MW_ANSWER_MAXIMUM, "reponse inattendue du worker");
        float max;
        ut_read(data->fdFromWorkers, &max, sizeof(float));
        sendAnswerToClient(data, CM_ANSWER_MAXIMUM_OK);
        ut_write(data->fdM2C, &max, sizeof(float));
    }
}


/************************************************************************
 * test d'existence
 ************************************************************************/
void orderExist(Data *data)
{
    TRACE0("[master] ordre existence\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");


    //TODO
    // - recevoir l'élément à tester en provenance du client
    // - si ensemble vide (pas de premier worker)
    //       . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    // - sinon
    //       . envoyer au premier worker ordre existence (cf. master_worker.h)
    //       . envoyer au premier worker l'élément à tester
    //       . recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    //       . si élément non présent
    //             . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    //       . sinon
    //             . recevoir résultat (une quantité) venant du worker concerné
    //             . envoyer l'accusé de réception au client (cf. client_master.h)
    //             . envoyer le résultat au client
    //END TODO
    float elt;
    ut_read(data->fdC2M, &elt, sizeof(float)); //l element a tester

    if(!data->hasWorker){
        sendAnswerToClient(data, CM_ANSWER_EXIST_NO);
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_EXIST);
        ut_write(data->fdToFirst, &elt, sizeof(float));

        //la reponse vient du worker concerné via le tube commun
        int answerCode = receiveAnswerFromWorker(data);
        if(answerCode == MW_ANSWER_EXIST_NO){
            sendAnswerToClient(data, CM_ANSWER_EXIST_NO);
        }
        else{
            myassert(answerCode == MW_ANSWER_EXIST_YES, "reponse inattendue du worker");
            int card;
            ut_read(data->fdFromWorkers, &card, sizeof(int));
            sendAnswerToClient(data, CM_ANSWER_EXIST_YES);
            ut_write(data->fdM2C, &card, sizeof(int));
        }
    }

}

/************************************************************************
 * somme
 ************************************************************************/
void orderSum(Data *data)
{
    TRACE0("[master] ordre somme\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker) : la somme est alors 0
    // - envoyer au premier worker ordre sum (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    // - recevoir résultat (la somme) venant du premier worker
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    // - envoyer le résultat au client
    //END TODO
    if(!data->hasWorker){
        float sum = 0; //somme de l ensemble vide
        sendAnswerToClient(data, CM_ANSWER_SUM_OK);
        ut_write(data->fdM2C, &sum, sizeof(float));
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_SUM);
        //encore une fois la reponse vient du worker concerné via le tube commun
        int answerCode = receiveAnswerFromFirstWorker(data);
        myassert(answerCode == MW_ANSWER_SUM, "reponse inattendue du worker");
        float sum;
        ut_read(data->fdFromFirst, &sum, sizeof(float));
        sendAnswerToClient(data, CM_ANSWER_SUM_OK);
        ut_write(data->fdM2C, &sum, sizeof(float));
    }
}

/************************************************************************
 * insertion d'un élément
 ************************************************************************/

//TODO voir si une fonction annexe commune à orderInsert et orderInsertMany est justifiée

static void insertElement(Data *data, float elt)
{
    if(!data->hasWorker){
        launchFirstWorker(data, elt); // le nouveau worker envoie l'accuse de reception
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_INSERT);
        ut_write(data->fdToFirst, &elt, sizeof(float));
    }

    //on recupere l accuse de reception du worker via le tube commun
    int answerCode = receiveAnswerFromWorker(data);
    myassert(answerCode == MW_ANSWER_INSERT, "reponse inattendue du worker");
}

void orderInsert(Data *data)
{
    TRACE0("[master] ordre insertion\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à insérer en provenance du client
    // - si ensemble vide (pas de premier worker)
    //       . créer le premier worker avec l'élément reçu du client
    // - sinon
    //       . envoyer au premier worker ordre insertion (cf. master_worker.h)
    //       . envoyer au premier worker l'élément à insérer
    // - recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO

    float elt;
    ut_read(data->fdC2M, &elt, sizeof(float));

    sendAnswerToClient(data, CM_ANSWER_INSERT_OK);

    insertElement(data, elt);
}


/************************************************************************
 * insertion d'un tableau d'éléments
 ************************************************************************/
void orderInsertMany(Data *data)
{
    TRACE0("[master] ordre insertion tableau\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir le tableau d'éléments à insérer en provenance du client
    // - pour chaque élément du tableau
    //       . l'insérer selon l'algo vu dans orderInsert (penser à factoriser le code)
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO

    int nb;
    ut_read(data->fdC2M, &nb, sizeof(int));
    float *tab = malloc(nb * sizeof(float));
    myassert(tab != NULL, "erreur lors de l'allocation du tableau d'ele");
    ut_read(data->fdC2M, tab, nb * sizeof(float));

    for(int i = 0; i < nb; i++){
        insertElement(data, tab[i]);
    }

    free(tab);
    sendAnswerToClient(data, CM_ANSWER_INSERT_MANY_OK);
}


/************************************************************************
 * affichage ordonné
 ************************************************************************/
void orderPrint(Data *data)
{
    TRACE0("[master] ordre affichage\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre print (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    //   note : ce sont les workers qui font les affichages
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    if(!data->hasWorker){
        sendAnswerToClient(data, CM_ANSWER_PRINT_OK);
    }
    else{
        sendOrderToFirstWorker(data, MW_ORDER_PRINT);
        int answerCode = receiveAnswerFromFirstWorker(data); //recu quand tous les workers ont fini d'afficher
        myassert(answerCode == MW_ANSWER_PRINT, "reponse inattendue du worker");
        printf("\n");
        fflush(stdout);
        sendAnswerToClient(data, CM_ANSWER_PRINT_OK);
    }
}


/************************************************************************
 * boucle principale de communication avec le client
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    init(data);

    while (! end)
    {
        //TODO ouverture des tubes avec le client (cf. explications dans client.c)
        data->fdC2M = open(CM_PIPE_C2M, O_RDONLY);
        myassert(data->fdC2M != -1, "Erreur lors de l'ouverture du tube d'entrée");

        data->fdM2C = open(CM_PIPE_M2C, O_WRONLY);
        myassert(data->fdM2C != -1, "Erreur lors de l'ouverture du tube de sortie");

        int order = CM_ORDER_NONE;   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du client
        ut_read(data->fdC2M, &order, sizeof(int));
        switch(order)
        {
          case CM_ORDER_STOP:
            orderStop(data);
            end = true;
            break;
          case CM_ORDER_HOW_MANY:
            orderHowMany(data);
            break;
          case CM_ORDER_MINIMUM:
            orderMinimum(data);
            break;
          case CM_ORDER_MAXIMUM:
            orderMaximum(data);
            break;
          case CM_ORDER_EXIST:
            orderExist(data);
            break;
          case CM_ORDER_SUM:
            orderSum(data);
            break;
          case CM_ORDER_INSERT:
            orderInsert(data);
            break;
          case CM_ORDER_INSERT_MANY:
            orderInsertMany(data);
            break;
          case CM_ORDER_PRINT:
            orderPrint(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        //TODO fermer les tubes nommés
        //     il est important d'ouvrir et fermer les tubes nommés à chaque itération
        //     voyez-vous pourquoi ?
        //TODO attendre ordre du client avant de continuer (sémaphore pour une précédence)
        //ret = close(data->fdC2M);
       // myassert(ret != -1, "Erreur lors de la fermeture du tube d'entrée");

        int ret = close(data->fdM2C);
        myassert(ret != -1, "Erreur lors de la fermeture du tube de sortie");

        //on attend que le client ait fini
        cm_semWait(data->semId, CM_SEM_SYNC);

        TRACE0("[master] fin ordre\n");
    }
}


/************************************************************************
 * Fonction principale
 ************************************************************************/

//TODO N'hésitez pas à faire des fonctions annexes ; si les fonctions main
//TODO et loop pouvaient être "courtes", ce serait bien

int main(int argc, char * argv[])
{
    if (argc != 1)
        usage(argv[0], NULL);

    TRACE0("[master] début\n");

    Data data;

    //TODO
    // - création des sémaphores
    // - création des tubes nommés

    // création des sémaphores
    data.semId = cm_createSemaphore();

    // création des tubes nommés
    cm_createPipes();

    //END TODO

    loop(&data);

    //TODO destruction des tubes nommés, des sémaphores, ...

    //destruction des semaphores
    cm_destroySemaphore(data.semId);

    //destruction des tubes nommés
    cm_destroyPipes();

    TRACE0("[master] terminaison\n");
    return EXIT_SUCCESS;
}
