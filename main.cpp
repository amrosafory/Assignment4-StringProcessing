#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <algorithm>
#include <iomanip>

using namespace std;
using namespace chrono; 

string loadedText = ""; // stores the loaded text
string algorithm = ""; // stores the algorithm we will use

// prints all the highlighted results
void printHighlighted(const string& text, const string& pattern, const vector<int>& positions) {
    if (positions.empty()) {
        cout << text << endl;
        return;
    }

    int m = (int)pattern.size();
    // mark positions that are inside a match
    vector<bool> inMatch(text.size(), false);
 
    for (int pos : positions)
        for (int k = pos; k < pos + m && k < (int)text.size(); k++)
            inMatch[k] = true;

    bool wasInMatch = false;
    for (int i = 0; i < (int)text.size(); i++) {
        if (inMatch[i] && !wasInMatch) {
            cout << "[";
            wasInMatch = true;
        }

        if (!inMatch[i] && wasInMatch) {
            cout << "]";
            wasInMatch = false;
        }

        cout << text[i];
    }
    
    if (wasInMatch)
        cout << "]";
    
    cout << endl;
}

// prints statistics
void printStatistics(int comparisons, int matches, double time, const string& pattern, const vector<int>& positions) {
    cout << endl << "========== Search Statistics ==========" << endl;
    cout << "Algorithm: " << algorithm << endl;
    cout << "Pattern: \"" << pattern << "\"" << endl;
    cout << "Comparisons: " << comparisons << endl;
    cout << "Matches: " << matches << endl;
    cout << fixed << setprecision(4);
    cout << "Time: " << time << " ms" << endl;

    if (matches > 0) {
        for (int p : positions)
            cout << "Match at index: " << p << endl;
    } else {
        cout << "No matches found." << endl;
    }
    cout << "========================================" << endl << endl;
}

// loads text from file
void loadFile() {
    string filename;
    cout << "Enter file name (e.g. input.txt): ";
    cin >> filename;

    ifstream fin(filename);
    if (!fin) {
        cout << "Error: Failed to open \"" << filename << "\"." << endl;
        return;
    }

    loadedText = "";
    string line;
    while (getline(fin, line)) {
        if (!loadedText.empty()) loadedText += " ";
        loadedText += line;
    }
    fin.close();
    cout << "Loaded " << loadedText.size() << " characters from \"" << filename << "\"." << endl;
    cout << "Text: " << loadedText << endl;
}

// stores manual text
void manualInput() {
    cin.ignore();
    cout << "Enter text: ";
    getline(cin, loadedText);
    cout << "Text stored (" << loadedText.size() << " characters)." << endl;
}

// Boyer-Moore search
void boyerMooreSearch() {
    algorithm = "Boyer-Moore";

    if (loadedText.empty()) {
        cout << "No text loaded. Please load a file or enter text first." << endl;
        return;
    }

    int numPatterns;
    cout << "How many patterns to search? ";
    cin >> numPatterns;
    cin.ignore();

    for (int p = 0; p < numPatterns; p++) {
        string pattern;
        cout << "Enter pattern " << (p + 1) << ": ";
        getline(cin, pattern);

        int comparisons = 0, matches = 0;
        double time = 0;
        vector<int> positions;

        const string& text = loadedText;
        int n = (int)text.size();
        int m = (int)pattern.size();

        if (m == 0 || m > n) {
            printHighlighted(loadedText, pattern, positions);
            printStatistics(comparisons, matches, time, pattern, positions);
            continue;
        }

        // builds bad character table
        map<char, int> bc;
        for (int i = 0; i < m; i++)
            bc[pattern[i]] = i; // last occurence of each character

        auto t0 = high_resolution_clock::now();

        int i = 0;
        while (i <= n - m) {
            int j = m - 1;

            // compare pattern from right to left
            while (j >= 0) {
                comparisons++;
                if (pattern[j] == text[i + j])
                    j--;
                else
                    break;
            }

            if (j < 0) {
                // match found
                matches++;
                positions.push_back(i);
                i++;  // increment by 1 to support overlapping matches
            } else {
                // bad character rule
                char badChar = text[i + j];
                int bcShift = (bc.count(badChar) ? bc[badChar] : -1);
                int shift = max(1, j - bcShift);
                i += shift;
            }
        }

        auto t1 = high_resolution_clock::now();
        time = duration<double, milli>(t1 - t0).count();

        printHighlighted(loadedText, pattern, positions);
        printStatistics(comparisons, matches, time, pattern, positions);
    }
}

