/*
 * étudiants : El Zaatari Khaled, Ben Said Zaineb
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#define _XOPEN_SOURCE

//TODO include selon ce qu'il y a dans le .h
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <unistd.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"

//TODO fonctions selon ce qu'il y a dans le .h

int cm_createSemaphore(void){
    key_t key;
    int semid, ret;

    key = ftok(CM_SEM_FICHIER, CM_SEM_PROJ_ID);
    myassert(key != -1, "Erreur lors de la création de la clé");

    semid = semget(key, CM_SEM_NB, IPC_CREAT | IPC_EXCL | CM_SEM_DROITS);
    myassert(semid != -1, "Erreur lors de la création du sémaphore");

    // initialisation des sémaphores
    ret = semctl(semid, CM_SEM_MUTEX, SETVAL, 1);
    myassert(ret != -1, "Erreur lors de l'initialisation du sémaphore mutex");
    ret = semctl(semid, CM_SEM_SYNC, SETVAL, 0);
    myassert(ret != -1, "Erreur lors de l'initialisation du sémaphore de synchronisation");

    return semid;
}

void cm_destroySemaphore(int semid){
    int ret;

    ret = semctl(semid, -1, IPC_RMID);
    myassert(ret != -1, "Erreur lors de la destruction du sémaphore");
}

int cm_getSemaphores(void){
    key_t key;
    int semid;

    key = ftok(CM_SEM_FICHIER, CM_SEM_PROJ_ID);
    myassert(key != -1, "Erreur lors de la création de la clé");

    semid = semget(key, CM_SEM_NB, 0);
    myassert(semid != -1, "Erreur lors de l'accès aux sémaphores");
    return semid;
}

void cm_semWait(int semId, int num){
    int ret;

    struct sembuf operation = {num, -1, 0};

    ret = semop(semId, &operation, 1);
    myassert(ret != -1, "Erreur lors de l'operation 'prendre' d'un sémaphore");
}

void cm_semPost(int semId, int num){
    int ret;

    struct sembuf operation = {num, +1, 0};

    ret = semop(semId, &operation, 1);
    myassert(ret != -1, "Erreur lors de la vente d'un sémaphore");
}

void cm_createPipes(void){
    int ret;

    ret = mkfifo(CM_PIPE_C2M, 0664);
    myassert(ret == 0, "Erreur lors de la création du tube nommé client vers master");

    ret = mkfifo(CM_PIPE_M2C, 0664);
    myassert(ret == 0, "Erreur lors de la création du tube nommé master vers client");
}

void cm_destroyPipes(void){
    int ret;

    ret = unlink(CM_PIPE_C2M);
    myassert(ret == 0, "Erreur lors de la destruction du tube nommé client vers master");

    ret = unlink(CM_PIPE_M2C);
    myassert(ret == 0, "Erreur lors de la destruction du tube nommé master vers client");
}