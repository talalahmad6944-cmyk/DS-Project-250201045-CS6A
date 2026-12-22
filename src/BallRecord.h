#ifndef BALL_RECORD_H
#define BALL_RECORD_H

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>

using namespace std;

// Represents a single delivery (ball-by-ball record) from a PSL archive.
struct BallRecord {
    int ballID;          // Unique random primary key (used for search/insert/update/delete)
    int season;          // e.g., 2016 - 2025
    int matchID;         // Match identifier within the archive
    string battingTeam;
    string bowlingTeam;
    int over;            // 1 - 20
    int ballNumber;      // 1 - 6
    string batsman;
    string bowler;
    int runs;            // Typically 0, 1, 2, 3, 4, 6
    bool wicket;         // true (1) if wicket fell on this ball, else false (0)

    // Default constructor
    BallRecord()
        : ballID(0), season(0), matchID(0),
          battingTeam(""), bowlingTeam(""),
          over(0), ballNumber(0),
          batsman(""), bowler(""),
          runs(0), wicket(false) {}

    // Parameterized constructor
    BallRecord(int id, int yr, int mId,
               const string& batTeam, const string& bowlTeam,
               int ov, int bNum,
               const string& bat, const string& bowl,
               int r, bool wkt)
        : ballID(id), season(yr), matchID(mId),
          battingTeam(batTeam), bowlingTeam(bowlTeam),
          over(ov), ballNumber(bNum),
          batsman(bat), bowler(bowl),
          runs(r), wicket(wkt) {}
};

// Returns the CSV header matching the 11-field schema.
inline string getCSVHeader() {
    return "ballID,season,matchID,battingTeam,bowlingTeam,over,ballNumber,batsman,bowler,runs,wicket";
}

// Converts a BallRecord into a single comma-separated line.
inline string toCSV(const BallRecord& r) {
    stringstream ss;
    ss << r.ballID << ","
       << r.season << ","
       << r.matchID << ","
       << r.battingTeam << ","
       << r.bowlingTeam << ","
       << r.over << ","
       << r.ballNumber << ","
       << r.batsman << ","
       << r.bowler << ","
       << r.runs << ","
       << (r.wicket ? 1 : 0);
    return ss.str();
}

// Parses a single CSV line into `out`.
// Returns true on success, false if the line is empty or malformed.
inline bool parseCSVLine(const string& rawLine, BallRecord& out) {
    string line = rawLine;

    // Remove trailing '\r' if file uses Windows CRLF line endings
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    if (line.empty()) {
        return false;
    }

    stringstream ss(line);
    string field;
    string fields[11];
    int idx = 0;

    while (getline(ss, field, ',')) {
        if (idx >= 11) {
            return false; // Too many columns
        }
        fields[idx++] = field;
    }

    if (idx != 11) {
        return false; // Too few columns
    }

    try {
        out.ballID      = stoi(fields[0]);
        out.season      = stoi(fields[1]);
        out.matchID     = stoi(fields[2]);
        out.battingTeam = fields[3];
        out.bowlingTeam = fields[4];
        out.over        = stoi(fields[5]);
        out.ballNumber  = stoi(fields[6]);
        out.batsman     = fields[7];
        out.bowler      = fields[8];
        out.runs        = stoi(fields[9]);
        out.wicket      = (stoi(fields[10]) != 0);
    } catch (...) {
        return false; // Invalid numeric field (e.g., header row or corrupted line)
    }

    return true;
}

// Displays one BallRecord neatly in the CLI.
inline void printBallRecord(const BallRecord& r) {
    cout << "----------------------------------------\n"
         << "  Ball ID     : " << r.ballID << "\n"
         << "  Season      : " << r.season << "  |  Match ID: " << r.matchID << "\n"
         << "  Matchup     : " << r.battingTeam << " vs " << r.bowlingTeam << "\n"
         << "  Over.Ball   : " << r.over << "." << r.ballNumber << "\n"
         << "  Batsman     : " << r.batsman << "\n"
         << "  Bowler      : " << r.bowler << "\n"
         << "  Result      : " << r.runs << " run(s)"
         << (r.wicket ? "  [WICKET!]" : "") << "\n"
         << "----------------------------------------\n";
}

// Compact single-line print (useful for range queries / lists).
inline void printBallRecordShort(const BallRecord& r) {
    cout << "ID=" << setw(7) << r.ballID
         << " | S" << r.season
         << " M" << setw(4) << r.matchID
         << " | " << r.over << "." << r.ballNumber
         << " | " << r.batsman << " vs " << r.bowler
         << " | Runs=" << r.runs
         << (r.wicket ? " [W]" : "") << "\n";
}

#endif // BALL_RECORD_H
