# Cache and Optimization Analysis

Name: Adir Strauchler

## 1. Struct layout

Explain why `Tile` contains padding. Identify each padding region and explain why it exists.

Padding is required so that data is always brought into the cache in its entirety and without missing some bits of a single primitive data type.

The padding in Tile ranges from bits 1-2 (so that the first short in the values array is stored at a multiple of 2), from 50-52 (so that the checksum int is stored at a multiple of 4), and from 57-60 (so that the entire Tile struct is aligned at 60 a multiple 4 - the size of the checksum; the largest data size in the struct)


## 2. Policy report

Run:

```bash
make policy-report
```

Paste the twelve result rows below.

```text
replacement,write policy,store-miss policy,hits,misses,evictions,write backs,lower writes,total cost
FIFO,write-through,write-allocate,21348,540,540,0,8064,452088
FIFO,write-through,no-write-allocate,21240,648,540,0,8064,457488
FIFO,write-back,write-allocate,21348,540,540,540,540,75888
FIFO,write-back,no-write-allocate,21240,648,540,8,116,60088
LRU,write-through,write-allocate,21348,540,540,0,8064,452088
LRU,write-through,no-write-allocate,21240,648,540,0,8064,457488
LRU,write-back,write-allocate,21348,540,540,540,540,75888
LRU,write-back,no-write-allocate,21240,648,540,8,116,60088
Random,write-through,write-allocate,16276,5612,5620,0,8064,705688
Random,write-through,no-write-allocate,14480,7408,4772,0,8064,795488
Random,write-back,write-allocate,16276,5612,5620,3069,3069,455938
Random,write-back,no-write-allocate,14480,7408,4772,1,2645,524538
```

## 3. Replacement policy

Which replacement policy did you choose in `choose_cache_configuration`? Use your measured hits, misses, and evictions to explain why it was appropriate for this workload. If two policies tied, explain why the access pattern made their decisions equivalent.

I chose to use FIFO. FIFO and LIFO performed equivalently but FIFO has less overhead as it only requires managing a queue (which  is less complicated and more efficient than a heap). Both had 21240 hits and 648 misses and 540 evictions. The reason this workload provided such a high hit to miss ratio using both FIFO and LIFO is because this workload accesses lots of data from each Tile independently without looking at other Tiles and never looks at a Tile again after it moves on to the next Tile. Each Tile fits should be able to fit into one or two cache lines so when it comes time to evict both FIFO and LIFO will only evict Tile structs that have already been analyzed and will not be looked at again later in the code. 

## 4. Write policy

Did write-through or write-back perform better? Explain the result using dirty bits, repeated writes, write backs, and lower-level writes.

WRITE_BACK performed better. This is because the code writes to the same Tile many times while the tile is still in cache. Using WRITE_TROUGH would have ignored the dirty bit and sent the data to RAM with a slow lower level write for each of the approximately 14 writes each struct uses . This is why there were 8064 lower level writes using WRITE_TROUGH which performs a write every time there is a write. Using write back lowered that number to worst case scenario 540 (the exact number of cache evictions) it keeps track of the dirty bit and doesn't do a write back unless it needs the spot in the cache that that Tile is occupying (in which case it will do a write back if the dirty bit is on - meaning there been a write to that tile).

## 5. Store-miss policy

Did write-allocate or no-write-allocate perform better? Explain whether a line written on a miss was reused soon afterward.

No-write-allocate performed significantly better. This is because cache misses on writes occur most frequently on the bits storing checksum and dirty which are stored at the end of the struct away from the rest of the values, which occurs after the rest of the struct has been processed when the struct will not be used again. The frequent writes to the values array always occur on structs that are in cache as the code reads those bits to perform arithmetic before writing 

## 6. Program organization

Compare the supplied naive simulated workload with your optimized simulated workload. Explain how your order of accesses changed temporal and spatial locality.

I changed temporal locality by accessing each value once to perform both the update to the values array and to calculate the checksum instead of performing two array accesses. I improved spatial locality by reversing the order of the loops and accessing by row then column ensuring that when I move on to the next struct I am accessing bites in close proximity and also by performing the dirty bit and checksum writes immediately after processing the Tile containing those bits while that tile is still in cache.

## 7. 2D traversal

Explain how the real C grid is laid out in memory. Compare the address jump made by moving to the next column with the address jump made by moving to the next row while keeping the same column.

I explained this in number 6. C stores each column right next to each other but separates each row by all the data in each column in the previous row. That is why it is better to iterate over columns in the inner loop where they will be processed  one immediately after the other.

## 8. Loop unrolling

What loop-control work is performed once per four values in your unrolled checksum but once per value in a normal scalar loop?

When using a regular loop the sum is calculated during each iteration (meaning once for each value) as opposed to when using loop unrolling when it is done once for every 4 values (because each iteration includes 4 values).

## 9. SIMD

How many `short` lanes are processed by your 128-bit SSE2 operation? Why do the final four lanes need separate scalar handling?

There are 8 shorts in each 128-bit operation because each short is 16 bits meaning 8 of them fit into 128. Because each tile contains 12 bits the remaining 4 need to be processed separately because 4 is less than 8 so we can’t use 128-bit operation.

## 10. Final benchmark

Paste your result from:

```bash
make benchmark
```

```text
Naive median:     0.035630 seconds
Optimized median: 0.003321 seconds
Improvement:      90.7%
PASS: performance target reached
```

Explain which parts of the speedup come from better memory locality and which parts come from reducing instruction overhead or processing multiple values per instruction.

The first 8 values of each Tile are processed with SSE2 which speeds up processing by processing multiple values per instruction. And the last 4 values of the Tile are processed using memory unrolling which reduces instruction overhead. The loop itself iterates through columns in the inner loop and not rows which has better memory locality. And the fact that all Tiles are processed entirely including the dirty bit and checksum before moving on to the next tile also creates better memory locality. 

## 11. Inlining tradeoff

Would inlining a tiny helper always improve the program? Explain the possible benefit and the possible instruction-cache/code-size cost discussed in lecture.

NO. Inlining could improve performance by removing the prologue and epilogue and minimizing pushes to the stack. But it could also diminish performance if it ends up creating a really long compiled file that takes a long time to load in and out of memory. 
