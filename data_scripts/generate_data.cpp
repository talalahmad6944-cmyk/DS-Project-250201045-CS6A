#include <iostream>
#include <fstream>
#include <string>
#include <random>
#include <filesystem>
#include "../src/BallRecord.h"

using namespace std;

// Realistic weighted run distribution for T20 cricket (PSL):
// 0 (~36%), 1 (~35%), 2 (~10%), 3 (~1%), 4 (~12%), 6 (~6%)
int generateRuns(mt19937& rng) {
    uniform_int_distribution<int> dist(1, 100);
    int p = dist(rng);
    if (p <= 36) return 0;
    if (p <= 71) return 1;
    if (p <= 81) return 2;
    if (p <= 82) return 3;
    if (p <= 94) return 4;
    return 6;
}

// ~5% chance of a wicket on any delivery
bool generateWicket(mt19937& rng) {
    uniform_int_distribution<int> dist(1, 100);
    return dist(rng) <= 5;
}

// Generates `numRecords` synthetic PSL ball-by-ball records with UNIQUE,
// RANDOM-ORDER ballIDs (100001 .. 100000 + numRecords) and writes them to CSV.
bool generateDataset(int numRecords, const string& outputPath, unsigned int seed = 42) {
    if (numRecords <= 0) {
        cout << "Error: Number of records must be positive.\n";
        return false;
    }

    // Ensure parent directory exists
    filesystem::path p(outputPath);
    if (p.has_parent_path()) {
        filesystem::create_directories(p.parent_path());
    }

    ofstream outFile(outputPath);
    if (!outFile.is_open()) {
        cout << "Error: Could not open output file: " << outputPath << "\n";
        return false;
    }

    mt19937 rng(seed);

    // Step 1: Create sequential unique IDs and apply Fisher-Yates shuffle
    // Random order prevents plain BST from degenerating into a linked list.
    int* ballIDs = new int[numRecords];
    for (int i = 0; i < numRecords; i++) {
        ballIDs[i] = 100001 + i;
    }
    for (int i = numRecords - 1; i > 0; i--) {
        uniform_int_distribution<int> swapDist(0, i);
        int j = swapDist(rng);
        int temp = ballIDs[i];
        ballIDs[i] = ballIDs[j];
        ballIDs[j] = temp;
    }

    // PSL Teams, Batsmen & Bowlers (no commas in strings for clean CSV)
    const int TEAM_COUNT = 6;
    const string teams[TEAM_COUNT] = {
        "Lahore Qalandars",
        "Karachi Kings",
        "Islamabad United",
        "Peshawar Zalmi",
        "Quetta Gladiators",
        "Multan Sultans"
    };

    const int BATSMAN_COUNT = 12;
    const string batsmen[BATSMAN_COUNT] = {
        "Babar Azam", "Mohammad Rizwan", "Fakhar Zaman", "Shadab Khan",
        "Shaheen Afridi", "Iftikhar Ahmed", "Saim Ayub", "Abdullah Shafique",
        "Shan Masood", "Sarfaraz Ahmed", "Azam Khan", "Imad Wasim"
    };

    const int BOWLER_COUNT = 12;
    const string bowlers[BOWLER_COUNT] = {
        "Shaheen Afridi", "Haris Rauf", "Naseem Shah", "Hasan Ali",
        "Shadab Khan", "Mohammad Amir", "Ihsanullah", "Abbas Afridi",
        "Abrar Ahmed", "Zaman Khan", "Usama Mir", "Imad Wasim"
    };

    uniform_int_distribution<int> teamDist(0, TEAM_COUNT - 1);
    uniform_int_distribution<int> batDist(0, BATSMAN_COUNT - 1);
    uniform_int_distribution<int> bowlDist(0, BOWLER_COUNT - 1);
    uniform_int_distribution<int> seasonDist(2016, 2025);

    // Write CSV header
    outFile << getCSVHeader() << "\n";

    int currentMatch = 0;
    int season = 2016;
    int teamA = 0, teamB = 1;

    long long totalRuns = 0;
    long long totalWickets = 0;

    for (int i = 0; i < numRecords; i++) {
        int matchID = (i / 240) + 1;
        int ballInMatch = i % 240;     // 0..119 = 1st innings, 120..239 = 2nd innings
        int ballInInnings = ballInMatch % 120;

        // Start a new match every 240 balls
        if (matchID != currentMatch) {
            currentMatch = matchID;
            season = seasonDist(rng);
            teamA = teamDist(rng);
            teamB = teamDist(rng);
            while (teamB == teamA) {
                teamB = teamDist(rng);
            }
        }

        string battingTeam  = (ballInMatch < 120) ? teams[teamA] : teams[teamB];
        string bowlingTeam  = (ballInMatch < 120) ? teams[teamB] : teams[teamA];
        int over            = (ballInInnings / 6) + 1;   // 1..20
        int ballNumber      = (ballInInnings % 6) + 1;   // 1..6
        string batsman      = batsmen[batDist(rng)];
        string bowler       = bowlers[bowlDist(rng)];
        bool wicket         = generateWicket(rng);
        int runs            = wicket ? 0 : generateRuns(rng);

        totalRuns += runs;
        if (wicket) totalWickets++;

        BallRecord rec(
            ballIDs[i], season, matchID,
            battingTeam, bowlingTeam,
            over, ballNumber,
            batsman, bowler,
            runs, wicket
        );

        outFile << toCSV(rec) << "\n";
    }

    delete[] ballIDs;
    outFile.close();

    double sizeMB = static_cast<double>(filesystem::file_size(outputPath)) / (1024.0 * 1024.0);

    cout << "Dataset generated successfully!\n"
         << "  File          : " << outputPath << "\n"
         << "  Records       : " << numRecords << "\n"
         << "  Unique IDs    : 100001 .. " << (100000 + numRecords) << " (shuffled)\n"
         << "  Total Runs    : " << totalRuns << "\n"
         << "  Total Wickets : " << totalWickets << "\n"
         << "  File Size     : " << fixed << setprecision(2) << sizeMB << " MB\n";

    return true;
}

int main(int argc, char* argv[]) {
    int numRecords = 100000;
    string outputPath = "data/psl_balls_100k.csv";

    if (argc >= 2) {
        try {
            numRecords = stoi(argv[1]);
        } catch (...) {
            cout << "Usage: generate_data.exe [numRecords] [outputPath]\n";
            return 1;
        }
    }
    if (argc >= 3) {
        outputPath = argv[2];
    }

    cout << "Generating PSL ball-by-ball synthetic archive...\n";
    if (!generateDataset(numRecords, outputPath)) {
        return 1;
    }

    return 0;
}
