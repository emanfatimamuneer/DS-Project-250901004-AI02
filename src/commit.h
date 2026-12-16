#pragma once // once headers already included dont include them again
#include <cstdint> // to handle different integer types e
#include <string>
// we need 3 things: chronological order,when commit was made, and 
//which commit came earlier 
// unique key = timestamp * 1000 + counter(similar ro any git like system
//that uses hashing to generate unique commit ids)
struct Commit {
    uint64_t key;          // unique key (timestamp * 1000 + counter)
    uint64_t timestamp;    // unix time (seconds)
    std::string id;        // commit id (hex string)
    std::string author;
    std::string branch;
    std::string parent_id;   // to remeber the previous commit id 
    int files_changed;
};

