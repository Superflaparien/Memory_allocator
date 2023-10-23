/* single word (4) or double word (8) alignment */
#define ALIGNMENT 8

/* rounds up to the nearest multiple of ALIGNMENT */
#define ALIGN(p) (((size_t)(p) + (ALIGNMENT - 1)) & ~0x7)

/* Basic constants and macros*/
#define WSIZE 4                   /* Word and header/footer size */
#define DSIZE 8                   /* Double word size */
#define CHUNKSIZE (1 << 12)       /* Extended heap by this amount */
#define MINBLOCKSIZE (DSIZE << 1) /* The minumum block size */

#define MAX(x, y) ((x) > (y) ? (x) : (y))

#define PACK(size, alloc) ((size) | (alloc))
#define GET(p) (*(unsigned int *)(p))
#define PUT(p, val) (*(unsigned int *)(p) = val)
#define GET_SIZE(p) (GET (p) & ~0x7)
#define GET_ALLOC(p) (GET (p) & 0x1)

#define HDRP(bp) ((char *)(bp)-WSIZE)
#define FTRP(bp) ((char *)(bp) + GET_SIZE (HDRP (bp)) - DSIZE)

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE (((char *)(bp)-WSIZE)))
#define PREV_BLKP(bp) ((char *)(bp)-GET_SIZE (((char *)(bp)-DSIZE)))

#define PREV_FREE_BLKP(bp) ((char *)(bp)-GET (bp))
#define NEXT_FREE_BLKP(bp) ((char *)(bp) + GET ((char *)bp + WSIZE))
#define GET_PREV_OFFSET(bp) (GET (bp))
#define GET_NEXT_OFFSET(bp) (GET ((char *)bp + WSIZE))
#define PUT_PREV_OFFSET(bp, val) (PUT (bp, val))
#define PUT_NEXT_OFFSET(bp, val) (PUT ((char *)bp + WSIZE, val))

#define GET_PREV_ALLOC(p)                                                     \
  (GET (p) & 0x2) /* Whether the prev block is allocated or not */

#define HDRP(bp) ((char *)(bp)-WSIZE)
#define FTRP(bp) ((char *)(bp) + GET_SIZE (HDRP (bp)) - DSIZE)

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE (((char *)(bp)-WSIZE)))
#define PREV_BLKP(bp) ((char *)(bp)-GET_SIZE (((char *)(bp)-DSIZE)))

/* free list related macros, should be invoked only on free block pointers */
#define FREELIST_SIZE 9 /* number of free list headers, each 8 bytes */
/* returns the pointer of next free block */
#define NEXT_FREE_BLOCK(bp) ((void *)(*(size_t *)(bp)))
/* set pointer of next free block */
#define SET_NEXT_FREE(bp, nextp) (*(size_t *)(bp) = (size_t)(nextp))