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

#include "utils.h"
#include "myassert.h"

#include "master_worker.h"


/************************************************************************
 * Données persistantes d'un worker
 ************************************************************************/
typedef struct
{
    // données internes (valeur de l'élément, cardinalité)
    // communication avec le père (2 tubes) et avec le master (1 tube en écriture)
    // communication avec le fils gauche s'il existe (2 tubes)
    // communication avec le fils droit s'il existe (2 tubes)
    //TODO
    float elt; //ele gere par ce worker
    int card; // et sa cardinalite

    int fdIn; // lectutre des orders du pere
    int fdOut; // ecritures des reponses
    int fdToMaster; // ecriture vers le master (tube commun a tous les workers)

    //coomunication avec le fils gauche (s il existe)
    bool hasLeft;
    int fdToLeft;
    int fdFromLeft;

    //communication avec le fils droit (s il existe)
    bool hasRight;
    int fdToRight;
    int fdFromRight;
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s <elt> <fdIn> <fdOut> <fdToMaster>\n", exeName);
    fprintf(stderr, "   <elt> : élément géré par le worker\n");
    fprintf(stderr, "   <fdIn> : canal d'entrée (en provenance du père)\n");
    fprintf(stderr, "   <fdOut> : canal de sortie (vers le père)\n");
    fprintf(stderr, "   <fdToMaster> : canal de sortie directement vers le master\n");
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}

static void parseArgs(int argc, char * argv[], Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (argc != 5)
        usage(argv[0], "Nombre d'arguments incorrect");

    //TODO initialisation data
    
    data->elt = strtof(argv[1], NULL);
    data->card = 1;
    data->fdIn = atoi(argv[2]);
    data->fdOut = atoi(argv[3]);
    data->fdToMaster = atoi(argv[4]);

    //a sa naissance un worker n a pas de fils(il est une feuille)
    data->hasLeft = false;
    data->fdToLeft = -1;
    data->fdFromLeft = -1;
    data->hasRight = false;
    data->fdToRight = -1;
    data->fdFromRight = -1;
}

//Outils de communication

//Pour l envoie d un ordre
static void sendOrder(int fd, int order)
{
    ut_write(fd, &order, sizeof(int));
}

static void sendAnswerCode(int fd, int answerCode)
{
    ut_write(fd, &answerCode, sizeof(int));
}

static int receiveAnswerCode(int fd)
{
    int answerCode;

    ut_read(fd, &answerCode, sizeof(int));
    return answerCode;
}


/************************************************************************
 * Stop 
 ************************************************************************/
void stopAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre stop\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    pid_t retWait;

    //on commence par envoyer l ordre de fin aux fils s ils existent
    if(data->hasLeft){
        sendOrder(data->fdToLeft, MW_ORDER_STOP);
    }
    if(data->hasRight){
        sendOrder(data->fdToRight, MW_ORDER_STOP);
    }

    //puis on attend leur fin et on ferme les tube qui leur etaient destines
    if(data->hasLeft){
        retWait = wait(NULL);
        myassert(retWait != -1, "Erreur lors de l'attente de la fin du fils gauche");
        close(data->fdToLeft);
        close(data->fdFromLeft);
        data->hasLeft = false;
    }
    if(data->hasRight){
        retWait = wait(NULL);
        myassert(retWait != -1, "Erreur lors de l'attente de la fin du fils droit");
        close(data->fdToRight);
        close(data->fdFromRight);
        data->hasRight = false;
    }
    //TODO
    // - traiter les cas où les fils n'existent pas
    // - envoyer au worker gauche ordre de fin (cf. master_worker.h)
    // - envoyer au worker droit ordre de fin (cf. master_worker.h)
    // - attendre la fin des deux fils
    //END TODO
}


/************************************************************************
 * Combien d'éléments
 ************************************************************************/
static void howManyAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre how many\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    int nb = data->card;
    int distinct = 1;
    int n, d;

    //on interroge chaque fils s ils existent pour cumuler les resultats
    if(data->hasLeft){
        sendOrder(data->fdToLeft, MW_ORDER_HOW_MANY);
        myassert(receiveAnswerCode(data->fdFromLeft) == MW_ANSWER_HOW_MANY, "reponse inattendue du fils gauche");
        ut_read(data->fdFromLeft, &n, sizeof(int));
        ut_read(data->fdFromLeft, &d, sizeof(int));
        nb += n;
        distinct += d;
    }
    if(data->hasRight){
        sendOrder(data->fdToRight, MW_ORDER_HOW_MANY);
        myassert(receiveAnswerCode(data->fdFromRight) == MW_ANSWER_HOW_MANY, "reponse inattendue du fils droit");
        ut_read(data->fdFromRight, &n, sizeof(int));
        ut_read(data->fdFromRight, &d, sizeof(int));
        nb += n;
        distinct += d;
    }

    //on envoie le resultat au master(ou au pere)
    sendAnswerCode(data->fdOut, MW_ANSWER_HOW_MANY);
    ut_write(data->fdOut, &nb, sizeof(int));
    ut_write(data->fdOut, &distinct, sizeof(int));


    //TODO
    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    //       . envoyer ordre howmany (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    //       . recevoir deux résultats (nb elts, nb elts distincts) venant du fils
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    // - envoyer les résultats (les cumuls des deux quantités + la valeur locale) au père
    //END TODO
}


