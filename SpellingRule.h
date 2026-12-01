// Teya - F3
#ifndef SPELLINGRULE_H
#define SPELLINGRULE_H

#include <string>

// SpellingRule: one kind of spelling variation people use in arabizi.
// abstract base class, each rule changes the word in its own way in apply()
// so that different spellings of the same word end up the same.
// Autocorrect has a vector<SpellingRule*> and calls apply() on all of them
// (polymorphism)
class SpellingRule
{
public:
    virtual ~SpellingRule() {}
    virtual std::string apply(const std::string& word) const = 0;
    virtual std::string getName() const = 0;
    virtual std::string getExample() const = 0;
};

// Kind 1: a number OR letters for the same Arabic sound.
// kh -> 5, gh -> 8, 7 -> h   (5alas = khalas, 8ali = ghali, 7abibi = habibi)
class NumberLetterRule : public SpellingRule
{
public:
    std::string apply(const std::string& word) const;
    std::string getName() const;
    std::string getExample() const;
};

// Kind 2: ain (3) and hamza (2 / ' / q) written as a plain vowel or skipped.
// q, ' -> 2, then 3 and 2 -> a   (3ayez = aayez, a2ablak = aablak = a'ablak)
class AinHamzaRule : public SpellingRule
{
public:
    std::string apply(const std::string& word) const;
    std::string getName() const;
    std::string getExample() const;
};

// Kind 3: stretched / doubled letters.
// any run of the same letter -> one letter   (tamaaam = tamam, awiii = awi)
class RepeatedLetterRule : public SpellingRule
{
public:
    std::string apply(const std::string& word) const;
    std::string getName() const;
    std::string getExample() const;
};

// Kind 4: different letters for the same vowel sound, mostly at the end.
// u -> o everywhere, final y / e -> i   (ento = entu, awy = awi = awee)
class VowelSoundRule : public SpellingRule
{
public:
    std::string apply(const std::string& word) const;
    std::string getName() const;
    std::string getExample() const;
};

// Kind 5: short vowels in the middle are written, changed or dropped.
// remove a/e/i/o/u except the first and last letter (3ayz = 3ayez, msh = mesh)
class InnerVowelRule : public SpellingRule
{
public:
    std::string apply(const std::string& word) const;
    std::string getName() const;
    std::string getExample() const;
};

#endif
