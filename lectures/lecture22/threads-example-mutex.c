/* threads-example-mutex.c */

/* This code has a data synchronization bug! */
/* We fix this bug by adding a mutex... */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

unsigned int value = 128;

/* global mutex variable for the value variable above */
pthread_mutex_t mutex_on_global_value = PTHREAD_MUTEX_INITIALIZER;

void * threadcode( void * arg )
{
  printf( "LAKERS!!!\n" );

  pthread_mutex_lock( &mutex_on_global_value );
  {
    /* CRITICAL SECTION */
    value *= 2;  /* interleaving could occur here btwn threads */
                 /* (see 12-01-notes.txt; this might cause value overwrites) */
    /* CRITICAL SECTION */
  }
  pthread_mutex_unlock( &mutex_on_global_value );

  return NULL; /* child thread terminates */
}

int main()
{
  pthread_t t1, t2;
  printf( "LET'S GO " );
  pthread_create( &t1, NULL, threadcode, NULL );
  pthread_create( &t2, NULL, threadcode, NULL );
  pthread_join( t1, NULL );
  pthread_join( t2, NULL );
  printf( "value is %d\n", value ); /* 512 is most likely; 256 is possible */
  return EXIT_SUCCESS; /* main thread terminates */
}
