/* alarm-threads.c */

/* MULTI-THREADED SOLUTION that allows multiple alarms to
 *  be set and running simultaneously
 */

/* Users can enter a timer amount (in seconds) */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

void * alarm_thread_function( void * arg )
{
  pthread_t tid = pthread_self();   /* get my (child thread's) thread ID */

  /* pthread_detach() enables pthreads to reclaim the
   *  thread resources when this thread terminates
   *   without its parent (main) thread required to call
   *    pthread_join()
   *
   * In other words, this child thread is no longer "joinable"
   */
  pthread_detach( tid );

  int seconds = *(int *)arg;

  printf( "CHILD %lu: Alarm set for %d seconds\n", tid, seconds );
  sleep( seconds );
  fprintf( stderr, "CHILD: ALARM (%d): WAKE UP!\n", seconds );

  return NULL;  /* the thread will terminate here. */
}

int main()
{
  while ( 1 )
  {
    int * seconds = calloc( 1, sizeof( int ) );

    printf( "Set alarm (<seconds>) -- 0 to exit: " );
    if ( scanf( "%d", seconds ) == 0 || *seconds == 0 ) break;

    pthread_t tid;   /* thread ID */

    /* create a child thread to actually handle the alarm... */
    int rc = pthread_create( &tid, NULL, alarm_thread_function, seconds );

    if ( rc != 0 )
    {
      fprintf( stderr, "ERROR: pthread_create() failed (%d)\n", rc );
#if 0
      return EXIT_FAILURE;  /* should we exit here....?! */
#else
      continue;  /* try again......? */
#endif
    }

    usleep( 1000 );  /* very tiny delay to "help" with the output... */
  }

  return EXIT_SUCCESS;
}

