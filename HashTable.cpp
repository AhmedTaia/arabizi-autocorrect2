// Haneen - F2
#include "HashTable.h"
#include <iostream>
#include <iomanip>
using namespace std;

const int START_SIZE = 101;     // prime, a bit bigger than 1/3 of our 300+ words
const double MAX_LOAD = 0.6;    // grow when (words + tombstones) / size > 0.6
const int HASH_BASE = 43;       // prime, bigger than our 37 symbol values

HashTable::HashTable()
{
    count = 0;
    deletedCount = 0;
    collisions = 0;
    table.resize(START_SIZE);
    for (int i = 0; i < START_SIZE; i++)
        table[i].state = EMPTY;
}

// hash function (polynomial, like in the lecture)
// - arabizi has letters AND numbers (3ayez, 7abibi), so letters get 1-26,
//   digits get 27-36 and anything else (') gets 37. this way a digit never
//   counts the same as a letter
// - we multiply by the base each time so the order of letters matters,
//   if we just added them "ba3d" and "bad3" would be the same
// - base and table size are both prime so the words spread out better.
//   we tried a few bases (31, 41, 43, 53, 131) on our words and 43 had one
//   of the lowest collision counts and the shortest max probe (4)
//  - We take % after every step so the number never overflows.
int HashTable::hashFunction(const string& s) const
{
    unsigned long long h = 0;
    for (int i = 0; i < (int)s.size(); i++)
    {
        char c = s[i];
        int value;
        if (c >= 'a' && c <= 'z')
            value = c - 'a' + 1;
        else if (c >= '0' && c <= '9')
            value = c - '0' + 27;
        else
            value = 37;
        h = (h * HASH_BASE + value) % table.size();
    }
    return (int)h;
}

Word* HashTable::find(const string& spelling)
{
    int i = hashFunction(spelling);
    int checked = 0;
    // only stop at EMPTY, not DELETED, otherwise deleting a word could
    // make us miss another word that's after it
    while (table[i].state != EMPTY && checked < (int)table.size())
    {
        if (table[i].state == OCCUPIED && table[i].data.spelling == spelling)
            return &table[i].data;
        i = (i + 1) % table.size();
        checked++;
    }
    return nullptr;
}

bool HashTable::insert(const Word& w)
{
    if (find(w.spelling) != nullptr)
        return false;

    // we count tombstones too since they also make the search longer
    if ((double)(count + deletedCount + 1) / table.size() > MAX_LOAD)
        grow();

    int i = hashFunction(w.spelling);
    while (table[i].state == OCCUPIED)
    {
        collisions++;
        i = (i + 1) % table.size();
    }
    // the word isn't in the table (we checked), so reusing a tombstone is fine
    if (table[i].state == DELETED)
        deletedCount--;

    table[i].data = w;
    table[i].state = OCCUPIED;
    count++;
    return true;
}

bool HashTable::remove(const string& spelling)
{
    Word* w = find(spelling);
    if (w == nullptr)
        return false;

    // mark it DELETED not EMPTY (EMPTY would break find for other words)
    int i = hashFunction(spelling);
    while (!(table[i].state == OCCUPIED && table[i].data.spelling == spelling))
        i = (i + 1) % table.size();

    table[i].state = DELETED;
    count--;
    deletedCount++;
    return true;
}

// why we grow at 0.6:
// with linear probing the words start making big clusters when the table is
// full. a failed search takes about (1 + 1/(1-L)^2) / 2 probes, so
// L = 0.5 -> 2.5, 0.6 -> 3.6, 0.8 -> 13, 0.9 -> 50. it gets bad really fast
// after 0.6-0.7, and the extra memory doesn't matter for a few hundred words.
// new size = next prime after double. re-inserting also gets rid of the
// tombstones. collisions start from 0 again so the stats match the new table
void HashTable::grow()
{
    vector<Slot> old = table;
    int newSize = nextPrime(table.size() * 2);

    table.clear();
    table.resize(newSize);
    for (int i = 0; i < newSize; i++)
        table[i].state = EMPTY;
    count = 0;
    deletedCount = 0;
    collisions = 0;

    for (vector<Slot>::iterator it = old.begin(); it != old.end(); it++)
    {
        if (it->state == OCCUPIED)
            insert(it->data);
    }
}

// number of slots we check until we find the word (1 = first try)
int HashTable::probesToFind(const string& s) const
{
    int i = hashFunction(s);
    int probes = 1;
    while (!(table[i].state == OCCUPIED && table[i].data.spelling == s))
    {
        i = (i + 1) % table.size();
        probes++;
        if (probes > (int)table.size())
            break;
    }
    return probes;
}

vector<Word> HashTable::getAllWords() const
{
    vector<Word> result;
    for (int i = 0; i < (int)table.size(); i++)
    {
        if (table[i].state == OCCUPIED)
            result.push_back(table[i].data);
    }
    return result;
}

int HashTable::getCount() const
{
    return count;
}

int HashTable::getSize() const
{
    return table.size();
}

double HashTable::getLoadFactor() const
{
    return (double)count / table.size();
}

void HashTable::printStats() const
{
    int totalProbes = 0;
    int maxProbes = 0;
    string worstWord = "";
    for (int i = 0; i < (int)table.size(); i++)
    {
        if (table[i].state == OCCUPIED)
        {
            int p = probesToFind(table[i].data.spelling);
            totalProbes += p;
            if (p > maxProbes)
            {
                maxProbes = p;
                worstWord = table[i].data.spelling;
            }
        }
    }

    cout << fixed << setprecision(3);
    cout << "  Number of words : " << count << endl;
    cout << "  Table size      : " << table.size() << endl;
    cout << "  Load factor     : " << getLoadFactor() << endl;
    cout << "  Tombstones      : " << deletedCount << endl;
    cout << "  Collisions      : " << collisions << endl;
    if (count > 0)
    {
        cout << "  Average probes  : " << (double)totalProbes / count << endl;
        cout << "  Max probes      : " << maxProbes << " (word: " << worstWord << ")" << endl;
    }
    cout.unsetf(ios::fixed);
    cout << setprecision(6);
}

bool HashTable::isPrime(int n) const
{
    if (n < 2)
        return false;
    for (int i = 2; i * i <= n; i++)
    {
        if (n % i == 0)
            return false;
    }
    return true;
}

int HashTable::nextPrime(int n) const
{
    while (!isPrime(n))
        n++;
    return n;
}
