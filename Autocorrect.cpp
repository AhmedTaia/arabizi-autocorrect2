#include "Autocorrect.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace std;

const int MAX_SUGGESTIONS = 3;
const int MAX_COMPLETIONS = 5;
const int MAX_WORD_LENGTH = 30;
// how much frequency helps a suggestion, see suggest()
const double FREQUENCY_WEIGHT = 1.5;

// Haneen: selection sort, most common first (uses Word's operator>)
static void sortByFrequency(vector<Word>& words)
{
    for (int i = 0; i < (int)words.size(); i++)
    {
        int best = i;
        for (int j = i + 1; j < (int)words.size(); j++)
        {
            if (words[j] > words[best])
                best = j;
        }
        Word temp = words[i];
        words[i] = words[best];
        words[best] = temp;
    }
}

static bool hasLetter(const string& s)
{
    for (int i = 0; i < (int)s.size(); i++)
    {
        if (s[i] >= 'a' && s[i] <= 'z')
            return true;
    }
    return false;
}

Autocorrect::Autocorrect()
{
    filePath = "dictionary.txt";
    // Teya: order matters here, e.g. kh -> 5 has to happen before 7 -> h,
    // and double letters have to be merged before we check the last letter
    rules.push_back(new NumberLetterRule());
    rules.push_back(new AinHamzaRule());
    rules.push_back(new RepeatedLetterRule());
    rules.push_back(new VowelSoundRule());
    rules.push_back(new InnerVowelRule());
}

Autocorrect::~Autocorrect()
{
    for (int i = 0; i < (int)rules.size(); i++)
        delete rules[i];
}

// ===== Teya: loading and saving (F1, F7) =====

// each line is "word frequency", empty lines and # lines are skipped
bool Autocorrect::loadFromFile(const string& path)
{
    ifstream in(path);
    if (!in.is_open())
        return false;

    filePath = path;
    string line;
    int lineNumber = 0;
    int badLines = 0;
    while (getline(in, line))
    {
        lineNumber++;
        if (line.empty() || line[0] == '#')
            continue;

        stringstream ss(line);
        string w;
        int f;
        if (!(ss >> w >> f) || f < 1)
        {
            badLines++;
            continue;
        }
        w = cleanWord(w);
        if (!isValidWord(w) || !dictionary.insert(Word(w, f)))
            badLines++; // bad word or duplicate
    }
    in.close();

    cout << "Loaded " << dictionary.getCount() << " words from " << path << endl;
    if (badLines > 0)
        cout << "(skipped " << badLines << " bad or duplicate lines)" << endl;
    return true;
}

bool Autocorrect::saveToFile()
{
    ofstream out(filePath);
    if (!out.is_open())
        return false;

    vector<Word> all = dictionary.getAllWords();
    sortByFrequency(all);

    out << "# Arabizi dictionary: spelling frequency" << endl;
    out << "# frequency = estimated uses per 10,000 words of Egyptian chat" << endl;
    out << "# (plus +1 every time the word shows up in a checked sentence)" << endl;
    for (int i = 0; i < (int)all.size(); i++)
        out << all[i].spelling << " " << all[i].frequency << endl;
    out.close();
    return true;
}

string Autocorrect::getFilePath() const
{
    return filePath;
}

// ===== Ahmed: helpers =====

// lowercase + remove punctuation so "Mesh!" = "mesh".
// we keep ' because some people use it for the hamza (a'ablak)
string Autocorrect::cleanWord(const string& raw)
{
    string w = "";
    for (int i = 0; i < (int)raw.size(); i++)
    {
        char c = raw[i];
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '\'')
            w += c;
    }
    // ' at the start or end is just a quote
    while (!w.empty() && w[0] == '\'')
        w.erase(0, 1);
    while (!w.empty() && w[w.size() - 1] == '\'')
        w.erase(w.size() - 1, 1);
    return w;
}

bool Autocorrect::isValidWord(const string& word)
{
    if (word.empty() || (int)word.size() > MAX_WORD_LENGTH)
        return false;
    return hasLetter(word);
}

