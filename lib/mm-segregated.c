#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "memlib.h"
#include "mm.h"

/*
 * If you want debugging output, use the following macro.  When you hand
 * in, remove the #define DEBUG line.
 */
// #define DEBUG
#ifdef DEBUG
#define dbg_printf(...) printf (__VA_ARGS__)
#define dbg_checkheap(x) mm_checkheap (x)
#else
#define dbg_printf(...)
#define dbg_checkheap(x)
#endif

/* do not change the following! */
#ifdef DRIVER
/* create aliases for driver tests */
#define malloc mm_malloc
#define free mm_free
#define realloc mm_realloc
#define calloc mm_calloc
#endif /* def DRIVER */

/* single word (4) or double word (8) alignment */
#define ALIGNMENT 8

/* rounds up to the nearest multiple of ALIGNMENT */
#define ALIGN(p) (((size_t)(p) + (ALIGNMENT - 1)) & ~0x7)

/* basic constants and macros */
#define WSIZE 4             /* Word and header/footer size */
#define DSIZE 8             /* Double word size */
#define CHUNKSIZE (1 << 12) /* Extended heap by 4096 */
#define MINSIZE 16          /* mininum block size */
#define PERROR ((void *)-1) /* Error from mem_sbrk() */

#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define MIN(x, y) ((x) < (y) ? (x) : (y))

/*
 * Getter/Setter macros for HEADER/FOOTER/PROLOGUE HEADER/EPILOGUE HEADER.
 */
/* Get a word from the pointer */
#define GET(pointer) (*(unsigned *)(pointer))

/* Put a word to the location pointed by the pointer */
#define PUT(pointer, val) (*(unsigned int *)(pointer) = val)

/* Combine bits into a specified value; uesful for setting bits */
#define PACK(size, bits) ((size) | (bits))

/*
 * Retrieve the size of the block using the header pointer as an input
 */
#define GET_SIZE(__block_header_ptr__) (GET (__block_header_ptr__) & ~0x7)

/*
 * Whether this block is allocated or not, using the header pointer as an input
 */
#define GET_ALLOC(__block_header_ptr__) (GET (__block_header_ptr__) & 0x1)

/*
 * Whether the prev block is allocated or not, using the header pointer as an
 * input
 */
#define GET_PREV_ALLOC(__block_header_ptr__) (GET (__block_header_ptr__) & 0x2)

/* Get the pointer to the HEADER from bp */
#define HEADER_POINTER(bp) ((char *)(bp)-WSIZE)

/* Get the pointer to the FOOTER from bp */
#define FOOTER_POINTER(bp)                                                    \
  ((char *)(bp) + GET_SIZE (HEADER_POINTER (bp)) - DSIZE)

/* Get the bp of the next block */
#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE (((char *)(bp)-WSIZE)))

/* Get the bp of the previous block. Use it carefully! */
#define PREV_BLKP(bp) ((char *)(bp)-GET_SIZE (((char *)(bp)-DSIZE)))

/* Free block linked list related macros.
 * Should be invoked only on free block pointers
 */

#define FREELIST_SIZE 9 /* Number of Entries. Each DSIZE bytes */

/* Get the bp of next free block.
 * Used for traversing the free block linked list
 */
#define GET_NEXT_FREE_BLOCK(bp) ((void *)(*(size_t *)(bp)))

/* Set __nextbp__ into the NEXT POINTER field */
#define SET_NEXT_FREE_BLOCK(bp, __nextbp__)                                   \
  (*(size_t *)(bp) = (size_t)(__nextbp__))

/* end basic constants and macros */

/* private global variables */
char *free_list; /* begin of free list header */
/* end private global variables */



/* Exercise 1 */
int mm_init(void) {
    // Calculate the size needed for the initial heap
    int init_size = 2 * WSIZE + (FREELIST_SIZE * DSIZE) + CHUNKSIZE;

    // Extend the heap
    free_list = mem_sbrk(init_size);

    // Check for errors from mem_sbrk
    if (free_list == PERROR) {
        return -1;
    }


    // Set up the prologue header and footer
    PUT((free_list + FREELIST_SIZE * DSIZE), 3);          // Prologue header
    PUT((free_list + WSIZE + FREELIST_SIZE*DSIZE + CHUNKSIZE), PACK(0,1));  // Epilogue Header


    for (int i = 0; i < FREELIST_SIZE; i++)
    {
      PUT((free_list + i * DSIZE), NULL);
    }
    


    // Initialize the first free block and its entry
    char *first_free_block = free_list + FREELIST_SIZE * DSIZE + 2 * WSIZE;
    size_t first_free_size = CHUNKSIZE;
    PUT(HEADER_POINTER(first_free_block), PACK(first_free_size, 2));  // Free block header

    PUT(FOOTER_POINTER(first_free_block), PACK(first_free_size, 0));  // Free block footer

    // Set the NEXT POINTER of the first free block to NULL
    SET_NEXT_FREE_BLOCK(first_free_block, NULL);

    SET_NEXT_FREE_BLOCK(free_list + 8*DSIZE, first_free_block);


    return 0;
}



