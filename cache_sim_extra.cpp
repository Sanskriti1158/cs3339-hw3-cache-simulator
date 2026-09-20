#include <iostream>
#include <fstream>
#include <cstdlib>
#include <set>
#include <cmath>
#include <cerrno>
#include <climits>

using namespace std;

bool parse_positive_unsigned(const char* text, unsigned& value) {
  errno = 0;
  char* end = NULL;
  unsigned long parsed = strtoul(text, &end, 10);

  if (errno != 0 || end == text || *end != '\0' || parsed == 0 || parsed > UINT_MAX) {
    return false;
  }

  value = static_cast<unsigned>(parsed);
  return true;
}

bool is_power_of_two(unsigned value) {
  return value != 0 && (value & (value - 1)) == 0;
}

bool is_valid_cache_shape(unsigned entries, unsigned assoc) {
  return is_power_of_two(entries) && assoc <= entries && entries % assoc == 0;
}

class Entry {
public:
  Entry();
  ~Entry();

  void set_tag(unsigned _tag) { tag = _tag; }
  unsigned get_tag() { return tag; }

  void set_valid(bool _valid) { valid = _valid; }
  bool get_valid() { return valid; }

  void set_ref(int _ref) { ref = _ref; }
  int get_ref() { return ref; }

private:
  bool valid;
  unsigned tag;
  int ref;
};

Entry::Entry() {
  valid = false;
  tag = 0;
  ref = 0;
}

Entry::~Entry() {
}

class Cache {
public:
  Cache(unsigned _num_entries, unsigned _assoc, unsigned _block_size);
  ~Cache();

  int get_index(unsigned long addr);
  unsigned get_tag(unsigned long addr);
  unsigned long get_block_addr(unsigned long addr);

  bool hit(unsigned long addr);
  void update(unsigned long addr);

  unsigned get_num_entries() { return num_entries; }

private:
  unsigned assoc;
  unsigned num_entries;
  unsigned num_sets;
  unsigned block_size;
  unsigned offset_bits;
  Entry **entries;
};

Cache::Cache(unsigned _num_entries, unsigned _assoc, unsigned _block_size) {
  num_entries = _num_entries;
  assoc = _assoc;
  block_size = _block_size;
  num_sets = num_entries / assoc;

  offset_bits = 0;
  unsigned temp = block_size;
  while (temp > 1) {
    offset_bits++;
    temp >>= 1;
  }

  entries = new Entry*[assoc];
  for (unsigned i = 0; i < assoc; i++) {
    entries[i] = new Entry[num_sets];
    for (unsigned j = 0; j < num_sets; j++) {
      entries[i][j].set_valid(false);
      entries[i][j].set_tag(0);
      entries[i][j].set_ref(i);
    }
  }
}

Cache::~Cache() {
  for (unsigned i = 0; i < assoc; i++) {
    delete[] entries[i];
  }
  delete[] entries;
}

unsigned long Cache::get_block_addr(unsigned long addr) {
  return addr >> offset_bits;
}

int Cache::get_index(unsigned long addr) {
  unsigned long block_addr = get_block_addr(addr);
  return block_addr % num_sets;
}

unsigned Cache::get_tag(unsigned long addr) {
  unsigned long block_addr = get_block_addr(addr);
  return block_addr / num_sets;
}

bool Cache::hit(unsigned long addr) {
  int index = get_index(addr);
  unsigned tag = get_tag(addr);

  for (unsigned i = 0; i < assoc; i++) {
    if (entries[i][index].get_valid()) {
      if (entries[i][index].get_tag() == tag) {
        int target_ref = entries[i][index].get_ref();
        for (unsigned k = 0; k < assoc; k++) {
          int this_ref = entries[k][index].get_ref();
          if (this_ref > target_ref) {
            entries[k][index].set_ref(this_ref - 1);
          }
        }
        entries[i][index].set_ref(assoc - 1);
        return true;
      }
    }
  }
  return false;
}

