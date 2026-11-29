// Haneen
#include "Word.h"
using namespace std;

Word::Word()
{
    spelling = "";
    frequency = 0;
}

Word::Word(string s, int f)
{
    spelling = s;
    frequency = f;
}

bool Word::operator==(const Word& other) const
{
    return spelling == other.spelling;
}

// same frequency -> alphabetical, so the order doesn't change between runs
bool Word::operator>(const Word& other) const
{
    if (frequency != other.frequency)
        return frequency > other.frequency;
    return spelling < other.spelling;
}

ostream& operator<<(ostream& out, const Word& w)
{
    out << w.spelling << " (" << w.frequency << ")";
    return out;
}
