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

## Implementation Details

- Replacement policy: LRU (Least Recently Used)
- Each cache entry contains: valid bit, tag, and reference counter
- Initial state: All cache entries are invalid
- Block size: 1 word per block