// Rabin-Karp search
void rabinKarpSearch() {
    algorithm = "Rabin-Karp";

    if (loadedText.empty()) {
        cout << "No text loaded. Please load a file or enter text first." << endl;
        return;
    }

    int numPatterns;
    cout << "How many patterns to search? ";
    cin >> numPatterns;
    cin.ignore();

    for (int p = 0; p < numPatterns; p++) {
        string pattern;
        cout << "Enter pattern " << (p + 1) << ": ";
        getline(cin, pattern);

        int comparisons = 0, matches = 0;
        double time = 0;
        vector<int> positions;

        const string& text = loadedText;
        int n = (int)text.size();
        int m = (int)pattern.size();

        if (m == 0 || m > n) {
            printHighlighted(loadedText, pattern, positions);
            printStatistics(comparisons, matches, time, pattern, positions);
            continue;
        }

        const long long BASE = 256;
        const long long MOD = 101; // small prime

        long long patHash = 0;
        long long winHash = 0;
        long long h = 1;  // BASE^(m-1) % MOD

        // h = BASE^(m-1) % MOD
        for (int i = 0; i < m - 1; i++)
            h = (h * BASE) % MOD;

        // calculate hashes for pattern and first window
        for (int i = 0; i < m; i++) {
            patHash = (BASE * patHash + pattern[i]) % MOD;
            winHash = (BASE * winHash + text[i]) % MOD;
        }

        auto t0 = high_resolution_clock::now();

        for (int i = 0; i <= n - m; i++) {
            comparisons++;  // hash comparison counts as one comparison

            if (patHash == winHash) {
                // verify character by character (handle hash collisions)
                bool match = true;
                for (int j = 0; j < m; j++) {
                    comparisons++;
                    if (text[i + j] != pattern[j]) { match = false; break; }
                }
                if (match) {
                    matches++;
                    positions.push_back(i);
                }
            }

            // roll the hash to next window
            if (i < n - m) {
                winHash = (BASE * (winHash - text[i] * h) + text[i + m]) % MOD;
                if (winHash < 0) winHash += MOD;
            }
        }

        auto t1 = high_resolution_clock::now();
        time = duration<double, milli>(t1 - t0).count();

        printHighlighted(loadedText, pattern, positions);
        printStatistics(comparisons, matches, time, pattern, positions);
    }
}

