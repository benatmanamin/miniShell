#ifndef __JOBS_H
#define __JOBS_H

#include "csapp.h"

//STATUS
#define FG 0
#define BG 1
#define STOPPED 2

#define MAXJOBS 30
#define MAXPROC 20


typedef struct jobs_t{
    int num;    //numéro de job
    int pgid;   //numéro de groupe de processus du job 
    int status;    //status de job
    char* cmdline;    //ligne ce commande
    int nbproc;     //nombre de processus du job
    int proc_tab[MAXPROC];    //table de processus du job
}jobs_t;

//initialiser le tableau de jobs
jobs_t* initJobs();

//retourner la premiere case libre de la table des jobs
int case_libre(jobs_t* jobs);

//retourner l'index du job qui s'execute en premier plan sinon retourne -1
int fgJob(jobs_t* jobs);

//ajouter un nouveau job dans la table des jobs
int addJob(jobs_t* jobs , int pgid, int status , char* cmdline);

//supprimer le job numero num dela table jobs
void deleteJob(jobs_t* jobs , int num);

//rechercher le job par un des processus de sa table de processus
int getJob_byPid(jobs_t* jobs , pid_t pid);

//rechercher le job par son numéro
int getJob_byNum(jobs_t* jobs , int num);

//Imprimer la table des jobs
void printJobs(jobs_t* jobs);

//passer un job en premier plan
void fg(jobs_t* jobs , int num);

//passer un job en arriere plan
void bg(jobs_t* jobs , int num);

//arreter un job 
void stop(jobs_t* jobs , int num);

#endif