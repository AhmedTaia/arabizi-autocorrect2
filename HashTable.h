// Haneen - F2
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <vector>
#include "Word.h"

// DELETED = tombstone. a new word can go there, but find() has to keep going
// past it, the word we want might be after it
enum SlotState { EMPTY, OCCUPIED, DELETED };

struct Slot
{
    Word data;
    SlotState state;
};

// HashTable: stores all the dictionary words.
// open addressing + linear probing, so if a word's slot is taken we try the
// next one (i+1, i+2, ...). it can insert, find, remove, grow by itself when
// it gets full, and print stats.
class HashTable
{
public:
    HashTable();

    bool insert(const Word& w);              // false if the word is already there
    bool remove(const std::string& spelling); // false if not found
    Word* find(const std::string& spelling);  // nullptr if not found

    std::vector<Word> getAllWords() const;    // copy of all words (for scanning)

    int getCount() const;
    int getSize() const;
    double getLoadFactor() const;
    void printStats() const;

private:
    std::vector<Slot> table;
    int count;        // real words in the table
    int deletedCount; // tombstones
    int collisions;   // how many times an insert hit an occupied slot

    int hashFunction(const std::string& s) const;
    int probesToFind(const std::string& s) const;
    void grow();
    bool isPrime(int n) const;
    int nextPrime(int n) const;
};

#endif