// compares both algorithms on the same pattern
void compareAlgorithms() {
    if (loadedText.empty()) {
        cout << "No text loaded. Please load a file or enter text manually." << endl;
        return;
    }

    string pattern;
    cin.ignore();
    cout << "Enter pattern to compare: ";
    getline(cin, pattern);

    int bmComparisons = 0, bmMatches = 0;
    double bmTime = 0;
    vector<int> bmPositions;

    int rkComparisons = 0, rkMatches = 0;
    double rkTime = 0;
    vector<int> rkPositions;

    // run Boyer-Moore internally for comparison
    {
        const string& text = loadedText;
        int n = (int)text.size();
        int m = (int)pattern.size();

        if (m > 0 && m <= n) {
            // builds bad character table
            map<char, int> bc;
            for (int i = 0; i < m; i++)
                bc[pattern[i]] = i; // last occurence of each character

            auto t0 = high_resolution_clock::now();

            int i = 0;
            while (i <= n - m) {
                int j = m - 1;

                // compare pattern from right to left
                while (j >= 0) {
                    bmComparisons++;
                    if (pattern[j] == text[i + j])
                        j--;
                    else
                        break;
                }

                if (j < 0) {
                    // match found
                    bmMatches++;
                    bmPositions.push_back(i);
                    i++;  // increment by 1 to support overlapping matches
                } else {
                    // bad character rule
                    char badChar = text[i + j];
                    int bcShift = (bc.count(badChar) ? bc[badChar] : -1);
                    int shift = max(1, j - bcShift);
                    i += shift;
                }
            }

            auto t1 = high_resolution_clock::now();
            bmTime = duration<double, milli>(t1 - t0).count();
        }
    }

    // run Rabin-Karp internally for comparison
    {
        const string& text = loadedText;
        int n = (int)text.size();
        int m = (int)pattern.size();

        if (m > 0 && m <= n) {
            const long long BASE = 256;
            const long long MOD = 101; // small prime

            long long patHash = 0;
            long long winHash = 0;
            long long h = 1;  // BASE^(m-1) % MOD

            // h = BASE^(m-1) % MOD
            for (int i = 0; i < m - 1; i++)
                h = (h * BASE) % MOD;

            // calculate hashes for pattern and first window
            for (int i = 0; i < m; i++) {
                patHash = (BASE * patHash + pattern[i]) % MOD;
                winHash = (BASE * winHash + text[i]) % MOD;
            }

            auto t0 = high_resolution_clock::now();

            for (int i = 0; i <= n - m; i++) {
                rkComparisons++;  // hash comparison counts as one comparison

                if (patHash == winHash) {
                    // verify character by character (handle hash collisions)
                    bool match = true;
                    for (int j = 0; j < m; j++) {
                        rkComparisons++;
                        if (text[i + j] != pattern[j]) { match = false; break; }
                    }
                    if (match) {
                        rkMatches++;
                        rkPositions.push_back(i);
                    }
                }

                // roll the hash to next window
                if (i < n - m) {
                    winHash = (BASE * (winHash - text[i] * h) + text[i + m]) % MOD;
                    if (winHash < 0) winHash += MOD;
                }
            }

            auto t1 = high_resolution_clock::now();
            rkTime = duration<double, milli>(t1 - t0).count();
        }
    }

    cout << endl << "========== Algorithm Comparison ==========" << endl;
    cout << left << setw(18) << "Metric" << setw(16) << "Boyer-Moore" << setw(16) << "Rabin-Karp" << endl;
    cout << string(50, '-') << endl;
    cout << left << setw(18) << "Comparisons" << setw(16) << bmComparisons << setw(16) << rkComparisons << endl;
    cout << left << setw(18) << "Matches" << setw(16) << bmMatches << setw(16) << rkMatches << endl;
    cout << fixed << setprecision(4);
    cout << left << setw(18) << "Time (ms)" << setw(16) << bmTime << setw(16) << rkTime << endl;
    cout << string(50, '-') << endl;

    if (bmComparisons < rkComparisons)
        cout << "Boyer-Moore made less comparisons on this input." << endl;
    else if (bmComparisons > rkComparisons)
        cout << "Rabin-Karp made less comparisons on this input." << endl;
    else
        cout << "Both algorithms made the same number of comparisons." << endl;

    cout << "========================================" << endl << endl;
}

// menu display
void printMenu() {
    cout << endl << "========== STRING MATCHING TOOL ==========" << endl;

    if (!loadedText.empty())
        cout << "Text loaded: " << loadedText.size() << " characters" << endl;
    
    cout << "1. Load Text File" << endl;
    cout << "2. Enter Text Manually" << endl;
    cout << "3. Search Using Boyer-Moore" << endl;
    cout << "4. Search Using Rabin-Karp" << endl;
    cout << "5. Compare Algorithms" << endl;
    cout << "6. Exit" << endl;
    cout << "Select option: ";
}

int main() {
    int choice;

    do {
        printMenu();

        cin >> choice;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            choice = 0;
        }
        cout << endl;

        switch (choice) {
            case 1:
                loadFile();
                break;
            case 2:
                manualInput();
                break;
            case 3:
                boyerMooreSearch();
                break; // Boyer-Moore algorithm
            case 4:
                rabinKarpSearch();
                break; // Rabin-Karp algorithm
            case 5:
                compareAlgorithms();
                break;
            case 6:
                cout << "Exiting..." << endl;
                break;
            default:
                cout << "Invalid option. Please enter 1-6." << endl;
        }
    } while (choice != 6);

    return 0;
}