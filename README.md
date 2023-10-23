[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-24ddc0f5d75046c5622901739e7c5dd533143b0c8e959d652212380cedb1ea36.svg)](https://classroom.github.com/a/wFj4JEAg)
[![Open in Visual Studio Code](https://classroom.github.com/assets/open-in-vscode-718a45dd9cf7e7f842a935f5ebbe5719a5e09af4491e668f4dbf3b35d5cca122.svg)](https://classroom.github.com/online_ide?assignment_repo_id=12525207&assignment_repo_type=AssignmentRepo)
# Introduction

As we have learned in class, each process has a stack area and a heap area.
While the stack is used to store the fixed-sized temporary objects, the heap is
dedicated to storing dynamically-allocated (also flexibly-sized) objects. Every
program uses a dynamic memory allocator to maintain the heap area. It separates
the heap area into multiple free or allocated *blocks* and keeps track of free
and allocated *blocks*.

There is no single optimal strategy for a dynamic memory allocator to manage the
heap; different strategies are used depending on the type of application and the
nature of its allocations (object sizes, allocation frequency, support for
resizing, internal and external fragmentation). The most common general-purpose
heap allocator is [glibc's malloc](https://www.gnu.org/software/libc/manual/html_node/The-GNU-Allocator.html).
It is not  unusual, however, to see performance-critical applications, like
network  protocol libraries and web browsers, using custom implementations of
heap allocators, which best suit their use cases.

Let's take an example to understand further.
When you type `int *location = (int*) malloc (len * sizeof(int));`, you are
calling the dynamic memory allocator to create a  virtual address space
whose size is `len * sizeof(int)` bytes and store the  starting address in
variable `location`.  When you include `stdlib.h`, call `malloc` in your C
program and compile it without linking any other dynamic memory allocator
library, you use the glibc's malloc implementation.

In this lab, we will implement one simple dynamic memory allocator that uses a
linked list data structure to track *blocks* and the first fit policy to
allocate *blocks*.

Our concrete objectives for this lab are:

* Get familiar with bitwise operations.
* Use `gdb` to debug segmentation faults.
* Write check functions to check the integrity of the heap.
* Implement one strategy to manage free blocks.
* Implement one coalescing policy for free blocks.
* Implement one allocation policy.

Below is the lab organization.

```{.sh}
- lab2
 - lib
   - memlib.c                # Code which models the heap
   - testlib.c               # Code for testing, which executes the trace and checks the integrity of the heap
   - mm-segregated.c         # Code for Exercise 1, 2, and 3
 - inc
   - memlib.h                # Header file which models the heap
   - test-utils.h            # Header file which defines the macros for testing
   - testlib.h               # Header file which defines the structs and declares the functions for testing
   - mm.h                    # Header file for Exercise
 - tests
   - tests-ex01              # Simple unit test which checks the basic implementation for Exercise 1 (This is used for grading)
   - tests-ex02              # Simple unit test which checks the basic implementation for Exercise 2 (This is used for grading)
   - tests-ex03              # Simple unit test which checks the basic implementation for Exercise 3 (This is used for grading)
   - tests-ex04              # Simple unit test which checks the basic implementation for Exercise 4 (This is used for grading)
   - tests-single            # Trace test which allows you to run one single trace (This is not used for grading)
   - tests-traces            # Trace test which runs several test traces

 - traces                    # Containing the traces for trace test. We will also have hidden traces for testing
```

You will write the code in the `mm-segregated.c` file in the `lib` folder.
The `inc` folder contains the header files describing the data structure layout for the tests.
The `tests` folder contains the respective test cases for testing your implementation.

To run all test cases for the exercise, execute the following command:
```{.sh}
make
```

To run the unittests for one exercise, execute the following command:
```{.sh}
make test-ex0[1-4]
```

To run the trace test for the exercise, execute the following command:
```{.sh}
make test-traces
```

To run a single trace test for the exercise, execute the following command:
```{.sh}
make test-single TRACE=[tracefile]
```
For example to run `alaska.rep` in the `traces` folder for the exercise, execute
```{.sh}
make test-single TRACE=alaska.rep
```

Note that we have only included some sample traces for testing locally. We have
more hidden traces on the server for grading purpose.

# Design

## Organization
The memory allocator maintains the whole heap area, which consists of `k`
Entries, Prologue Header, Blocks (either free or allocated) and Epilogue Header,
as shown in the Figure 1.



![heap](resources/heap.png)

As we will discuss in more detail below, we separate the whole heap into
multiple blocks and we need a way to manage all the free block for future
allocation. The easiest approach is to scan the whole heap for a free block in
allocation but this is very inefficient. A slightly more efficient approach is to
organize all free blocks using a long linked list. Although the search cost is
`O(number of free blocks)`, it is still better than searching the whole heap region.
Therefore, we are going to adopt this approach. In particular, we separate
the long linked list into multiple **free block linked lists** with each
Entry as its head, as shown in the Figure 2.

![heap](resources/free_list.png)

NOTE: For illustration purpose, we have shown the block size to be the same in
the Figure 2. However, this is an implementation choice and different free
block linked list can have diferent block size, which you will see later.

Let us take a look at the details of Entries, Prologue Header, Blocks and Epilogue Header:

1. **Blocks**: The allocator maintains the heap as a collection of **blocks**
  that vary in size. Each block is a **contiguous chunk of virtual memory
  region** that is either **allocated** or **free**. An allocated block is
  reserved for use by the application/program and a free block is available to
  be allocated. Whenever a C program calls `malloc(len)`, the allocator tries to
  find a free block whose size is at least the requested size `len`. After
  finding that block, the allocator marks the block as allocated. Whenever
  a program calls `free()`, the allocator converts the  allocated block pointed
  by the argument in `free()` to a free block and merges (coalesces) this free
  block with its neighbor free blocks.
2. **Entries**: The allocator uses entries to organize free blocks. Instead of
  keeping all the free blocks in one linked list, which can be very long,
  the allocator separates the free blocks into multiple **free
  block linked lists**. Each entry is the head of a **free block linked
  list**, and it stores the address of the first free block in that list.
  Each **free block linked list** only contains free blocks whose size is
  within a specific range. The allocator partitions the entry range by
  powers of 2:
```
[16B, 31B], [32B, 63B], [64B, 127B], ...
```
Here, the allocator's **minimum block size** is 16 bytes so the **free block
linked list** with Entry 0 stores free blocks whose size is `[16B, 31B]`. The
**free block linked list** with Entry `i` stores the free blocks whose size is
`[2^(i+4), 2^(i+5) - 1]`. Note that the **free block linked list** with Entry `k-1`
has a different block size range. In particular, it contains the free blocks
whose size is `[2^(k+3), +∞)`.

3. **Prologue Header**: It marks the start of the blocks. We choose the size of
  them to maintain the byte alignment. We will specify their structure and the
  alignment requirement in the *implementation section*.
4. **Epilogue Header**: It marks the end of the blocks in the heap area. We
  choose the size of them to maintain the byte alignment. We will specify their
  structure and the alignment requirement in the *implementation section*.


![entries](resources/entries.png)

## Operations
Besides efficiently organizing the whole heap, the dynamic memory allocator also
needs to consider the following issues:
1. **Placement:** How to choose an appropriate free block from all free
 blocks during the allocation phase?
2. **Splitting:** Should the allocator split the free block during the
 allocation phase, if the block size is larger than the requested number of
 bytes?
3. **Coalescing:** Should the allocator merge the free block with its neighbor
 free blocks? If so, when should it merge those free blocks?

We now explain the aforementioned operations for designing the memory allocator.

### 1. Allocating memory using a free block
When the allocator receives a request to allocate `n` bytes, the allocator
searches the free block linked lists for a free block that is large enough to
contain `n` bytes, as shown in the Figure 3. The actual manner is determined
by the *placement policy*. As you have learned in class, some common policies
are first fit, worst fit and best fit. In this lab, we choose to adopt the
**first fit policy**. We explain how the first policy works in our case and
illustrate it with a concrete example.

When a program calls `malloc(n)`, the allocator first identifies the free block
linked list, using the entry information, that may contain free blocks whose
size is greater or equal to `n` bytes. The allocator then searches in this
linked list to find the first free block that fits. If it finds a free block,
it returns that block. Otherwise, the allocator iterates over to the next
free block linked list and searches for a block whose size greater or equal to
`n` bytes. If the allocator reaches the end and still cannot find one free
block, it returns `NULL`. We use a set of examples to further illustrate how
allocation is handled.

![allocation](resources/allocate_example.png)


The allocator has `k=9` entries, resulting in `9` free block linked lists. The
size and starting address of each block is 8-byte aligned, as you can see
in the Figure 4. Suppose the allocator wants to allocate `56` bytes. It
calculates the head of a free block linked list, which *may* contain a free
block, whose size is `>= 56`. In this case, it is entry `1`. The allocator then
searches in the free block linked list whose head is entry `1` and then returns
the block whose size is 56 bytes, which is the red block shown in the Figure 4.


![allocation](resources/allocate_example1.png)

Now, suppose the allocator wants to allocate `104` bytes. It first
calculates the entry, which is `2` in this case. The allocator then searches
the free block linked list whose head is entry `2`. In  this case, it cannot
find a free block that satisfies the requirement. So it starts searching the
next free block linked list from entry `3` and returns the free block in
blue, as shown in the Figure 5.

![allocation](resources/allocate_example2.png)

Finally, suppose the allocator wants to allocate `8192` bytes. It will also
calculate the head from the size, which is entry `8` in this case. The
allocator searches the free block linked list and fails to find a free block. At
this time, the allocator returns `NULL` from the search function. Later the
allocator calls `mem_sbrk` to increase the heap size, creates a new free block
and allocates from this free block. We will talk about the details in the
*implementation* section.

An interesting fact here is that the first fit policy in the segregated linked
list will have memory utilization similar to the best fit policy.

### 2. Splitting the free block
Once the allocator finds a free block that fits, the next policy decision is
about how much of the free block will be used for allocation. One option is to
use that block entirely. This approach is simple and fast but the main
disadvantage is that it introduces *internal fragmentation*. The allocator,
instead, opts to *split* the free block into two parts. The first part will
become an allocated block and the second a new free block. The allocator will
then insert the newly created free block to its corresponding free block linked
list. Note that the whole block will be allocated as-is and will not be split if
the second part is less than **minumum block size**, which is 16 bytes in the
allocator. The split *only* happens if the second part is at least the **minimum
block size**,  We now illustrate the split with an example.


![find](resources/find.png)

Suppose the allocator wants to allocate `104` bytes and we have found a free
block that fits, as shown in the Figure 7.

![take](resources/take.png)

We first remove this free block from the free block linked list.

![calculate](resources/calculate.png)

Then we calculate the size of the first part and the size of the second part.
In this example, the first part is `104` bytes and the second part is `24`
bytes.

![insert](resources/insert.png)

Since `24` bytes is greater or equal to the minimum block size (`16`), we
create a new free block whose size is `24` bytes and insert the newly-created
free block at the *beginning* of the corresponding free block linked list.

### 3. Coalescing free blocks

When the allocator frees an allocated block, there might be other free blocks
adjacent to the newly freed block. The blocks are said to be adjacent when their
virtual address is contiguous. These adjacent blocks, if not coalesced,
can create lot of small unused free blocks. To mitigate this situation,
the allocator merges adjacent free blocks. Again, there is a policy decision
here on when to perform the coalescing. An allocator can opt for
immediate coalescing each time an allocated is freed or opt for deferred
coalescing until some allocation fails. In our allocator design, we choose
immediate coalescing because it is straightforward and can be performed in
constant time.  We need to consider four cases when performing the coalescing,
as shown in the Figure 11, illustrated with the heap layout.

![coalescing](resources/coalescing.png)

* **Case 1**: When block `i` is freed, while blocks `i-1` and `i+1` are still
    allocated. In this case, no coalescing is possible. The allocator inserts
    newly freed block (`i`) at the beginning of its corresponding free block
    linked list. The allocator finds the corresponding Entry by checking the size
    of the freed block.

* **Case 2**: Suppose, block `i-1` is an allocated block, while `i+1` is a free
    block. When the block `i` is freed, the allocator must coalesce both blocks
    `i` and `i+1` to form a big free block (circled in the blue dash line). The
    allocator then inserts the big free block at the beginning of the
    corresponding free block linked list.

* **Case 3**: Suppose, block `i-1` is a free block, while `i+1` is an allocated
    block. When the block `i` is freed, the allocator must coalesce both blocks
    `i-1` and `i` to form a big free block (circled in blue dash line). The
    allocator then inserts the big free block at the beginning of the
    corresponding free block linked list.

* **Case 4**: In this case, both blocks `i-1` and `i+1` are free blocks. When the
    block `i` is freed, the allocator coalesces all three blocks (`i-1`,
    `i`, `i+1`) to form a big free block (circled in blue dash line). The
    allocator then inserts the big free block at the beginning of the
    corresponding free block linked list.

NOTE: For cases 2, 3, and 4, the allocator must remove the freed blocks from
their free block linked list before coalescing blocks together. For instance, the
allocator should remove the block `i+1`, `i-1`, and both `i-1` and `i+1` from
their corresponding free block linked list before coalescing them with the block
`i`.

# Implementation

## Assumptions
Following are the assumptions we have made for this lab:
1. We run the test on a 64-bit machine. The allocator must be coded accordingly.
2. The address returned by the allocator should be 8-byte aligned
(last 3 digits zeroed) which is defined by `ALIGNMENT` in `mm-segregated.c`.
3. We use the term *word* to address 4-byte objects and *double word* to address
8-byte objects. They are defined in the `WSIZE` and `DSIZE` in `mm-segregated.c`.
4. The minimum block size is `16` bytes, which is defined in `MINSIZE`.
5. The number of free block linked list, i.e., the number of entries `k`, is `9`,
which is defined in `FREELIST_SIZE`.
6. The global variable (`free_list`) stores the starting address of the entry
array.
7. When the allocator calls `mem_sbrk()` to increase the heap size, the minimum
increased size is `4096` bytes, which is defined in `CHUNKSIZE`.
8. The size of the heap will be less than `2^32` bytes.  This does not imply
anything about the address but means the size can be fit within 32 bits.

## Block format

As mentioned earlier, there are two types of blocks, allocated blocks and free
blocks. We will first explain the free block. The format of a free block is as
follows.

### Free block

```
Free blocks:
                |---------------->
                |       next free block in the free block linked list
                |
+--------+-----------------+-----+--------+
| HEADER |  NEXT POINTER   | ... | FOOTER |
+--------+-----------------+-----+--------+
   4B    ^      8B                  4B
         |
         bp (block pointer, always 8-byte aligned)
```

Each free block has a HEADER and FOOTER field containing metadata for each free
block. The block pointer (`bp`) is the address at the end of a block's HEADER
field (Note: **not at the beginning of a block's HEADER field**). We use `bp`
as the address to refer to a block.

NEXT POINTER stores either `NULL` or the `bp` of next free block in the free
block linked list. If this free block is the last free block in the list, the
NEXT POINTER is `NULL`. We use `NEXT POINTER` field to chain all the free blocks
in a free block linked list.

The format of HEADER is as follows:

```
HEADER:
+----------------+---+---+---+
|      SIZE      | 0 | P | A |
+----------------+---+---+---+
      29b         1b  1b  1b
A: alloc bit (0: free, 1: allocated)
P: prev bit (0: previous block free, 1: previous block allocated)
```

The size of HEADER is 32 bits. Since the block pointer (`bp`) is 8-byte aligned,
the last 3 bits are guaranteed to be 0. We reuse the last 2 bits: The last
bit is an `alloc bit` indicating whether this block is allocated or not. The
second last bit is a `prev bit` indicating whether the previous block is
allocated or not. Note that the **first block of the heap** has its `prev bit`
always set to 1.

The format of FOOTER is as follows:
```
FOOTER:
+----------------+---+---+---+
|      SIZE      | 0 | 0 | A |
+----------------+---+---+---+
      29b         1b  1b  1b
A: alloc bit (0: free, 1: allocated)
```

The size of FOOTER is also 32 bits. We only use the last bit here indicating
whether this block is allocated or not. We do not maintain `prev bit` in FOOTER
because we want to reduce maintenance cost.

### Allocated block
```
Allocated blocks:
+--------+--------------------------------+
| HEADER |       PAYLOAD (aligned)        |
+--------+--------------------------------+
   4B    ^            >= 12B
         |
         bp (block pointer, always 8-byte aligned)
```

Each allocated block only has a HEADER containing metadata. In the allocated
blocks, the `bp` is the address at the end of a block's HEADER field (Note:
**not at the beginning of a block's HEADER field**) and also the starting
address of the PAYLOAD. PAYLOAD is where the users' data can be stored. When
`malloc` returns the address of an allocated block to the user, it actually
returns the `bp` of that block so the user will not clobber the metadata
information stored in HEADER.
The format of HEADER is as follows:

```
HEADER:
+----------------+---+---+---+
|      SIZE      | 0 | P | A |
+----------------+---+---+---+
      29b         1b  1b  1b
A: alloc bit (0: free, 1: allocated)
P: prev bit (0: previous block free, 1: previous block allocated)
```

The meaning of each field is identical to that of a free block. Note that 
the **first block of the heap** has its `prev bit` always set to 1.

You may wonder why we have HEADERs and FOOTERs. One reason is to keep the size
information. For example whenever we call `free()` with `bp` as argument, we can
use pointer arithmetics to find the HEADER and retrieve the size. Another reason
is for coalescing. In coalescing, we can use `prev bit` to know whether the
previous block is allocated or not and use size to get the header of the next
block, thus also knowing whether the next block is allocated or not. In this
way, we can perform constant-time coalescing.

### Prologue header
```
PROLOGUE HEADER:
+----------------+---+---+---+
|       0        | 0 | 1 | 1 |
+----------------+---+---+---+
      29b         1b  1b  1b
```
PROLOGUE HEADER is a special header. The `prev bit` and `alloc bit` is always 1 (for coalescing purposes). Its size is 4 bytes.

### Epilogue header
```
EPILOGUE HEADER:
+----------------+---+---+---+
|       0        | 0 | P | 1 |
+----------------+---+---+---+
      29b         1b  1b  1b
P: prev bit (0: previous block free, 1: previous block allocated)
```
EPILOGUE HEADER is a special header. The `alloc bit` is always 1. The `prev bit` indicates whether the previous block is allocated or not (for coalescing purposes). Its size is 4 bytes.

### Entry
```
ENTRY:

        |---------------->
        |       first free block in the free block linked list
        |
+-----------------+
|  NEXT POINTER   |
+-----------------+
       8B
```

Each entry is 8 bytes. It only contains a NEXT POINTER pointing to the `bp` of
the first free block in the free block linked list. If this linked list is
empty, NEXT POINTER is `NULL`.

## Support routines
The `memlib.c` simulates the memory system for the dynamic memory allocator. You
can invoke the following functions in `memlib.c`:
* `void *mem_sbrk(int incr)`: Expands the heap by `incr` bytes, where `incr` is
  a positive non-zero integer, and returns a generic pointer to the first byte
  of the newly allocated heap area.
* `void *mem_heap_lo(void)`: Returns a generic pointer to the first byte in the heap.
* `void *mem_heap_hi(void)`: Returns a generic pointer to the last byte in the heap.
* `size t mem_heapsize(void)`: Returns the current size of the heap in bytes.
* `size t mem_pagesize(void)`: Returns the system’s page size in bytes (4K on
  Linux systems).

## Exercise 1 (`mm_init`)

In `mm_init`, you need to initialize the heap and set the `free_list` (the
start of entries). After calling `mm_init`, the heap should look like as shown below:

![initialized_heap](resources/initialized_heap.png)

You need to perform the following steps:

1. Extend the heap by calling the `mem_sbrk()` function. The intial size of the
whole heap region should be the one as shown above, i.e., a combination
of CHUNKSIZE, number of entries (FREELIST_SIZE), PROLOGUE HEADER, and EPILOGUE HEADER.
Note that the `free_list` should point to the start of the heap if `mem_sbrk()`
returns successfully. Note that `mem_sbrk()` itself does not provide any
alignment guarantee and simply increase the heap by `incr` bytes.
2. If the `mem_sbrk()` fails (return value is `PERROR`), then return
`-1`;
3. Initialize the entries, PROLOGUE HEADER, and EPILOGUE HEADER. Refer to the
PROLOGUE HEADER and EPILOGUE HEADER sections for the inital values.
4. Set the HEADER and FOOTER of the free block whose size is `CHUNKSIZE`. Note
that this is the first block of the heap.
5. Then insert this free block at the beginning of the corresponding free block
linked list. The corresponding entry `i` is calculated in the following way `i
= min(FREELIST_SIZE - 1, ⌊log(size) - 4⌋);` The insertion needs to update the
entry and the NEXT POINTER field in the free block.
6. Finally, if everything is successfull, then return 0.

## Exercise 2 (`coalesce`)

Before we start to implement `malloc` and `free` in exercise 3 and 4, we first
implement the `coalesce()` function because both `malloc` and `free` need it.

The signature of this function is `void *coalesce(void  *bp)`. It takes a
generic pointer `bp` pointing to the free block for coalescing. It returns the
new `bp` of the coalesced free block. You must rely on the `prev bit` information
to figure whether the blocks are allocated. As we have discussed in the
**Coalesce free blocks** section, there are 4 cases to consider.

**Case 1: both the previous block and the next block are allocated blocks**

![case1](resources/case1.png)

In this case, you need to follow the following steps:

1. Insert the free block (the block in the middle) at the beginning of the
  corresponding free block linked list. The entry `i` is calculated in the
  following way `i = min(FREELIST_SIZE - 1, ⌊log(n) - 4⌋)`. Note both the entry
  and the NEXT POINTER needs to be updated.
2. Return `bp` of block i (the right most `bp` shown in the Figure 13).

**Case 2: the previous block is allocated and the next block free**.

![case2](resources/case2.png)

In this case, we need to perform the following steps as shown

1. Remove the next block from its free block linked list. The entry `i` is
  calculated in the following way `i = min(FREELIST_SIZE - 1, ⌊log(m2) - 4⌋);`
2. Update the HEADER and FOOTER of the newly coalesced block.
3. Insert the coalesced free block at the beginning of the corresponding free
  block linked list. The entry `i` is calculated in the following
  way `i = min(FREELIST_SIZE - 1, ⌊log(n + m2) - 4⌋)`. Note both the entry and
  the NEXT POINTER needs to be updated.
4. Return `bp` of block i (the right most `bp` shown in the Figure 14)

**Case 3: the previous block is free and the next block is allocated**.

![case3](resources/case3.png)

In this case, we need to perform the following steps as shown

1. Remove the previous block from its free block linked list. The entry `i` is
  calculated in the following way `i = min(FREELIST_SIZE - 1, ⌊log(m1) - 4⌋);`
2. Update the HEADER and FOOTER of the newly coalesced block.
3. Insert the coalesced free block at the beginning of the corresponding free
  block linked list. The entry `i` is calculated in the following
  way `i = min(FREELIST_SIZE - 1, ⌊log(m1 + n) - 4⌋);` Note both the entry and
  the NEXT POINTER needs to be updated.
4. Return `bp` of block `i-1` (i.e., the `bp` of the previous block, the right
  most `bp` shown in the Figure 15).

**Case 4: both the previous block and the next block are free**.

![case4](resources/case4.png)

In this case, we need to perform the following steps as shown

1. Remove the previous block from its free block linked list. The entry `i` is
  calculated in the following way `i = min(FREELIST_SIZE - 1, ⌊log(m1) - 4⌋);`.
2. Remove the next block from its free block linked list. The entry `i` is
  calculated in the following way `i = min(FREELIST_SIZE - 1, ⌊log(m2) - 4⌋);`.
3. Update the HEADER and FOOTER of the newly coalesced block.
4. Insert the coalesced free block at the beginning of the corresponding free
  block linked list. The entry `i` is calculated in the following
  way `i = min(FREELIST_SIZE - 1, ⌊log(m1 + n + m2) - 4⌋);`.
5. Return `bp` of block i-1 (i.e., the `bp` of the previous block, the right
  most `bp` shown in the Figure 16).

## Exercise 3 (`malloc`)
In `malloc(size_t size)`, we will try to allocate a free block and return
the `bp` of the free block. If the adequate block is not available, you need to
allocate a new free block using `mem_sbrk()`. Perform the following steps for
handling the `malloc` operation:

1. If `size` is 0 return `NULL`. Otherwise add the size of HEADER (4 bytes)
  to `size`. Adjust the size to be at least `MINSIZE` and 8-byte aligned. The
  adjust size is denoted as `adjusted_size`.
2. Try to find a free block that fits `adjusted_size` following the first fit
  policy as we have discussed in the **Place an allocated block** section. If
  we can find one such free block, save the `bp` of the free block. We denote
  the saved `bp` of this free block as `candidate_bp`. If we cannot find one such
  free block, `candidate_bp` is `NULL`.

![extend_heap](resources/extend_heap.png)

3. If `candidate_bp` is `NULL`, we call `mem_sbrk` to extend the heap size
  by `MAX(adjusted_size, CHUNKSIZE)`. We denote the return value
  of `mem_sbrk` as `heap_end`. If `heap_end` is `(void*)-1` (error), we
  return `NULL`. Otherwise, we set `candidate_bp = heap_end` and set the new
  EPILOGUE HEADER, which is the final word of the heap after extension. We also
  set the HEADER and FOOTER of the newly created free block, as shown in the
  Figure 17.  Then we coalesce the newly created free block with the previous
  final block (Block n in the Figure 17) by passing `candidate_bp` to the
  `coalesce()` function. The return value from coalescing is stored in
  `candidate_bp`.
4. Remove the free block pointed to by `candidate_bp` from its free block linked
  list.
5. Place `adjusted_size` bytes in the free block pointed by `candidate_bp`. We
  need to split the free block following the policy discussed in **Split the
  free block** section. If the free block is split into two, we need to update
  the HEADER of the allocated block, update the HEADER and FOOTER of the free
  block and insert the newly created free block into the free block linked
  list. If the free block is not split, the HEADER needs to be updated to turn
  a free block to an allocated block. Also the `prev bit` of the next block
  should be set to 1.
6. Return the `candidate_bp` as it points to the newly allocated block.


## Exercise 4 (`free`)

In `free(void* ptr)`, we will free an allocated block whose `bp` is `ptr`. You
need to perform the following steps:

1. Check whether `ptr` is `NULL` or not (For `ptr` not `NULL`, you can safely
assume that the `ptr` is valid).
2. Update the HEADER and FOOTER of this block to convert an allocated block to a
  free block.
3. Update the `prev bit` of next block's HEADER to indicate its previous block
  is now free.
4. Coalesce the newly created free block with its neighbor blocks by
  passing `bp` to the coalesce function. 

# Debugging
## Trace format
The meaning of the first four lines are following:
```
line 0: weight of the trace (not used in our lab)
line 1: index, which is the size of the metadata array (each entry records 
metadata information used for allocation and free)
line 2: the number of requests
line 3: ignore checking on block ranges (not used in our lab)
```
The meaning of each line:
**allocation**
```
a index [size]
```
Above is the format of an allocation. The first number is the `index` in the 
metadata array where the metadata information will be recorded. The meatadata 
information includes the start address returned from calling your `malloc` 
and size information.
`size` is the allocation size. If omitted, it will take the value from the 
last allocation request in the trace file where the `size` is specified.

**free**
```
f index
```
Free the block which was allocated in the allocation request recorded in the 
`index` entry of the metadata array

**realloc**
```
r index size
```
Free the block which was allocated in the allocation request recorded in the 
`index`-th entry of the metadata array. Then allocate `size` bytes again by 
calling your `malloc`. The metadata information will be recorded in the 
`index`-th entry of the metadata array again.

## What is evaluated in the trace
The traces test will check whether your memory allocator is valid or not. It
checks the following points: 
- The return address of `malloc` is 8 byte-aligned
- The block that `malloc` allocates is within the heap area
- The allocated blocks does not overlap with other allocated blocks
- The block is not double-freed in `free`
- The allocated block is not altered before it is `free`-d (including the
starting address, end address and the payload) 

So if your allocator only has a valid `malloc` and does nothing in the `free`,
the trace test can pass. However if you do something wrong in `free`, the trace
test will fail. 


## Attach gdb to debug
### Unittest
```
gdb ./tests/tests-ex0[1-4]/test-ex0[1-4]-1
```
For example, to debug the unit test in the first exercise, use the following 
command
```
gdb ./tests/test-ex01/test-ex01-1
```

### Single trace
```
gdb --args ./tests/tests-single/test-single-1 -f [tracefile] -D 
```
For example, to debug the tracefile `alaska.rep`, use the following command,
```
gdb --args ./tests/tests-single/test-single-1 -f alaska.rep -D 
```

# Submission
The lab spans three weeks, and has a deadline at 23:59 on 12/11/2023.
The submission steps are the same as Lab 1 (i.e., you just push code to the GitHub repository before the deadline).

# Appendix
The appendix describes some macros defined in `mm-segregated.c`. You can also 
define your own macros.

`GET(pointer)`
Get a word from the pointer. In our lab a word is 4 bytes

`PUT(pointer, val)`
Put a word to the location pointed by the pointer

`PACK(size, bits)`
Combine bits into a specified value; uesful for setting bits


The next 3 macros should be used for pointers to a block's HEADER, which is the 
address at the **beginning of a block** (Note: not the `bp` which is the address 
at the end of a block's HEADER)! 

`GET_SIZE(__block_header_ptr__)` 
Retrieve the size of the block

`GET_ALLOC(__block_header_ptr__)`
Whether this block is allocated or not. It returns `1` if allocated, `0` otherwise

`GET_PREV_ALLOC(__block_header_ptr__)`  
Whether the prev block is allocated or not. It returns `2` if allocated, `0` 
otherwise


The following macros should be used for `bp` (which is the address at the 
end of a block's HEADER)!

`HEADER_POINTER(bp)`
Get the pointer to the HEADER from `bp`

`FOOTER_POINTER(bp)`
Get the pointer to the FOOTER from `bp`

`NEXT_BLKP(bp)`
Get the `bp` of the next block from `bp`

`PREV_BLKP(bp)`
Get the `bp` of the previous block from `bp` Use it carefully!


`GET_NEXT_FREE_BLOCK(bp)`
Get the `bp` of next free block from the NEXT POINTER field of the block pointed 
by `bp`. Used for traversing the free block linked 
list

`SET_NEXT_FREE_BLOCK(bp, __nextbp__)`
Set `__nextbp__` into the NEXT POINTER field of the block pointed by `bp` 

**Note:**
1. In the macros, we convert the generic pointer `void*` to `char*` because it
   is not allowed to perform pointer arithmetic with `void*`
2. In the macros, we convert the generic pointer `void*` to `size_t` to be able
   to store a pointer to where a generic double pointer points to