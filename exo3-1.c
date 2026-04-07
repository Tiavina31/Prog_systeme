#include<stdio.h>
#include<stdlib.h>

int main(int argc, char **argv)
{
    if(argc < 3)
    {
        printf("Manque d'argument\n") ;
        exit(1) ;
    }
    int a,b ;
    
    a = atoi(argv[1]) ;
    b = atoi(argv[2]) ;
    printf("%d + %d = %d\n",a, b, a + b ) ;
    return(0) ;
}