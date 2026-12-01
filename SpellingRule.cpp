// Teya - F3
#include "SpellingRule.h"
using namespace std;

// replaces every "from" with "to"
static string replaceAll(string text, const string& from, const string& to)
{
    int pos = text.find(from);
    while (pos != (int)string::npos)
    {
        text.replace(pos, from.size(), to);
        pos = text.find(from, pos + to.size());
    }
    return text;
}

static bool isVowel(char c)
{
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

// Kind 1
// kh and gh go first, before 7 -> h
string NumberLetterRule::apply(const string& word) const
{
    string w = replaceAll(word, "kh", "5");
    w = replaceAll(w, "gh", "8");
    w = replaceAll(w, "7", "h");
    return w;
}

string NumberLetterRule::getName() const
{
    return "Number vs letters for the same sound (kh=5, gh=8, h=7)";
}

string NumberLetterRule::getExample() const
{
    return "5alas / khalas,  8ali / ghali,  7abibi / habibi";
}

// Kind 2
// in egyptian the q is said like a hamza, so q, 2 and ' are the same sound.
// lots of people write 3 and 2 as just "a" or skip them, so we make all of
// them 'a' and the vowel rules after this deal with it
string AinHamzaRule::apply(const string& word) const
{
    string w = word;
    for (int i = 0; i < (int)w.size(); i++)
    {
        if (w[i] == 'q' || w[i] == '\'' || w[i] == '2' || w[i] == '3')
            w[i] = 'a';
    }
    return w;
}

string AinHamzaRule::getName() const
{
    return "Ain / hamza written as 3, 2, q, ' or a plain vowel";
}

string AinHamzaRule::getExample() const
{
    return "3ayez / aayez,  a2ablak / aablak / a'ablak,  2ahwa / ahwa / qahwa";
}

// Kind 3
string RepeatedLetterRule::apply(const string& word) const
{
    string w = "";
    for (int i = 0; i < (int)word.size(); i++)
    {
        if (i == 0 || word[i] != word[i - 1])
            w += word[i];
    }
    return w;
}

string RepeatedLetterRule::getName() const
{
    return "Stretched or doubled letters";
}

string RepeatedLetterRule::getExample() const
{
    return "tamaaam / tamam,  ya3niii / ya3ni,  ezzayak / ezayak,  kollo / kolo";
}

// Kind 4
// this runs after RepeatedLetterRule so "awee" is already "awe" here
string VowelSoundRule::apply(const string& word) const
{
    string w = replaceAll(word, "u", "o");
    if (w.size() > 1)
    {
        char last = w[w.size() - 1];
        if (last == 'y' || last == 'e')
            w[w.size() - 1] = 'i';
    }
    return w;
}

string VowelSoundRule::getName() const
{
    return "Same vowel sound with different letters (u/o, final y/e/i)";
}

string VowelSoundRule::getExample() const
{
    return "ento / entu,  awy / awi / awee,  enty / enti,  bukra / bokra";
}

// Kind 5
// short vowels aren't real letters in arabic so everyone writes them
// differently (or not at all). we keep the consonants + first and last
// letter, because the last letter can change the meaning (enta/ento,
// 3ayez/3ayza)
string InnerVowelRule::apply(const string& word) const
{
    if (word.size() <= 2)
        return word;

    string w = "";
    w += word[0];
    for (int i = 1; i < (int)word.size() - 1; i++)
    {
        if (!isVowel(word[i]))
            w += word[i];
    }
    w += word[word.size() - 1];
    return w;
}

string InnerVowelRule::getName() const
{
    return "Short vowels inside the word changed or dropped";
}

string InnerVowelRule::getExample() const
{
    return "3ayez / 3ayz,  mesh / msh / mish,  keda / kda,  kwayes / kwyes";
}
