cmake_minimum_required(VERSION 3.10)
project(ArabiziAutocorrect CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(arabizi
    main.cpp
    Word.h Word.cpp
    HashTable.h HashTable.cpp
    SpellingRule.h SpellingRule.cpp
    Autocorrect.h Autocorrect.cpp
)