/************************************************************************
 * Minimum
 ************************************************************************/
static void minimumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre minimum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if(!data->hasLeft){
        //pas de fils gauche donc on est le minimum
        sendAnswerCode(data->fdToMaster, MW_ANSWER_MINIMUM);
        ut_write(data->fdToMaster, &data->elt, sizeof(float));
    }
    else{
        sendOrder(data->fdToLeft, MW_ORDER_MINIMUM); // sinon un descendant repondra au master
    }

    //TODO
    // - si le fils gauche n'existe pas (on est sur le minimum)
    //       . envoyer l'accusé de réception au master (cf. master_worker.h)
    //       . envoyer l'élément du worker courant au master
    // - sinon
    //       . envoyer au worker gauche ordre minimum (cf. master_worker.h)
    //       . note : c'est un des descendants qui enverra le résultat au master
    //END TODO
}


/************************************************************************
 * Maximum
 ************************************************************************/
static void maximumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre maximum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if(!data->hasRight){
        //pas de fils droit donc on est le maximum
        sendAnswerCode(data->fdToMaster, MW_ANSWER_MAXIMUM);
        ut_write(data->fdToMaster, &data->elt, sizeof(float));
    }
    else{
        sendOrder(data->fdToRight, MW_ORDER_MAXIMUM); // sinon un descendant repondra au master
    }

    //TODO
    // cf. explications pour le minimum
    //END TODO
}


/************************************************************************
 * Existence
 ************************************************************************/
static void existAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre exist\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    float elt;
    ut_read(data->fdIn, &elt, sizeof(float)); //l'element a tester

    if(elt == data->elt){

        //trouve donc on repond directement au master avec la cardinalite 
        sendAnswerCode(data->fdToMaster, MW_ANSWER_EXIST_YES);
        ut_write(data->fdToMaster, &data->card, sizeof(int));
    }
    else if(elt < data->elt){
        if(!data->hasLeft){
            sendAnswerCode(data->fdToMaster, MW_ANSWER_EXIST_NO); // il ne pourrait etre qu'a gauche
        }
        else{
            sendOrder(data->fdToLeft, MW_ORDER_EXIST);
            ut_write(data->fdToLeft, &elt, sizeof(float));
        }
    }
    else{
        if(!data->hasRight){
            sendAnswerCode(data->fdToMaster, MW_ANSWER_EXIST_NO); // il ne pourrait etre qu'a droite
        }
        else{
            sendOrder(data->fdToRight, MW_ORDER_EXIST);
            ut_write(data->fdToRight, &elt, sizeof(float));
        }
    }

    //TODO
    // - recevoir l'élément à tester en provenance du père
    // - si élément courant == élément à tester
    //       . envoyer au master l'accusé de réception de réussite (cf. master_worker.h)
    //       . envoyer cardinalité de l'élément courant au master
    // - sinon si (elt à tester < elt courant) et (pas de fils gauche)
    //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
    // - sinon si (elt à tester > elt courant) et (pas de fils droit)
    //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
    // - sinon si (elt à tester < elt courant)
    //       . envoyer au worker gauche ordre exist (cf. master_worker.h)
    //       . envoyer au worker gauche élément à tester
    //       . note : c'est un des descendants qui enverra le résultat au master
    // - sinon (donc elt à tester > elt courant)
    //       . envoyer au worker droit ordre exist (cf. master_worker.h)
    //       . envoyer au worker droit élément à tester
    //       . note : c'est un des descendants qui enverra le résultat au master
    //END TODO
}


/************************************************************************
 * Somme
 ************************************************************************/
static void sumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre sum\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    float sum = data->card * data->elt;
    float s;

    if(data->hasLeft){
        sendOrder(data->fdToLeft, MW_ORDER_SUM);
        myassert(receiveAnswerCode(data->fdFromLeft) == MW_ANSWER_SUM, "reponse inattendue du fils gauche");
        ut_read(data->fdFromLeft, &s, sizeof(float));
        sum += s;
    }
    if(data->hasRight){
        sendOrder(data->fdToRight, MW_ORDER_SUM);
        myassert(receiveAnswerCode(data->fdFromRight) == MW_ANSWER_SUM, "reponse inattendue du fils droit");
        ut_read(data->fdFromRight, &s, sizeof(float));
        sum += s;
    }

    sendAnswerCode(data->fdOut, MW_ANSWER_SUM);
    ut_write(data->fdOut, &sum, sizeof(float));

    //TODO
    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    //       . envoyer ordre sum (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    //       . recevoir résultat (somme du fils) venant du fils
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    // - envoyer le résultat (le cumul des deux quantités + la valeur locale) au père
    //END TODO
}


/************************************************************************
 * Insertion d'un nouvel élément
 ************************************************************************/
