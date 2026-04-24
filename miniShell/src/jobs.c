#include "jobs.h"

jobs_t* initJobs(){
    jobs_t* jobs = malloc(MAXJOBS*sizeof(jobs_t));
    for(int i =0; i<MAXJOBS;i++){
        jobs[i].num=-1;
        jobs[i].pgid=-1;
        jobs[i].status=-1;
        jobs[i].cmdline=NULL;
        jobs[i].nbproc=0;
        for(int j=0;j<MAXPROC;j++){
            jobs[i].proc_tab[j] = -1;
        }
    }
    return jobs;
}

int case_libre(jobs_t* jobs){
    for(int i=0;i<MAXJOBS;i++){
        if(jobs[i].num == -1)
            return i;
    }
    return -1;
}

int fgJob(jobs_t* jobs){
    for(int i=0;i<MAXJOBS;i++){
        if(jobs[i].status == FG)
            return i;
    } 
    return -1;
} 

int addJob(jobs_t* jobs, int pgid,int status , char* cmdline){
    int i = case_libre(jobs);
    jobs[i].num=i+1;
    jobs[i].pgid = pgid;
    jobs[i].status=status;
    jobs[i].cmdline=cmdline;
    return i;
}

void deleteJob(jobs_t* jobs , int idx){
    if(idx!=-1){
        jobs[idx].num=-1;
        jobs[idx].pgid = -1;
        jobs[idx].status=-1;
        jobs[idx].cmdline = NULL;
        jobs[idx].nbproc=0;
        for(int j=0;j<MAXPROC;j++){
            jobs[idx].proc_tab[j] = -1;
        }
    }
}

int getJob_byPid(jobs_t* jobs , pid_t pid){
    for(int i=0;i<MAXJOBS;i++){
        for(int j=0;j<MAXPROC;j++){
            if(jobs[i].proc_tab[j] == pid)
                return i;
        }
    }
    return -1; 
}

int getJob_byNum(jobs_t* jobs , int num){
    for(int i=0;i<MAXJOBS;i++){
        if(jobs[i].num == num){
            return i;
        }
    } 
    return -1;
}

void printJobs(jobs_t* jobs){
    for(int i=0;i<MAXJOBS;i++){
        if(jobs[i].num != -1){
            printf("\n[%d]   %s             %s\n",jobs[i].num,
                                                (jobs[i].status==STOPPED) ? "Stopped" : "Running",
                                                jobs[i].cmdline);
        }
    } 
}

void fg(jobs_t* jobs , int num){
    int idx = getJob_byNum(jobs,num);
    if(idx<0 || idx>=MAXJOBS) return;
    if(jobs[idx].status==STOPPED){
        kill(-jobs[idx].pgid,SIGCONT);
    }
    jobs[idx].status=FG;  
}

void bg(jobs_t* jobs , int num){
    int idx = getJob_byNum(jobs,num);
    if(idx<0 || idx>=MAXJOBS) return;
    if(jobs[idx].status==STOPPED){
        kill(-jobs[idx].pgid,SIGCONT);
    }
    jobs[idx].status=BG;
    printf("\n[%d]   Running             %s\n",jobs[idx].num,jobs[idx].cmdline);
}

void stop(jobs_t* jobs , int num){
    int idx = getJob_byNum(jobs,num);
    if(idx<0 || idx>=MAXJOBS) return;
        kill(-jobs[idx].pgid,SIGTSTP);
    jobs[idx].status=STOPPED;
    printf("\n[%d]   Stopped             %s\n",jobs[idx].num,jobs[idx].cmdline);
}