/* Exercise 2 */
void setBlockInCorrectList(void *bp);
void removeBlockFromList(void *bp);
void fuseBlockWithNext(void *bp);

void *
coalesce (void *bp)
{
  int study_case;

  int isNextBlockAllocated = GET_ALLOC(HEADER_POINTER(NEXT_BLKP(bp)));
  int isPrevBlockAllocated = GET_PREV_ALLOC(HEADER_POINTER(bp));
  if (isPrevBlockAllocated) {
    if (isNextBlockAllocated) 
    {study_case = 1;}else 
    {study_case = 2;}
  } else {
    if(isNextBlockAllocated) 
    {study_case = 3;} else 
    {study_case = 4;}
  }

  void *prev;

  printf("Study case %d\n", study_case);

  switch (study_case)
  {
  case 1:
    setBlockInCorrectList(bp);
    return bp;
  case 2:
    removeBlockFromList(NEXT_BLKP(bp));
    fuseBlockWithNext(bp);
    setBlockInCorrectList(bp);

    return bp;
  case 3:
    prev = PREV_BLKP(bp);

    removeBlockFromList(prev);
    fuseBlockWithNext(prev);
    setBlockInCorrectList(prev);
    
    return prev;
    break;
  case 4:
    removeBlockFromList(NEXT_BLKP(bp));
    fuseBlockWithNext(bp);

    prev = PREV_BLKP(bp);
    
    removeBlockFromList(prev);
    fuseBlockWithNext(prev);
    setBlockInCorrectList(prev);

    return prev;
    break;
  default:
  printf("ERROR COALESCE STUDY CASE\n");
    break;
  }
  return NULL;
}

void setBlockInCorrectList(void *bp) {
  int size = GET_SIZE(HEADER_POINTER(bp));
  int i = MIN(FREELIST_SIZE-1, (int) (log(size)/log(2) - 4));

  SET_NEXT_FREE_BLOCK(bp, GET_NEXT_FREE_BLOCK(free_list + i*DSIZE));
  SET_NEXT_FREE_BLOCK(free_list + i*DSIZE, bp);
}

void removeBlockFromList(void *bp){
  int size = GET_SIZE(HEADER_POINTER(bp));
  int i = MIN(FREELIST_SIZE-1, (int) (floor(log(size)/log(2)) - 4));

  void *prevBlock = free_list + i * DSIZE;
  int found = 0;

  for(void *block = GET_NEXT_FREE_BLOCK(free_list + i * DSIZE); 
      !(block == NULL || found);
      block = GET_NEXT_FREE_BLOCK(block)) 
      {
        if (GET_NEXT_FREE_BLOCK(block) == bp) {
          prevBlock == block;
          found = 1;
        }
      }
  
  // if (found == 0) {printf("REMOVE BLOCK FROM LIST ERROR \n");}

  SET_NEXT_FREE_BLOCK(prevBlock, GET_NEXT_FREE_BLOCK(bp));

  //printf("IN PROGRAM : free_list + i * DSIZE = %p\n", (free_list + i * DSIZE));

}

void fuseBlockWithNext(void *bp){
  int header = GET_SIZE(HEADER_POINTER(bp)) + GET_SIZE(HEADER_POINTER(NEXT_BLKP(bp))) + GET_PREV_ALLOC(HEADER_POINTER(bp));
  int footer = GET_SIZE(HEADER_POINTER(bp)) + GET_SIZE(HEADER_POINTER(NEXT_BLKP(bp)));

  PUT(HEADER_POINTER(bp), header);
  PUT(FOOTER_POINTER(bp), footer);
}


/* Exercise 3 */

void *get_allocated_space(size_t size, int list_index);

