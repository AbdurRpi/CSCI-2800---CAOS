/* HW4: threaded maze navigator.
 * gcc -Wall -Werror hw4.c -o hw4.out
 * ./hw4.out maze00.txt 1 1
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <errno.h>
#include <limits.h>

/* Every thread works on the same maze. Only the totals and cells change. */
static char *maze;
static int rows, columns;
static int threads = 1;          /* Main explores the first path itself. */
static int chests, squares;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* A parent keeps each child's starting square and ID until it joins it. */
typedef struct path {
   int row;             /* Row where the child starts. */
   int col;             /* Column where the child starts. */
   pthread_t id;        /* Used by the parent to join this child. */
   struct path *next;   /* Next child this parent still needs to join. */
} path_t;

static void error(const char *message){
   fprintf(stderr, "ERROR: %s\n", message);
   exit(EXIT_FAILURE);
}

static void check_thread(int code, const char *operation){
   if (code != 0){
      fprintf(stderr, "ERROR: %s: %s\n", operation, strerror(code));
      exit(EXIT_FAILURE);
   }
}

static int coordinate(const char *text){
   char *end;
   errno = 0;
   long value = strtol(text, &end, 10);
   if (end == text || *end != '\0' || errno == ERANGE ||
       value < 0 || value > INT_MAX){
      error("invalid starting coordinate");
   }
   return (int)value;
}

static void load_maze(const char *filename){
   int fd = open(filename, O_RDONLY);
   if (fd == -1){
      fprintf(stderr, "ERROR: could not open the maze file\n");
      exit(EXIT_FAILURE);
   }

   /* First pass: each line is a row its characters are the columns. */
   int width = 0;
   int count;
   char byte;
   count = read(fd, &byte, 1);
   while (count == 1){
      if (byte == '\n'){
         if (rows == 0){
            columns = width;
         }
         if (width == 0 || width != columns || rows == INT_MAX){
            error("invalid maze dimensions");
         }
         rows++;
         width = 0;
      } else {
         if (width == INT_MAX){
            error("maze row is too wide");
         }
         width++;
      }
      count = read(fd, &byte, 1);
   }
   if (count == -1){
      fprintf(stderr, "ERROR: could not read file\n");
      exit(EXIT_FAILURE);
   }
   if (close(fd) == -1){
      fprintf(stderr, "ERROR: could not close file\n");
      exit(EXIT_FAILURE);
   }

   /* Count the last row even if its newline was left out. */
   if (width > 0){
      if (rows == 0){
         columns = width;
      }
      if (width != columns || rows == INT_MAX){
         error("invalid last row");
      }
      rows++;
   }
   if (rows == 0){
      error("empty maze");
   }
   if (rows > INT_MAX / columns){
      error("maze is too large");
   }
   int cells = rows * columns;
   maze = calloc(cells, sizeof(char));
   if (maze == NULL){
      fprintf(stderr, "ERROR: calloc\n");
      exit(EXIT_FAILURE);
   }

   /* Second pass: copy the cells, leaving out the newlines. */
   fd = open(filename, O_RDONLY);
   if (fd == -1){
      fprintf(stderr, "ERROR: could not open the maze file\n");
      exit(EXIT_FAILURE);
   }
   int used = 0;
   count = read(fd, &byte, 1);
   while (count == 1){
      if (byte != '\n'){
         if (used == cells){
            error("maze grew between reads");
         }
         *(maze + used) = byte;
         used++;
      }
      count = read(fd, &byte, 1);
   }
   if (count == -1){
      fprintf(stderr, "ERROR: could not read file\n");
      exit(EXIT_FAILURE);
   }
   if (close(fd) == -1){
      fprintf(stderr, "ERROR: could not close file\n");
      exit(EXIT_FAILURE);
   }
   if (used != cells){
      error("maze changed between reads");
   }
}

/* Return 1 only to the first visitor. During exploration the caller holds
 * the mutex across all four calls, so a fork in the path is seen as a unit.
 */
static int claim(int row, int col){
   if (row < 0 || row >= rows || col < 0 || col >= columns){
      return 0;
   }
   char *row_start = maze + row * columns;
   char *cell = row_start + col;
   if (*cell == 'x'){
      *cell = 'o';
      chests++;
      printf("==> Found a treasure chest\n");
   } else if (*cell == ' '){
      *cell = '.';
   } else {
      return 0;
   }
   squares++;
   return 1;
}

static void *explore(void *argument){
   path_t *start = argument;
   int row = start->row, col = start->col;
   path_t *children = NULL;

   while (1){
      int found = 0, next_row = row, next_col = col;
      check_thread(pthread_mutex_lock(&lock), "mutex lock");
      for (int i = 0; i < 4; i++){
         int r = row, c = col;
         if (i == 0){
            r--;                 /* Up */
         } else if (i == 1){
            c++;                 /* Right */
         } else if (i == 2){
            r++;                 /* Down */
         } else {
            c--;                 /* Left */
         }
         if (claim(r, c) == 0){
            continue;
         }

         if (found == 0){           /* This thread keeps the first open path. */
            next_row = r;
            next_col = c;
            found = 1;
         } else {                /* Each additional path gets one child. */
            path_t *child = calloc(1, sizeof(path_t));
            if (child == NULL){
               fprintf(stderr, "ERROR: calloc\n");
               exit(EXIT_FAILURE);
            }
            child->row = r;
            child->col = c;
            child->next = children;
            children = child;
            check_thread(pthread_create(&child->id, NULL, explore, child),
                         "pthread_create");
            threads++;
         }
      }
      check_thread(pthread_mutex_unlock(&lock), "mutex unlock");
      if (found == 0){
         break;
      }
      row = next_row;
      col = next_col;
   }

   /* Wait outside the mutex: children still need the mutex to finish. */
   while (children != NULL){
      path_t *child = children;
      check_thread(pthread_join(child->id, NULL), "pthread_join");
      children = child->next;
      free(child);
   }
   return NULL;
}

int main(int argc, char **argv){
   setvbuf(stdout, NULL, _IONBF, 0);
   if (argc != 4){
      error("expected a maze filename, starting row and column");
   }
   path_t start;
   start.row = coordinate(*(argv + 2));
   start.col = coordinate(*(argv + 3));
   load_maze(*(argv + 1));

   if (start.row >= rows || start.col >= columns){
      error("starting square is outside the maze");
   }
   char *start_row = maze + start.row * columns;
   if (*(start_row + start.col) == '#'){
      error("starting square is a wall");
   }

   printf("MAIN: Read the \"%s\" file; %d rows and %d columns\n",
          *(argv + 1), rows, columns);
   printf("MAIN: Starting at row %d, column %d\n", start.row, start.col);
   claim(start.row, start.col);  /* No children exist yet */
   explore(&start);              /* Returns after every descendant finishes */

   printf("MAIN: DONE\n");
   printf("MAIN: Threads: %d\n", threads);
   printf("MAIN: Treasure chests opened: %d\n", chests);
   printf("MAIN: Squares covered: %d\n", squares);
   for (int r = 0; r < rows; r++){
      char *row_start = maze + r * columns;
      printf("MAIN: ");
      for (int c = 0; c < columns; c++){
         printf("%c", *(row_start + c));
      }
      printf("\n");
   }
   free(maze);
   check_thread(pthread_mutex_destroy(&lock), "mutex destroy");
   return EXIT_SUCCESS;
}
