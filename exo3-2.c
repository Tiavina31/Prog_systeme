#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
int main(int argc, char **argv)
{
    char *args[] = { "cp", "-r", ".", argv[1], NULL } ;
    execvp("cp", args) ;
    return(0) ;
}