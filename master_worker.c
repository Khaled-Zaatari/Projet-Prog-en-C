/*
 * étudiants : El Zaatari Khaled, Ben Said Zaineb
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

//TODO include selon ce qu'il y a dans le .h
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>

#include "utils.h"
#include "myassert.h"

#include "master_worker.h"


//TODO fonctions selon ce qu'il y a dans le .h

void mw_launchWorker(float elt, int fdToMaster, int *fdToChild, int *fdFromChild){
    int pereToFils[2];
    int filsToPere[2];
    int ret;
    pid_t retFork;

    ret = pipe(pereToFils);
    myassert(ret == 0, "erreur lors de la creation tu tube pereToFils");
    ret = pipe(filsToPere);
    myassert(ret == 0, "erreur lors de la creation tu tube filsToPere");

    retFork = fork();
    myassert(retFork != -1, "erreur fork worker");

    if(retFork == 0){//si on est dans le fils
        close(pereToFils[1]); // on ferme les extremites qu on va pas utilise
        close(filsToPere[0]);

        char eltTxt[100];
        char fdInTxt[100];
        char fdOutTxt[100];
        char fdMasterTxt[100];
        char *argv[6];

        snprintf(eltTxt, sizeof(eltTxt), "%f", elt);
        snprintf(fdInTxt, sizeof(fdInTxt), "%d", pereToFils[0]);
        snprintf(fdOutTxt, sizeof(fdOutTxt), "%d", filsToPere[1]);
        snprintf(fdMasterTxt, sizeof(fdMasterTxt), "%d", fdToMaster);
        argv[0] = "./worker";
        argv[1] = eltTxt;
        argv[2] = fdInTxt;
        argv[3] = fdOutTxt;
        argv[4] = fdMasterTxt;
        argv[5] = NULL;
        execv(argv[0], argv);

        //si onn arrive ici le exec a echoue :sad:
        myassert(false, "erreur execv worker");

    }
    
    // on est dans le pere donc on ferme les deux extremites
    close(pereToFils[0]);
    close(filsToPere[1]);
    *fdToChild = pereToFils[1];
    *fdFromChild = filsToPere[0];
}

