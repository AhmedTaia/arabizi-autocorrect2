/*
CSCE 1101 - Assignment 2 - Arabizi Autocorrect
Haneen (900241192), Teya (900251753), Ahmed (9002422349)

Who did what:
  Haneen: Word, HashTable (F2), autocomplete (F6)
  Teya:   SpellingRule classes (F3), dictionary + test sentences (F1),
          load/save and add/delete/rename (F7)
  Ahmed:  checking (F4), suggestions (F5), menu (F8)

Overview: main.cpp is just the menu. Autocorrect does the work, it keeps the
words in our HashTable and uses 5 SpellingRule classes (base class + virtual
apply()) to turn different spellings of a word into the same form.

Feature map:
  F1 dictionary.txt, Autocorrect::loadFromFile()
  F2 HashTable.cpp
  F3 SpellingRule.cpp, Autocorrect::normalize() / findVariant()
  F4 Autocorrect::checkSentence() / checkWord() / checkFile()
  F5 Autocorrect::suggest()
  F6 Autocorrect::autocomplete()
  F7 Autocorrect::addWord() / deleteWord() / changeSpelling() / saveToFile()
  F8 main.cpp

Dictionary: 320 words we use in our chats (plus English ones like ok,
meeting), one spelling per word. We used AI (ChatGPT) to help make
the list and to help us generate codes and not give final answer, each of us uploads their own AI chat separately.
Frequency = our guess of how many times the word appears in 10,000 chat words (el/ana/msh are
150-400, normal words 20-150, rare ones 5-19).

Variations we handle (F3):
  1. number vs letters: 5alas/khalas, 7abibi/habibi, 8aly/ghaly
  2. 3, 2, q, ' written as a vowel: 3ayez/aayez, a2ablak/a'ablak, 2ahwa/qahwa
  3. stretched letters: tamaaam/tamam, ezzayak/ezayak
  4. u/o and y/e/i at the end: ento/entu, awy/awee, enty/enti
  5. vowels in the middle dropped or changed: 3ayez/3ayz, msh/mesh/mish
  If two words look the same after the rules (men/meen) we take the closest
  one to what was typed, then the more common one.

Suggestions (F5): score = edit distance - 1.5 * freq / maxFreq, lowest first,
top 3. Only words that are close enough count (<=4 letters: 1 change,
5-8: 2, more: 3), otherwise we say there is no close word.

Run: g++ -std=c++17 *.cpp -o arabizi   then ./arabizi
(or CMakeLists.txt in Qt Creator, it finds dictionary.txt from the build folder)

Limitations: we loop over all words for variants/suggestions (slow for a huge
dictionary), "elbeit" isn't split into el + beit, and frequencies are guesses.
*/

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "Autocorrect.h"
using namespace std;

const int MAX_FREQUENCY = 100000;

// ---- Ahmed: input helpers + menu (F8) ----

// reads one line. returns false if input ended (Ctrl+D / Ctrl+Z),
// so the program can exit instead of looping forever
bool readLine(string& line)
{
    if (!getline(cin, line))
        return false;
    return true;
}

// reads a whole number between min and max. Asks again on bad input.
// returns -1 if input ended.
int readNumber(int min, int max)
{
    string line;
    while (true)
    {
        if (!readLine(line))
            return -1;

        bool ok = !line.empty() && line.size() <= 9;
        for (int i = 0; i < (int)line.size() && ok; i++)
        {
            if (line[i] < '0' || line[i] > '9')
                ok = false;
        }
        if (ok)
        {
            int n = stoi(line); // safe: only digits, max 9 of them
            if (n >= min && n <= max)
                return n;
        }
        cout << "Please enter a number from " << min << " to " << max << ": ";
    }
}

// reads one word, cleans it (lowercase, no punctuation) and checks it.
// returns "" if the input is not a valid word.
string readWord()
{
    string line;
    if (!readLine(line))
        return "";
    if (line.find(' ') != string::npos)
    {
        cout << "Please type only one word." << endl;
        return "";
    }
    string w = Autocorrect::cleanWord(line);
    if (!Autocorrect::isValidWord(w))
    {
        cout << "Not a valid word (use letters/digits, at least one letter, max 30)." << endl;
        return "";
    }
    return w;
}

