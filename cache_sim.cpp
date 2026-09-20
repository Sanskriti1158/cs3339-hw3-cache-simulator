#include <iostream>
#include <fstream>
#include <cstdlib>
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
  Cache(unsigned _num_entries, unsigned _assoc);
  ~Cache();

  int get_index(unsigned long addr);
  unsigned get_tag(unsigned long addr);

  bool hit(unsigned long addr);
  void update(unsigned long addr);

private:
  unsigned assoc;
  unsigned num_entries;
  unsigned num_sets;
  Entry **entries;
};

Cache::Cache(unsigned _num_entries, unsigned _assoc) {
  num_entries = _num_entries;
  assoc = _assoc;
  num_sets = num_entries / assoc;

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

int Cache::get_index(unsigned long addr) {
  return addr % num_sets;
}

unsigned Cache::get_tag(unsigned long addr) {
  return addr / num_sets;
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

int main(int argc, char* argv[]) {
  if (argc != 4) {
    cout << "Usage: " << endl;
    cout << "   ./cache_sim num_entries associativity filename" << endl;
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

  Cache cache(entries, assoc);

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
    bool is_hit = cache.hit(addr);
    output << addr << " : ";
    if (is_hit) {
      output << "HIT" << endl;
    } else {
      output << "MISS" << endl;
      cache.update(addr);
    }
  }

  input.close();
  output.close();

  return 0;
}