// Teya: runs all the rules on the word one by one.
// rules[i]->apply() calls the right apply() for each rule (polymorphism).
// if 2 spellings give the same result here, they're the same word
string Autocorrect::normalize(const string& word) const
{
    string result = word;
    for (int i = 0; i < (int)rules.size(); i++)
        result = rules[i]->apply(result);
    return result;
}

// edit distance (levenshtein): least number of letters to add, delete or
// change to get from a to b
int Autocorrect::editDistance(const string& a, const string& b) const
{
    int n = a.size();
    int m = b.size();
    vector<vector<int>> d(n + 1, vector<int>(m + 1));
    for (int i = 0; i <= n; i++)
        d[i][0] = i;
    for (int j = 0; j <= m; j++)
        d[0][j] = j;

    for (int i = 1; i <= n; i++)
    {
        for (int j = 1; j <= m; j++)
        {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int best = d[i - 1][j] + 1;                  // delete
            if (d[i][j - 1] + 1 < best)
                best = d[i][j - 1] + 1;                  // insert
            if (d[i - 1][j - 1] + cost < best)
                best = d[i - 1][j - 1] + cost;           // replace
            d[i][j] = best;
        }
    }
    return d[n][m];
}

int Autocorrect::maxFrequency() const
{
    vector<Word> all = dictionary.getAllWords();
    int maxF = 1;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (all[i].frequency > maxF)
            maxF = all[i].frequency;
    }
    return maxF;
}

// ===== Teya: variants (F3) =====

// gives back the preferred spelling if the word is a variant, "" if not.
// we compare the normalized word with every normalized dictionary word.
// some different words end up the same without vowels (men/meen,
// 3amal/3amel), so we take the one closest to what was typed, and if it's a
// tie the more common one. e.g. "mn" -> men, not meen
string Autocorrect::findVariant(const string& word) const
{
    string key = normalize(word);
    vector<Word> all = dictionary.getAllWords();
    string best = "";
    int bestDist = 1000;
    int bestFreq = -1;
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (normalize(all[i].spelling) != key)
            continue;
        int d = editDistance(word, all[i].spelling);
        if (d < bestDist || (d == bestDist && all[i].frequency > bestFreq))
        {
            best = all[i].spelling;
            bestDist = d;
            bestFreq = all[i].frequency;
        }
    }
    return best;
}

// ===== Ahmed: suggestions (F5) =====

// how we rank (also explained in main.cpp):
// d = edit distance. if the normalized words are 1 letter apart we also say
// d = 1 (so a typo + a different spelling still gets found).
// only close words count: <=4 letters d<=1, 5-8 letters d<=2, else d<=3,
// if there's none we say so instead of suggesting random words.
// score = d - 1.5 * frequency / max frequency, smallest score first.
// the frequency bonus is between 0 and 1.5, so with the same d the more
// common word wins, and a very common word can beat a rare one that's 1
// letter closer, but never 2 letters closer
vector<Suggestion> Autocorrect::suggest(const string& word) const
{
    vector<Suggestion> result;
    vector<Word> all = dictionary.getAllWords();
    int maxF = maxFrequency();
    string normWord = normalize(word);

    int allowed = 3;
    if (word.size() <= 4)
        allowed = 1;
    else if (word.size() <= 8)
        allowed = 2;

    for (int i = 0; i < (int)all.size(); i++)
    {
        string normDict = normalize(all[i].spelling);
        int d = editDistance(word, all[i].spelling);
        // normalized words are short so we only use this when both have 3+
        // letters, otherwise junk like "zzzvvv" (-> "zv") matches everything
        if (normWord.size() >= 3 && normDict.size() >= 3 &&
            editDistance(normWord, normDict) == 1)
            d = 1;
        if (d == 0 || d > allowed)
            continue;

        Suggestion s;
        s.word = all[i];
        s.score = d - FREQUENCY_WEIGHT * all[i].frequency / maxF;
        result.push_back(s);
    }

    // selection sort by score
    for (int i = 0; i < (int)result.size(); i++)
    {
        int best = i;
        for (int j = i + 1; j < (int)result.size(); j++)
        {
            if (result[j].score < result[best].score)
                best = j;
        }
        Suggestion temp = result[i];
        result[i] = result[best];
        result[best] = temp;
    }

    if ((int)result.size() > MAX_SUGGESTIONS)
        result.resize(MAX_SUGGESTIONS);
    return result;
}