// tries the name in the current folder, then 1 and 2 folders up
// (Qt Creator / CMake run the program from a build folder)
string findFile(const string& name)
{
    string tries[3] = { name, "../" + name, "../../" + name };
    for (int i = 0; i < 3; i++)
    {
        ifstream f(tries[i]);
        if (f.is_open())
            return tries[i];
    }
    return "";
}

void printMenu()
{
    cout << endl;
    cout << "========= Arabizi Autocorrect =========" << endl;
    cout << " 1. Check a sentence" << endl;
    cout << " 2. Check all sentences in a file" << endl;
    cout << " 3. Autocomplete" << endl;
    cout << " 4. Add a word" << endl;
    cout << " 5. Delete a word" << endl;
    cout << " 6. Change the preferred spelling of a word" << endl;
    cout << " 7. Show hash table statistics" << endl;
    cout << " 8. Save dictionary" << endl;
    cout << " 9. Show the spelling variations we support" << endl;
    cout << " 0. Exit" << endl;
    cout << "Choice: ";
}

int main()
{
    Autocorrect ac;

    string dictPath = findFile("dictionary.txt");
    if (dictPath == "" || !ac.loadFromFile(dictPath))
        cout << "dictionary.txt not found. Starting with an empty dictionary." << endl;

    bool running = true;
    while (running)
    {
        printMenu();
        int choice = readNumber(0, 9);
        string line, word;

        switch (choice)
        {
        case 1: // Ahmed
            cout << "Type a sentence: ";
            if (!readLine(line))
                running = false;
            else
                ac.checkSentence(line);
            break;

        case 2: // Ahmed
        {
            cout << "File name (Enter = test_sentences.txt): ";
            if (!readLine(line))
            {
                running = false;
                break;
            }
            if (line.empty())
                line = "test_sentences.txt";
            string path = findFile(line);
            if (path == "" || !ac.checkFile(path))
                cout << "Could not open \"" << line << "\"." << endl;
            break;
        }

        case 3: // Haneen
        {
            cout << "Type the beginning of a word (2+ letters): ";
            if (!readLine(line))
            {
                running = false;
                break;
            }
            string prefix = Autocorrect::cleanWord(line);
            if (prefix.size() < 2)
            {
                cout << "Please type at least 2 characters." << endl;
                break;
            }
            vector<Word> results = ac.autocomplete(prefix);
            if (results.empty())
                cout << "No word starts with \"" << prefix << "\"." << endl;
            for (int i = 0; i < (int)results.size(); i++)
                cout << "  " << i + 1 << ". " << results[i] << endl;
            break;
        }

        case 4: // Teya
        {
            cout << "New word: ";
            word = readWord();
            if (word == "")
                break;
            cout << "Frequency (1-" << MAX_FREQUENCY << ", e.g. 20 for a common word): ";
            int f = readNumber(1, MAX_FREQUENCY);
            if (f == -1)
            {
                running = false;
                break;
            }
            if (ac.addWord(word, f))
                cout << "Added \"" << word << "\"." << endl;
            else
                cout << "\"" << word << "\" is already in the dictionary." << endl;
            break;
        }

        case 5: // Teya
            cout << "Word to delete: ";
            word = readWord();
            if (word == "")
                break;
            if (ac.deleteWord(word))
                cout << "Deleted \"" << word << "\"." << endl;
            else
                cout << "\"" << word << "\" is not in the dictionary." << endl;
            break;

        case 6: // Teya
        {
            cout << "Current spelling: ";
            string oldWord = readWord();
            if (oldWord == "")
                break;
            cout << "New preferred spelling: ";
            string newWord = readWord();
            if (newWord == "")
                break;
            if (ac.changeSpelling(oldWord, newWord))
                cout << "Changed \"" << oldWord << "\" to \"" << newWord << "\"." << endl;
            else
                cout << "Could not change it (old word missing, or new word already exists)." << endl;
            break;
        }

        case 7: // Haneen
            ac.printStats();
            break;

        case 8: // Teya
            if (ac.saveToFile())
                cout << "Saved to " << ac.getFilePath() << endl;
            else
                cout << "Could not save the file." << endl;
            break;

        case 9: // Teya
            ac.printRules();
            break;

        case 0:
            cout << "Save before exit? (y/n): ";
            if (readLine(line) && (line == "y" || line == "Y"))
            {
                if (ac.saveToFile())
                    cout << "Saved to " << ac.getFilePath() << endl;
            }
            running = false;
            break;

        default: // -1 = input ended
            running = false;
            break;
        }
    }

    cout << "Bye!" << endl;
    return 0;
}