void *
malloc (size_t size)
{
  if (size == 0) return NULL;

  size_t adjusted_size = ALIGN(MAX(MINSIZE, size + WSIZE));

  int list_id = MIN(FREELIST_SIZE-1, (int) (log(adjusted_size)/log(2) - 4)); //TOWAS log(size)

  void *candidate_bp = NULL;


  while (list_id < FREELIST_SIZE && candidate_bp == NULL)
  {
    candidate_bp = get_allocated_space(adjusted_size, list_id);

    list_id++;
  }
  
  if (candidate_bp == NULL)
  {
    printf("NEED MORE ALLOC SPACE\n");
    size_t alloc_size = MAX(adjusted_size, CHUNKSIZE);
    void *heap_end = mem_sbrk(alloc_size);
    if (heap_end == (void*)-1) {return NULL;}
    candidate_bp = heap_end;

    // //Previous Epilogue header becomes new block Header
    PUT(HEADER_POINTER(candidate_bp), 
      PACK(alloc_size, GET_PREV_ALLOC(HEADER_POINTER(candidate_bp))));
    
    //New FOOTER POINTER
    PUT(FOOTER_POINTER(candidate_bp), 
      PACK(alloc_size, GET_PREV_ALLOC(HEADER_POINTER(candidate_bp)) + 1));

    //New Epilogue Header
    PUT((HEADER_POINTER(NEXT_BLKP(candidate_bp))), PACK(0,1));

    candidate_bp = coalesce(candidate_bp);
  } else {
    removeBlockFromList(candidate_bp);
  }

  if (GET_SIZE(HEADER_POINTER(candidate_bp)) > (adjusted_size + MINSIZE))
  {
    size_t total_size_before_split = GET_SIZE(HEADER_POINTER(candidate_bp));
    //SPLIT
    //update the HEADER of the allocated block
    PUT(HEADER_POINTER(candidate_bp), 
      PACK(adjusted_size, GET_PREV_ALLOC(HEADER_POINTER(candidate_bp)) + 1));
    //update the HEADER and FOOTER of the free block
    size_t new_block_size = total_size_before_split - adjusted_size;
    PUT(HEADER_POINTER(NEXT_BLKP(candidate_bp)), 
      PACK(new_block_size, 2)); //2

    PUT(FOOTER_POINTER(NEXT_BLKP(candidate_bp)), 
      PACK(new_block_size, 0)); //0
    //insert the newly created free block into the free block linked list
    setBlockInCorrectList(NEXT_BLKP(candidate_bp));
  } else{
    //If the free block is not split, the HEADER needs to be updated to turn a free block to an allocated block. 
    int metadata = 1;
    if (GET_PREV_ALLOC(HEADER_POINTER(candidate_bp))) {metadata+=2;}

    PUT(HEADER_POINTER(candidate_bp), 
      PACK(GET_SIZE(HEADER_POINTER(candidate_bp)), metadata));
  }

  //The prev bit of the next block should be set to 1.
  char* next_block_header = HEADER_POINTER(NEXT_BLKP(candidate_bp));

  int metadata = 2;
  if (GET_ALLOC(next_block_header) == 1) metadata+=1;

  PUT(next_block_header, PACK(GET_SIZE(next_block_header), metadata));

  
  
  return candidate_bp;
}


void *get_allocated_space(size_t size, int list_index){
  char *bp = GET_NEXT_FREE_BLOCK(free_list + list_index * DSIZE);

  while (bp != NULL && GET_SIZE(HEADER_POINTER(bp)) < size)
  {
    bp = GET_NEXT_FREE_BLOCK(bp);
  }
  
  return bp;
}


/* Exercise 4 */
void
free (void *ptr)
{
  if(ptr != NULL) {
    void* head_ptr = HEADER_POINTER(ptr);
    //Update HEADER & FOOTER of block
    PUT(head_ptr, 
      PACK(GET_SIZE(head_ptr), GET_PREV_ALLOC(head_ptr)));
    PUT(FOOTER_POINTER(ptr), PACK(GET_SIZE(head_ptr), 0));

    //Update HEADER of NEXT block
    PUT(HEADER_POINTER(NEXT_BLKP(ptr)),
      PACK(GET_SIZE(HEADER_POINTER(NEXT_BLKP(ptr))), GET_ALLOC(HEADER_POINTER(NEXT_BLKP(ptr)))));

    coalesce(ptr);
  }
}

/**
 * @brief   Change the size of an allocated block starting at @c oldptr to
 * @c size
 * @param   oldptr pointer to the old allocated block
 * @param   size the new size
 * @return  pointer to the new allocated block whose size is @c size. NULL on
 * error
 */
void *
realloc (void *oldptr, size_t size)
{
  size_t oldsize;
  void *newptr;

  /* If size == 0 then this is just free, and we return NULL. */
  if (size == 0)
    {
      free (oldptr);
      return 0;
    }

  /* If oldptr is NULL, then this is just malloc. */
  if (oldptr == NULL)
    {
      return malloc (size);
    }

  newptr = malloc (size);

  /* If realloc() fails the original block is left untouched  */
  if (!newptr)
    {
      return 0;
    }

  /* Copy the old data. */
  oldsize = GET_SIZE (HEADER_POINTER (oldptr));
  if (size < oldsize)
    oldsize = size;
  memcpy (newptr, oldptr, oldsize);

  /* Free the old block. */
  free (oldptr);

  return newptr;
}

/**
 * @brief   allocate @c nmemb * @c size bytes, initialize them to 0
 * and return the pointer to the allocated block
 * @param   nmemb the number of members
 * @param   size the size of each member
 * @return  pointer to the allocated block. NULL on error
 */
void *
calloc (size_t nmemb, size_t size)
{
  size_t bytes = nmemb * size;
  void *newptr;

  newptr = malloc (bytes);
  memset (newptr, 0, bytes);

  return newptr;
}

/**
 * @brief   check if a pointer is in the heap
 * @param   p the pointer
 * @return  if @c p is in the heap
 */
static int
in_heap (const void *p)
{
  return p <= mem_heap_hi () && p >= mem_heap_lo ();
}

/**
 * @brief   check if a pointer is aligned to 8 bytes
 * @param   p the pointer
 * @return  if @c p is aligned
 */
static int
aligned (const void *p)
{
  return (size_t)ALIGN (p) == (size_t)p;
}

/**
 * @brief   check whether the heap is consistent
 * @param   lineno the line where the @c mm_checkheap is called
 * @note    the function is used for debugging. You can implement
 * whatever logic that helps. This function will not be evaluated.
 */
void
mm_checkheap (int lineno)
{
}
