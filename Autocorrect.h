#ifndef AUTOCORRECT_H
#define AUTOCORRECT_H

#include <string>
#include <vector>
#include "HashTable.h"
#include "SpellingRule.h"

// a suggestion + its score (lower = better)
struct Suggestion
{
    Word word;
    double score;
};

// Autocorrect: the main class, main.cpp just calls its functions.
// it has the dictionary (HashTable) and the 5 spelling rules.
// it loads/saves the file, checks sentences, finds variants, suggests words,
// autocompletes and adds/deletes/renames words.
// (shared class: each function in the .cpp says who wrote it)
class Autocorrect
{
public:
    Autocorrect();
    ~Autocorrect();

    // no copying, otherwise the rules would get deleted twice
    Autocorrect(const Autocorrect& other) = delete;
    Autocorrect& operator=(const Autocorrect& other) = delete;

    bool loadFromFile(const std::string& path);
    bool saveToFile();
    std::string getFilePath() const;

    void checkSentence(const std::string& line);
    bool checkFile(const std::string& path);

    std::vector<Suggestion> suggest(const std::string& word) const;
    std::vector<Word> autocomplete(const std::string& prefix) const;

    bool addWord(const std::string& word, int frequency);
    bool deleteWord(const std::string& word);
    bool changeSpelling(const std::string& oldWord, const std::string& newWord);

    void printStats() const;
    void printRules() const;

    std::string normalize(const std::string& word) const;
    static std::string cleanWord(const std::string& raw);
    static bool isValidWord(const std::string& word);

private:
    HashTable dictionary;
    std::vector<SpellingRule*> rules;
    std::string filePath;

    void checkWord(const std::string& word);
    std::string findVariant(const std::string& word) const;
    int editDistance(const std::string& a, const std::string& b) const;
    int maxFrequency() const;
};

#endif