static void insertAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre insert\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    float elt;
    ut_read(data->fdIn, &elt, sizeof(float)); // l element a inserer

    if(elt == data->elt){
        data->card++;   // on incremente la cardinalite de l element courant
        sendAnswerCode(data->fdToMaster, MW_ANSWER_INSERT);
    }
    else if(elt < data->elt){
        if(!data->hasLeft){
            //pas de fils gauche dcp on le cree
            mw_launchWorker(elt, data->fdToMaster, &data->fdToLeft, &data->fdFromLeft);
            data->hasLeft = true;
        }
        else{
            //on trasmet au gils gauche
            sendOrder(data->fdToLeft, MW_ORDER_INSERT);
            ut_write(data->fdToLeft, &elt, sizeof(float));
        }
    }
    else{
        if(!data->hasRight){
            mw_launchWorker(elt, data->fdToMaster, &data->fdToRight, &data->fdFromRight);
            data->hasRight = true;
        }
        else{
            sendOrder(data->fdToRight, MW_ORDER_INSERT);
            ut_write(data->fdToRight, &elt, sizeof(float));
        }
    }



    //TODO
    // - recevoir l'élément à insérer en provenance du père
    // - si élément courant == élément à tester
    //       . incrémenter la cardinalité courante
    //       . envoyer au master l'accusé de réception (cf. master_worker.h)
    // - sinon si (elt à tester < elt courant) et (pas de fils gauche)
    //       . créer un worker à gauche avec l'élément reçu du client
    //       . note : c'est ce worker qui enverra l'accusé de réception au master
    // - sinon si (elt à tester > elt courant) et (pas de fils droit)
    //       . créer un worker à droite avec l'élément reçu du client
    //       . note : c'est ce worker qui enverra l'accusé de réception au master
    // - sinon si (elt à insérer < elt courant)
    //       . envoyer au worker gauche ordre insert (cf. master_worker.h)
    //       . envoyer au worker gauche élément à insérer
    //       . note : c'est un des descendants qui enverra l'accusé de réception au master
    // - sinon (donc elt à insérer > elt courant)
    //       . envoyer au worker droit ordre insert (cf. master_worker.h)
    //       . envoyer au worker droit élément à insérer
    //       . note : c'est un des descendants qui enverra l'accusé de réception au master
    //END TODO
}


/************************************************************************
 * Affichage
 ************************************************************************/
static void printAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre print\n", getpid(), getppid(), data->elt);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //parcours infixe : sous-arbre gauche, moi, sous-arbre droit(ordre croissant)
    if(data->hasLeft){
        sendOrder(data->fdToLeft, MW_ORDER_PRINT);
        myassert(receiveAnswerCode(data->fdFromLeft) == MW_ANSWER_PRINT, "reponse inattendue du fils gauche");
    }

    printf("%g (%d) ", data->elt, data->card);
    fflush(stdout); // pour que l'affichage soit immédiat

    if(data->hasRight){
        sendOrder(data->fdToRight, MW_ORDER_PRINT);
        myassert(receiveAnswerCode(data->fdFromRight) == MW_ANSWER_PRINT, "reponse inattendue du fils droit");
    }

    sendAnswerCode(data->fdOut, MW_ANSWER_PRINT); //sous-arbre d'affichage

    //TODO
    // - si le fils gauche existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - afficher l'élément courant avec sa cardinalité
    // - si le fils droit existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    //END TODO
}


/************************************************************************
 * Boucle principale de traitement
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    while (! end)
    {
        int order;   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du père
        ut_read(data->fdIn, &order, sizeof(int));
        switch(order)
        {
          case MW_ORDER_STOP:
            stopAction(data);
            end = true;
            break;
          case MW_ORDER_HOW_MANY:
            howManyAction(data);
            break;
          case MW_ORDER_MINIMUM:
            minimumAction(data);
            break;
          case MW_ORDER_MAXIMUM:
            maximumAction(data);
            break;
          case MW_ORDER_EXIST:
            existAction(data);
            break;
          case MW_ORDER_SUM:
            sumAction(data);
            break;
          case MW_ORDER_INSERT:
            insertAction(data);
            break;
          case MW_ORDER_PRINT:
            printAction(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        TRACE3("    [worker (%d, %d) {%g}] : fin ordre\n", getpid(), getppid(), data->elt);
    }
}


/************************************************************************
 * Programme principal
 ************************************************************************/

int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);
    TRACE3("    [worker (%d, %d) {%g}] : début worker\n", getpid(), getppid(), data.elt);

    //TODO envoyer au master l'accusé de réception d'insertion (cf. master_worker.h)
    //TODO note : en effet si je suis créé c'est qu'on vient d'insérer un élément : moi

    int answerCode = MW_ANSWER_INSERT;
    ut_write(data.fdToMaster, &answerCode, sizeof(int));

    loop(&data);

    //TODO libérer les ressources : fermer les tubes, ...
    close(data.fdIn);
    close(data.fdOut);
    close(data.fdToMaster);

    TRACE3("    [worker (%d, %d) {%g}] : fin worker\n", getpid(), getppid(), data.elt);
    return EXIT_SUCCESS;
}
