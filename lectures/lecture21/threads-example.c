/* threads-example.c */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

unsigned int value = 32;

void * threadcode( void * arg )
{
  value *= 2;  /* interleaving could occur here btwn threads */
  return NULL; /* child thread terminates */
}

int main()
{
  pthread_t t1, t2;
  pthread_create( &t1, NULL, threadcode, NULL );
  pthread_create( &t2, NULL, threadcode, NULL );
  pthread_join( t1, NULL );
  printf( "value is %d\n", value );  /* we might print value out before t2 runs */
  return EXIT_SUCCESS; /* main thread terminates */
}