void Cache::update(unsigned long addr) {
  int index = get_index(addr);
  unsigned tag = get_tag(addr);

  for (unsigned i = 0; i < assoc; i++) {
    if (entries[i][index].get_ref() == 0) {
      entries[i][index].set_valid(true);

      int target_ref = entries[i][index].get_ref();
      for (unsigned k = 0; k < assoc; k++) {
        int this_ref = entries[k][index].get_ref();
        if (this_ref > target_ref) {
          entries[k][index].set_ref(this_ref - 1);
        }
      }
      entries[i][index].set_ref(assoc - 1);
      entries[i][index].set_tag(tag);
      break;
    }
  }
}

string classify_miss(bool first_access, bool would_hit_fully_assoc) {
  if (first_access) {
    return "COMPULSORY";
  }

  if (would_hit_fully_assoc) {
    return "CONFLICT";
  } else {
    return "CAPACITY";
  }
}

int main(int argc, char* argv[]) {
  if (argc != 4 && argc != 5 && argc != 7) {
    cout << "Usage: " << endl;
    cout << "   ./cache_sim_extra num_entries associativity filename [block_size] [L2_entries] [L2_assoc]" << endl;
    return 1;
  }

  unsigned entries = 0;
  unsigned assoc = 0;
  if (!parse_positive_unsigned(argv[1], entries) || !parse_positive_unsigned(argv[2], assoc)) {
    cerr << "num_entries and associativity must be positive integers." << endl;
    return 1;
  }

  if (!is_valid_cache_shape(entries, assoc)) {
    cerr << "num_entries must be a power of two, and associativity must evenly divide num_entries." << endl;
    return 1;
  }

  string input_filename = argv[3];

  unsigned block_size = 1;
  if (argc == 5 || argc == 7) {
    if (!parse_positive_unsigned(argv[4], block_size) || !is_power_of_two(block_size)) {
      cerr << "block_size must be a positive power of two." << endl;
      return 1;
    }
  }

  bool use_l2 = false;
  unsigned l2_entries = 0;
  unsigned l2_assoc = 0;
  if (argc == 7) {
    use_l2 = true;
    if (!parse_positive_unsigned(argv[5], l2_entries) || !parse_positive_unsigned(argv[6], l2_assoc)) {
      cerr << "L2_entries and L2_assoc must be positive integers." << endl;
      return 1;
    }

    if (!is_valid_cache_shape(l2_entries, l2_assoc)) {
      cerr << "L2_entries must be a power of two, and L2_assoc must evenly divide L2_entries." << endl;
      return 1;
    }
  }

  Cache l1_cache(entries, assoc, block_size);
  Cache* l2_cache = NULL;
  if (use_l2) {
    l2_cache = new Cache(l2_entries, l2_assoc, block_size);
  }

  Cache fully_assoc_cache(entries, entries, block_size);
  set<unsigned long> accessed_blocks;

  ifstream input;
  input.open(input_filename.c_str());

  if (!input.is_open()) {
    cerr << "Could not open input file " << input_filename << ". Exiting ..." << endl;
    return 1;
  }

  ofstream output;
  output.open("cache_sim_output");

  unsigned long addr;
  while (input >> addr) {
    unsigned long block_addr = l1_cache.get_block_addr(addr);
    bool first_access = accessed_blocks.insert(block_addr).second;

    // The fully associative shadow cache must observe every reference so its
    // LRU state matches the real access stream. Probe it with the original
    // address because Cache performs block-address conversion internally.
    bool fully_assoc_hit = fully_assoc_cache.hit(addr);
    if (!fully_assoc_hit) {
      fully_assoc_cache.update(addr);
    }

    bool l1_hit = l1_cache.hit(addr);

    if (l1_hit) {
      output << addr << " : HIT";
      if (use_l2) {
        output << " (L1)";
      }
      output << endl;
    } else {
      bool l2_hit = false;
      if (use_l2 && l2_cache != NULL) {
        l2_hit = l2_cache->hit(addr);
        if (l2_hit) {
          output << addr << " : HIT (L2)" << endl;
          l1_cache.update(addr);
        }
      }

      if (!l1_hit && !l2_hit) {
        output << addr << " : MISS";

        string miss_type = classify_miss(first_access, fully_assoc_hit);
        output << " (" << miss_type << ")";

        output << endl;

        l1_cache.update(addr);
        if (use_l2 && l2_cache != NULL) {
          l2_cache->update(addr);
        }
      }
    }
  }

  input.close();
  output.close();

  if (l2_cache != NULL) {
    delete l2_cache;
  }

  return 0;
}
