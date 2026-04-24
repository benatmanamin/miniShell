/*
 * Copyright (C) 2002, Simon Nieuviarts
 */

/* Réalisé par Benatmane Amine */

#include <stdio.h>
#include <stdlib.h>
#include "readcmd.h"
#include "csapp.h"
#include "jobs.h"
#include <string.h>
#include <wordexp.h>

//tableau de jobs 
jobs_t* jobs;


//Nouveau traitant du SIGCHLD
void handler(int sig) {
    pid_t pid;
	int status;
	//Ramasser les zombies et modifier les jobs
    while((pid=waitpid(-1,&status,WNOHANG | WUNTRACED))>0){
		if (WIFEXITED(status) || WIFSIGNALED(status)){
			int idx = getJob_byPid(jobs , pid);
			if(idx!=-1){
				jobs[idx].nbproc--;
				if(jobs[idx].nbproc==0){
					if(jobs[idx].status==BG)
						printf("\n[%d]   Done             %s\n",jobs[idx].num,jobs[idx].cmdline);
					deleteJob(jobs,idx);
				}
			}
		}
		if (WIFSTOPPED(status)){
			int idx = getJob_byPid(jobs , pid);
			jobs[idx].status=STOPPED;
			printf("\n[%d]   Stopped             %s\n",jobs[idx].num,jobs[idx].cmdline);
		}	
	}
	
    if(pid==-1 && errno!=ECHILD)
        unix_error("waitpid_error");
}


int main()
{
	//modification du traitant du signal SIGCHLD
	Signal(SIGCHLD, handler);
	
	//Ignorer le signal SIGTTOU qui se declenche et arrete le shell lors de la gestion du terminal
	Signal(SIGTTOU, SIG_IGN);

	//Pid du shell
	pid_t main_pid = getpid();
	
	//duplication des entrées/sorties standards pour les récupérer à la fin
	int std_in=dup(0);
	int std_out=dup(1);
	//initialisation de la table des jobs
	jobs = initJobs();

	sigset_t mask;
	Sigemptyset(&mask);
	Sigaddset(&mask, SIGCHLD);

	while (1) {
		struct cmdline *l;
		int i;

		//tube pour rediriger les entrées/sorties des commandes
		int fd_pipe[2];

		printf("shell> ");
		l = readcmd();

		/* If input stream closed, normal termination */
		if (!l) {
			printf("exit\n");
			exit(0);
		}

		if (l->err) {
			/* Syntax error, read another command */
			printf("error: %s\n", l->err);
			continue;
		}

		//QUIT
		if(l->seq[0] && strcmp(l->seq[0][0],"quit")==0){
			for(int i=0;i<MAXJOBS;i++){
				for(int j=0;j<MAXPROC;j++){
					if(jobs[i].proc_tab[j]!=-1)
						Kill(jobs[i].proc_tab[j],SIGTERM);
				}
			}
			Kill(0,SIGTERM);
		}

		//JOBS
		if(l->seq[0] && strcmp(l->seq[0][0],"jobs")==0){
			printJobs(jobs);
			continue;
		}

		//FG
		if(l->seq[0] && strcmp(l->seq[0][0],"fg")==0){
			int num;
			if(l->seq[0][1][0]=='%'){
				num = atoi(l->seq[0][1]+1);
				fg(jobs,num);
				tcsetpgrp(std_in,jobs[getJob_byNum(jobs,num)].pgid);
				while(fgJob(jobs)!=-1){
					sleep(1);
				}
				tcsetpgrp(std_in,main_pid);
			}
			continue;
		}

		//BG
		if(l->seq[0] && strcmp(l->seq[0][0],"bg")==0){
			int num;
			if(l->seq[0][1][0]=='%'){
				num = atoi(l->seq[0][1]+1);
				bg(jobs,num);
			}
			continue;
		}

		//STOP
		if(l->seq[0] && strcmp(l->seq[0][0],"stop")==0){
			int num;
			if(l->seq[0][1][0]=='%'){
				num = atoi(l->seq[0][1]+1);
				stop(jobs,num);
			}
			continue;
		}


		//Récupérer les redirections entrées/sorties du cmd line
		int fd_in=0;
		int fd_out=1;
		if(l->in){
			if((fd_in = open(l->in,O_RDONLY , 0744))==-1)
				printf("%s : %s\n",l->in,strerror(errno));
			else
				Dup2(fd_in,0);
		}
		if(l->out){
			if((fd_out = open(l->out,O_WRONLY| O_CREAT, 0744))==-1){
				printf("%s : %s\n",l->out,strerror(errno));
			}
			else
				Dup2(fd_out,1);
		}

		//Exécution des commandes
		if(fd_in!=-1 && fd_out!=-1){
			
			//Pgid de job
			int pgid;
			//Bloquer SIGCHLD pour assurer l'exclusion mutuelle
			sigprocmask(SIG_BLOCK, &mask, NULL);

			//indice de job
			int c;
			//group id
			for(i=0; l->seq[i]!=0; i++){

				//Création d'un tube entre deux commandes successives
				if(l->seq[i+1]!=0)
					pipe(fd_pipe);

				//Création du fils qui va exécuter la commande
				pid_t pid =fork();
				if(pid==0){
					if(i==0)
						setpgid(0,0);
					else 
						setpgid(0,pgid);
					//Rediriger les entrées/sorties
					Dup2(fd_in,0);
					if(l->seq[i+1]!=0){
						Dup2(fd_pipe[1],1);
						close(fd_pipe[0]);
            			close(fd_pipe[1]);
					}

					//tableau pour stocker la commande apres les expansions de wordexp
					char *argv[256];
					int argc = 0;

					for(int k = 0; l->seq[i][k] != NULL; k++){

						wordexp_t p;

						if(wordexp(l->seq[i][k], &p, 0) != 0){
							perror("\nwordexp error\n");
							exit(1);
						}

						for(size_t j = 0; j < p.we_wordc; j++){
							argv[argc++] = p.we_wordv[j];
						}
					}
					argv[argc] = NULL;
					//Execution de la commande
					execvp(argv[0], argv);
					//Si la commande est inexistante
					Dup2(std_out,1);
					printf("%s : command not found\n",l->seq[i][0]);
					exit(0);
				}
				else{
					if(i==0){
						//ajouter le job dans la table jobs
						pgid=pid;
						setpgid(pid, pgid);
						int status = (l->is_bg) ? BG : FG; 
						//passer la gestion du terminal au job s'il est en premier plan 
						if(status==FG)
							tcsetpgrp(std_in,pgid);
						c = addJob(jobs, pgid, status, l->line);
					}
					else
						setpgid(pid,pgid);
					//Ajouter le processus de chaque commande exécutée dans le job
					jobs[c].nbproc++;
					jobs[c].proc_tab[i]=pid;

					//gestion des entrées/sorties
					if(fd_in!=0)
						close(fd_in);
					if(l->seq[i+1]!=0){
						fd_in=fd_pipe[0];
						close(fd_pipe[1]);
						
					}
				}
			}

			//Debloquer SIGCHLD pour gérer les zombies 
			sigprocmask(SIG_UNBLOCK, &mask, NULL);
			
			if(fd_out!=1)
				close(fd_out);
			//Remettre les entrée/sortie standard
			Dup2(std_in,0);
			Dup2(std_out,1);
			//si la commande est en premier plan on attend sa terminaison en se bloquant 
			while(fgJob(jobs)!=-1){
				sleep(1); 
			}
			tcsetpgrp(std_in,main_pid);
					
		}
	}
}
