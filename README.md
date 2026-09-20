# Cache Simulator

CS3339 Homework 3 - Cache Simulator Implementation

## Description

This program simulates a configurable cache memory system. It processes a sequence of memory addresses and determines whether each access results in a cache hit or miss using LRU (Least Recently Used) replacement policy.

## Building

To compile the program, run:

```bash
make
```

This will create an executable named `cache_sim`.

## Running

The program requires three command-line arguments:

```bash
./cache_sim <num_entries> <associativity> <input_file>
```

- `num_entries`: Total number of cache entries (must be a power of 2)
- `associativity`: Cache associativity (must evenly divide num_entries)
- `input_file`: File containing space-separated memory addresses

Invalid cache shapes, zero values, and malformed numeric arguments are rejected with an error instead of being used to construct a cache.

### Example

```bash
./cache_sim 4 2 test_input
```

This simulates a 2-way set associative cache with 4 total entries.

## Output

The program creates a file named `cache_sim_output` containing one line per memory access:

```
<address> : HIT
<address> : MISS
```

## Cleaning

To remove compiled files and output:

```bash
make clean
```

## Testing

Run the regression suite with:

```bash
bash tests/run_tests.sh
```

The suite compiles both executables and checks basic LRU behavior, multi-word blocks, conflict and capacity classification, L1/L2 behavior, and invalid configurations.

## Implementation Details

- Replacement policy: LRU (Least Recently Used)
- Each cache entry contains: valid bit, tag, and reference counter
- Initial state: All cache entries are invalid
- Block size: 1 word per block

## Extra Credit Features

This implementation includes all three extra credit features in `cache_sim_extra`:

### 1. Multi-Word Blocks

Supports configurable block sizes (power of 2). Multiple consecutive words can be stored in a single cache block.

```bash
./cache_sim_extra <num_entries> <associativity> <input_file> <block_size>
```

Example:
```bash
./cache_sim_extra 4 2 test_input 2
```

With block_size=2, addresses are mapped to blocks where addresses N and N+1 share the same block.

### 2. Multi-Level Cache (L1 and L2)

Simulates a two-level cache hierarchy with separate L1 and L2 caches.

```bash
./cache_sim_extra <num_entries> <associativity> <input_file> <block_size> <L2_entries> <L2_assoc>
```

Example:
```bash
./cache_sim_extra 4 2 test_input 1 8 2
```

This creates:
- L1: 4 entries, 2-way set associative
- L2: 8 entries, 2-way set associative

Output format:
- `HIT (L1)` - Found in L1 cache
- `HIT (L2)` - Missed in L1, found in L2
- `MISS` - Missed in both caches

### 3. Miss Classification

Classifies each cache miss as one of three types:

- **COMPULSORY**: First access to a memory block (cold miss)
- **CAPACITY**: Cache is full and block was evicted due to limited capacity
- **CONFLICT**: Block was evicted due to set conflicts, but cache has capacity elsewhere

The classifier uses a fully associative shadow cache with the same total capacity as L1. The shadow cache observes every memory reference so its LRU state can distinguish set conflicts from true capacity pressure.

Output format:
```
<address> : MISS (COMPULSORY)
<address> : MISS (CAPACITY)
<address> : MISS (CONFLICT)
```

### Combined Example

All three extra credit features work together:

```bash
./cache_sim_extra 4 2 test_input 2 8 4
```

This simulates:
- L1 cache: 4 entries, 2-way, block size = 2 words
- L2 cache: 8 entries, 4-way, block size = 2 words
- With miss classification enabled
