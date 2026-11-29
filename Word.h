// Haneen
#ifndef WORD_H
#define WORD_H

#include <string>
#include <iostream>

// Word: one word in the dictionary, its spelling + how common it is.
// we overloaded == and > so sorting is easier (autocomplete + saving), and <<
// so we can just cout a word
class Word
{
public:
    std::string spelling;
    int frequency;

    Word();
    Word(std::string s, int f);

    bool operator==(const Word& other) const; // same spelling = same word
    bool operator>(const Word& other) const;  // "more common than"
};

std::ostream& operator<<(std::ostream& out, const Word& w);

#endif
