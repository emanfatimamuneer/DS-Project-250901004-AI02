#pragma once
#include "commit.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
using namespace std;

inline vector<Commit> loadCommits(const string& path) {
    vector<Commit> out;
    ifstream in(path);
    if (!in) {
        cerr <<"Cannot open " << path << "\n";
        return out;
    }

    string line;
    getline(in, line); // skip header

    while (getline(in, line)) {
        stringstream ss(line);
        string f[7];

        for (int i = 0; i < 7; i++)
            getline(ss, f[i], ',');

        Commit c;

        c.key = stoull(f[0]);
        c.timestamp = stoull(f[1]);
        c.id = f[2];
        c.author = f[3];
        c.branch = f[4];
        c.parent_id = f[5];
        c.files_changed = stoi(f[6]);

        out.push_back(c);
    }

    return out;
}
// 1. Opens the CSV file.
// 2. Skips the column headings.
// 3. Reads each row.
// 4. Separates the seven values.
// 5. Converts numerical values into integers.
// 6. Creates a Commit object.
// 7. Stores the object in a vector.
//8. Returns the complete vector.