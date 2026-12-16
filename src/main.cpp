// loading csv file and parsing it into vector of commits
#include "csv_loader.h"
#include <iostream>
using namespace std;
// function starts with main and takes 
//command line arguments argc and char** argv refers to vectorof 
//strings
int main(int argc, char** argv) {
    string path = argc > 1 ? argv[1] : "../data/commits_100k.csv";
    auto v = loadCommits(path);
    cout << "Loaded " << v.size() << " records\n";
    return 0;
}

// ? means check condition if first correct then return first
// value otherwise second value short form of if else statement