// ===== Ahmed: checking words and sentences (F4) =====

void Autocorrect::checkWord(const string& word)
{
    cout << "  " << left << setw(14) << word << " -> ";

    if (!hasLetter(word))
    {
        cout << "number, skipped" << endl;
        return;
    }

    Word* found = dictionary.find(word);
    if (found != nullptr)
    {
        found->frequency++; // learning (F7)
        cout << "correct" << endl;
        return;
    }

    string variant = findVariant(word);
    if (variant != "")
    {
        dictionary.find(variant)->frequency++; // learning (F7)
        cout << "variant of \"" << variant << "\"" << endl;
        return;
    }

    vector<Suggestion> s = suggest(word);
    if (s.empty())
    {
        cout << "unknown, no close word in the dictionary" << endl;
        return;
    }
    cout << "unknown, did you mean: ";
    for (int i = 0; i < (int)s.size(); i++)
    {
        if (i > 0)
            cout << ", ";
        cout << s[i].word.spelling;
    }
    cout << endl;
}

// punctuation becomes spaces first so "ok,tamam" counts as 2 words
void Autocorrect::checkSentence(const string& line)
{
    string spaced = line;
    for (int i = 0; i < (int)spaced.size(); i++)
    {
        char c = spaced[i];
        bool keep = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '\'';
        if (!keep)
            spaced[i] = ' ';
    }

    stringstream ss(spaced);
    string token;
    int words = 0;
    while (ss >> token)
    {
        string w = cleanWord(token);
        if (w.empty())
            continue;
        checkWord(w);
        words++;
    }
    if (words == 0)
        cout << "  (no words found)" << endl;
}

bool Autocorrect::checkFile(const string& path)
{
    ifstream in(path);
    if (!in.is_open())
        return false;

    string line;
    int number = 0;
    while (getline(in, line))
    {
        // skip empty lines and # comments (we explain the tests with them)
        if (line.empty() || line[0] == '#')
            continue;
        number++;
        cout << endl << "Sentence " << number << ": " << line << endl;
        checkSentence(line);
    }
    in.close();
    if (number == 0)
        cout << "The file has no sentences." << endl;
    return true;
}

// ===== Haneen: autocomplete (F6) =====

vector<Word> Autocorrect::autocomplete(const string& prefix) const
{
    vector<Word> result;
    vector<Word> all = dictionary.getAllWords();
    for (int i = 0; i < (int)all.size(); i++)
    {
        if (all[i].spelling.compare(0, prefix.size(), prefix) == 0)
            result.push_back(all[i]);
    }
    sortByFrequency(result);
    if ((int)result.size() > MAX_COMPLETIONS)
        result.resize(MAX_COMPLETIONS);
    return result;
}

// ===== Teya: add / delete / rename (F7) =====

bool Autocorrect::addWord(const string& word, int frequency)
{
    if (!isValidWord(word) || frequency < 1)
        return false;
    return dictionary.insert(Word(word, frequency));
}

bool Autocorrect::deleteWord(const string& word)
{
    return dictionary.remove(word);
}

// same frequency, just a new spelling
bool Autocorrect::changeSpelling(const string& oldWord, const string& newWord)
{
    Word* w = dictionary.find(oldWord);
    if (w == nullptr || !isValidWord(newWord) || dictionary.find(newWord) != nullptr)
        return false;

    int f = w->frequency;
    dictionary.remove(oldWord);
    dictionary.insert(Word(newWord, f));
    return true;
}

// ===== Haneen (stats) + Teya (rules list) =====

void Autocorrect::printStats() const
{
    dictionary.printStats();
}

void Autocorrect::printRules() const
{
    for (int i = 0; i < (int)rules.size(); i++)
    {
        cout << "  " << i + 1 << ". " << rules[i]->getName() << endl;
        cout << "     e.g. " << rules[i]->getExample() << endl;
    }
}
