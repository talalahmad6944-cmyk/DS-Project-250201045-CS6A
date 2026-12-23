#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>

using namespace std;

struct Row {
    int N;
    string name;
    double loadMs, mixedMs, rangeMs, seasonMs, memMB;
    long long coll;
    int height;
    double lf;
};

struct ColRow {
    int tableSize, records, maxChain, emptyBuckets;
    double lf, memMB;
    long long coll;
};

vector<Row> readBenchCSV(const string& path) {
    vector<Row> rows;
    ifstream f(path);
    string line;
    getline(f, line); // header
    while (getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        stringstream ss(line);
        string tok;
        vector<string> cols;
        while (getline(ss, tok, ',')) cols.push_back(tok);
        if (cols.size() < 10) continue;
        Row r;
        r.N = stoi(cols[0]);
        r.name = cols[1];
        r.loadMs = stod(cols[2]);
        r.mixedMs = stod(cols[3]);
        r.rangeMs = stod(cols[4]);
        r.seasonMs = stod(cols[5]);
        r.memMB = stod(cols[6]);
        r.coll = stoll(cols[7]);
        r.height = stoi(cols[8]);
        r.lf = stod(cols[9]);
        rows.push_back(r);
    }
    return rows;
}

vector<ColRow> readColCSV(const string& path) {
    vector<ColRow> rows;
    ifstream f(path);
    string line;
    getline(f, line); // header
    while (getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        stringstream ss(line);
        string tok;
        vector<string> cols;
        while (getline(ss, tok, ',')) cols.push_back(tok);
        if (cols.size() < 7) continue;
        ColRow r;
        r.tableSize = stoi(cols[0]);
        r.records = stoi(cols[1]);
        r.lf = stod(cols[2]);
        r.coll = stoll(cols[3]);
        r.maxChain = stoi(cols[4]);
        r.emptyBuckets = stoi(cols[5]);
        r.memMB = stod(cols[6]);
        rows.push_back(r);
    }
    return rows;
}

string fmtN(int n) {
    if (n >= 1000) return to_string(n / 1000) + "k";
    return to_string(n);
}

string fmtNum(double v, int prec = 2) {
    stringstream ss;
    ss << fixed << setprecision(prec) << v;
    return ss.str();
}

// Writes one self-contained line chart SVG panel into `out` at origin (ox, oy)
void drawLinePanel(ostream& out, double ox, double oy, double w, double h,
                   const string& title, const string& yLabel,
                   const vector<int>& xs,
                   const vector<double>& yDA, const vector<double>& yBST, const vector<double>& yHT,
                   bool logY, double yMin, double yMax, const vector<double>& ticks,
                   bool showCrossover = false) {
    double padL = 56, padR = 18, padT = 34, padB = 38;
    double pw = w - padL - padR;
    double ph = h - padT - padB;

    auto mapX = [&](int idx) {
        if (xs.size() <= 1) return ox + padL;
        return ox + padL + (static_cast<double>(idx) / (xs.size() - 1)) * pw;
    };
    auto mapY = [&](double val) {
        if (logY) {
            double lv = log10(max(val, yMin));
            double lmin = log10(yMin);
            double lmax = log10(yMax);
            return oy + padT + ph - ((lv - lmin) / (lmax - lmin)) * ph;
        }
        return oy + padT + ph - ((val - yMin) / (yMax - yMin)) * ph;
    };

    out << "<rect x=\"" << ox << "\" y=\"" << oy << "\" width=\"" << w << "\" height=\"" << h
        << "\" rx=\"8\" fill=\"#ffffff\" stroke=\"#d8dee9\" stroke-width=\"1\"/>\n";
    out << "<text x=\"" << (ox + w / 2) << "\" y=\"" << (oy + 20)
        << "\" text-anchor=\"middle\" font-size=\"13\" font-weight=\"700\" fill=\"#1e293b\">"
        << title << "</text>\n";

    // Horizontal gridlines + Y tick labels
    for (double t : ticks) {
        double py = mapY(t);
        out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << py
            << "\" x2=\"" << (ox + padL + pw) << "\" y2=\"" << py
            << "\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n";
        string lbl = (t >= 1.0) ? fmtNum(t, 0) : fmtNum(t, 1);
        out << "<text x=\"" << (ox + padL - 7) << "\" y=\"" << (py + 4)
            << "\" text-anchor=\"end\" font-size=\"10\" fill=\"#475569\">" << lbl << "</text>\n";
    }

    // Axes
    out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << (oy + padT)
        << "\" x2=\"" << (ox + padL) << "\" y2=\"" << (oy + padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";
    out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << (oy + padT + ph)
        << "\" x2=\"" << (ox + padL + pw) << "\" y2=\"" << (oy + padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";

    // X tick labels
    for (size_t i = 0; i < xs.size(); i++) {
        double px = mapX(static_cast<int>(i));
        out << "<line x1=\"" << px << "\" y1=\"" << (oy + padT + ph)
            << "\" x2=\"" << px << "\" y2=\"" << (oy + padT + ph + 4)
            << "\" stroke=\"#64748b\" stroke-width=\"1\"/>\n";
        out << "<text x=\"" << px << "\" y=\"" << (oy + padT + ph + 16)
            << "\" text-anchor=\"middle\" font-size=\"10\" fill=\"#475569\">" << fmtN(xs[i]) << "</text>\n";
    }
    out << "<text x=\"" << (ox + padL + pw / 2) << "\" y=\"" << (oy + h - 8)
        << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">Dataset Size (N)</text>\n";

    // Y axis title
    double ycx = ox + 15, ycy = oy + padT + ph / 2;
    out << "<text transform=\"rotate(-90 " << ycx << " " << ycy << ")\" x=\"" << ycx << "\" y=\"" << ycy
        << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">" << yLabel << "</text>\n";

    // Optional crossover highlight band (between N=1k and N=10k)
    if (showCrossover && xs.size() >= 3) {
        double cx = (mapX(1) + mapX(2)) / 2.0;
        out << "<line x1=\"" << cx << "\" y1=\"" << (oy + padT) << "\" x2=\"" << cx << "\" y2=\"" << (oy + padT + ph)
            << "\" stroke=\"#94a3b8\" stroke-width=\"1\" stroke-dasharray=\"4,3\"/>\n";
        out << "<text x=\"" << (cx + 4) << "\" y=\"" << (oy + padT + 12)
            << "\" font-size=\"9.5\" fill=\"#475569\" font-style=\"italic\">Array/BST crossover</text>\n";
    }

    auto drawSeries = [&](const vector<double>& ys, const string& color) {
        out << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.4\" points=\"";
        for (size_t i = 0; i < ys.size(); i++) {
            out << fixed << setprecision(1) << mapX(static_cast<int>(i)) << "," << mapY(ys[i]) << " ";
        }
        out << "\"/>\n";
        for (size_t i = 0; i < ys.size(); i++) {
            double px = mapX(static_cast<int>(i));
            double py = mapY(ys[i]);
            out << "<circle cx=\"" << px << "\" cy=\"" << py << "\" r=\"3.5\" fill=\"" << color
                << "\" stroke=\"#fff\" stroke-width=\"1\"/>\n";
        }
    };

    drawSeries(yDA,  "#dc2626"); // Red = Dynamic Array (worst on ID lookup)
    drawSeries(yBST, "#2563eb"); // Blue = BST (intermediate)
    drawSeries(yHT,  "#059669"); // Green = Hash Table (best on ID lookup)

    // Compact legend at top-left inside plot
    double lx = ox + padL + 8;
    double ly = oy + padT + 10;
    if (showCrossover) { lx = ox + padL + pw - 102; ly = oy + padT + ph - 52; }
    out << "<rect x=\"" << (lx - 4) << "\" y=\"" << (ly - 8) << "\" width=\"98\" height=\"46\" rx=\"4\" fill=\"#ffffff\" fill-opacity=\"0.9\" stroke=\"#e2e8f0\"/>\n";
    const char* labels[3] = {"Dynamic Array", "BST (Plain)", "Hash Table"};
    const char* colors[3] = {"#dc2626", "#2563eb", "#059669"};
    for (int k = 0; k < 3; k++) {
        out << "<line x1=\"" << lx << "\" y1=\"" << (ly + k * 14) << "\" x2=\"" << (lx + 14) << "\" y2=\"" << (ly + k * 14)
            << "\" stroke=\"" << colors[k] << "\" stroke-width=\"2.5\"/>\n";
        out << "<text x=\"" << (lx + 19) << "\" y=\"" << (ly + k * 14 + 3.5) << "\" font-size=\"9.5\" fill=\"#1e293b\">"
            << labels[k] << "</text>\n";
    }
}

void drawBarComparisonPanel(ostream& out, double ox, double oy, double w, double h,
                            double rqDA, double rqBST, double rqHT,
                            double ssDA, double ssBST, double ssHT) {
    double padL = 56, padR = 18, padT = 34, padB = 38;
    double pw = w - padL - padR;
    double ph = h - padT - padB;
    double yMax = 14.0;

    out << "<rect x=\"" << ox << "\" y=\"" << oy << "\" width=\"" << w << "\" height=\"" << h
        << "\" rx=\"8\" fill=\"#ffffff\" stroke=\"#d8dee9\" stroke-width=\"1\"/>\n";
    out << "<text x=\"" << (ox + w / 2) << "\" y=\"" << (oy + 20)
        << "\" text-anchor=\"middle\" font-size=\"13\" font-weight=\"700\" fill=\"#1e293b\">"
        << "Non-Primary Queries at N = 100k (ms)</text>\n";

    double ticks[] = {0, 2, 4, 6, 8, 10, 12, 14};
    for (double t : ticks) {
        double py = oy + padT + ph - (t / yMax) * ph;
        out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << py
            << "\" x2=\"" << (ox + padL + pw) << "\" y2=\"" << py
            << "\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n";
        out << "<text x=\"" << (ox + padL - 7) << "\" y=\"" << (py + 4)
            << "\" text-anchor=\"end\" font-size=\"10\" fill=\"#475569\">" << fmtNum(t, 0) << "</text>\n";
    }
    out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << (oy + padT)
        << "\" x2=\"" << (ox + padL) << "\" y2=\"" << (oy + padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";
    out << "<line x1=\"" << (ox + padL) << "\" y1=\"" << (oy + padT + ph)
        << "\" x2=\"" << (ox + padL + pw) << "\" y2=\"" << (oy + padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";

    double ycx = ox + 15, ycy = oy + padT + ph / 2;
    out << "<text transform=\"rotate(-90 " << ycx << " " << ycy << ")\" x=\"" << ycx << "\" y=\"" << ycy
        << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">Execution Time (ms)</text>\n";

    double vals[2][3] = {
        {rqDA, rqBST, rqHT},
        {ssDA, ssBST, ssHT}
    };
    const char* groupNames[2] = {"Range Query (500 IDs)", "Season Stats Scan"};
    const char* colors[3] = {"#dc2626", "#2563eb", "#059669"};

    double groupW = pw / 2.0;
    double barW = 34.0;
    double gap = 10.0;

    for (int g = 0; g < 2; g++) {
        double gCenter = ox + padL + g * groupW + groupW / 2.0;
        double startX = gCenter - (3 * barW + 2 * gap) / 2.0;
        for (int b = 0; b < 3; b++) {
            double v = vals[g][b];
            double bh = max(2.0, (v / yMax) * ph);
            double bx = startX + b * (barW + gap);
            double by = oy + padT + ph - bh;
            out << "<rect x=\"" << bx << "\" y=\"" << by << "\" width=\"" << barW << "\" height=\"" << bh
                << "\" rx=\"3\" fill=\"" << colors[b] << "\"/>\n";
            out << "<text x=\"" << (bx + barW / 2.0) << "\" y=\"" << (by - 4)
                << "\" text-anchor=\"middle\" font-size=\"9.2\" font-weight=\"600\" fill=\"#1e293b\">"
                << fmtNum(v, v < 0.2 ? 3 : 2) << "</text>\n";
        }
        out << "<text x=\"" << gCenter << "\" y=\"" << (oy + padT + ph + 17)
            << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">"
            << groupNames[g] << "</text>\n";
    }

    // Legend top-left
    double lx = ox + padL + 10;
    double ly = oy + padT + 10;
    out << "<rect x=\"" << (lx - 4) << "\" y=\"" << (ly - 8) << "\" width=\"98\" height=\"46\" rx=\"4\" fill=\"#ffffff\" fill-opacity=\"0.9\" stroke=\"#e2e8f0\"/>\n";
    const char* labels[3] = {"Dynamic Array", "BST (Plain)", "Hash Table"};
    for (int k = 0; k < 3; k++) {
        out << "<rect x=\"" << lx << "\" y=\"" << (ly + k * 14 - 4) << "\" width=\"12\" height=\"8\" rx=\"1\" fill=\"" << colors[k] << "\"/>\n";
        out << "<text x=\"" << (lx + 17) << "\" y=\"" << (ly + k * 14 + 3.5) << "\" font-size=\"9.5\" fill=\"#1e293b\">"
            << labels[k] << "</text>\n";
    }
}

void writeCollisionSVG(const string& path, const vector<ColRow>& rows) {
    double w = 680, h = 230;
    double padL = 70, padR = 30, padT = 36, padB = 42;
    double pw = w - padL - padR;
    double ph = h - padT - padB;
    double yMax = 100000.0;

    ofstream out(path);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << w << " " << h
        << "\" font-family=\"Segoe UI, Arial, sans-serif\">\n";
    out << "<rect x=\"0\" y=\"0\" width=\"" << w << "\" height=\"" << h
        << "\" rx=\"8\" fill=\"#ffffff\" stroke=\"#d8dee9\" stroke-width=\"1\"/>\n";
    out << "<text x=\"" << (w / 2) << "\" y=\"22\" text-anchor=\"middle\" font-size=\"13.5\" font-weight=\"700\" fill=\"#1e293b\">"
        << "Hash Table Collisions vs. Prime Table Size (N = 100,000)</text>\n";

    double ticks[] = {0, 25000, 50000, 75000, 100000};
    for (double t : ticks) {
        double py = padT + ph - (t / yMax) * ph;
        out << "<line x1=\"" << padL << "\" y1=\"" << py << "\" x2=\"" << (padL + pw) << "\" y2=\"" << py
            << "\" stroke=\"#e5e7eb\" stroke-width=\"1\"/>\n";
        out << "<text x=\"" << (padL - 8) << "\" y=\"" << (py + 4)
            << "\" text-anchor=\"end\" font-size=\"10\" fill=\"#475569\">"
            << (t == 0 ? "0" : to_string(static_cast<int>(t / 1000)) + "k") << "</text>\n";
    }
    out << "<line x1=\"" << padL << "\" y1=\"" << padT << "\" x2=\"" << padL << "\" y2=\"" << (padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";
    out << "<line x1=\"" << padL << "\" y1=\"" << (padT + ph) << "\" x2=\"" << (padL + pw) << "\" y2=\"" << (padT + ph)
        << "\" stroke=\"#64748b\" stroke-width=\"1.2\"/>\n";

    double step = pw / static_cast<double>(rows.size());
    double barW = 70.0;
    for (size_t i = 0; i < rows.size(); i++) {
        double cx = padL + i * step + step / 2.0;
        double bh = max(2.0, (static_cast<double>(rows[i].coll) / yMax) * ph);
        double bx = cx - barW / 2.0;
        double by = padT + ph - bh;
        out << "<rect x=\"" << bx << "\" y=\"" << by << "\" width=\"" << barW << "\" height=\"" << bh
            << "\" rx=\"4\" fill=\"#059669\"/>\n";
        out << "<text x=\"" << cx << "\" y=\"" << (by - 5)
            << "\" text-anchor=\"middle\" font-size=\"10\" font-weight=\"700\" fill=\"#065f46\">"
            << rows[i].coll << " (max=" << rows[i].maxChain << ")</text>\n";
        out << "<text x=\"" << cx << "\" y=\"" << (padT + ph + 16)
            << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">"
            << rows[i].tableSize << "</text>\n";
        out << "<text x=\"" << cx << "\" y=\"" << (padT + ph + 30)
            << "\" text-anchor=\"middle\" font-size=\"9.5\" fill=\"#64748b\">alpha="
            << fmtNum(rows[i].lf, 1) << "</text>\n";
    }
    out << "<text transform=\"rotate(-90 16 " << (padT + ph / 2) << ")\" x=\"16\" y=\"" << (padT + ph / 2)
        << "\" text-anchor=\"middle\" font-size=\"10.5\" font-weight=\"600\" fill=\"#334155\">Collisions</text>\n";
    out << "</svg>\n";
}

int main() {
    auto rows = readBenchCSV("benchmarks/benchmark_results.csv");
    auto colRows = readColCSV("benchmarks/collision_analysis.csv");
    if (rows.empty()) {
        cout << "Error: Could not read benchmarks/benchmark_results.csv\n";
        return 1;
    }

    vector<int> xs;
    vector<double> loadDA, loadBST, loadHT;
    vector<double> mixDA, mixBST, mixHT;
    vector<double> memDA, memBST, memHT;
    double rqDA = 0, rqBST = 0, rqHT = 0, ssDA = 0, ssBST = 0, ssHT = 0;

    for (const auto& r : rows) {
        if (r.name == "DynamicArray") {
            xs.push_back(r.N);
            loadDA.push_back(r.loadMs);
            mixDA.push_back(r.mixedMs);
            memDA.push_back(r.memMB);
            if (r.N == 100000) { rqDA = r.rangeMs; ssDA = r.seasonMs; }
        } else if (r.name == "BST") {
            loadBST.push_back(r.loadMs);
            mixBST.push_back(r.mixedMs);
            memBST.push_back(r.memMB);
            if (r.N == 100000) { rqBST = r.rangeMs; ssBST = r.seasonMs; }
        } else if (r.name == "HashTable") {
            loadHT.push_back(r.loadMs);
            mixHT.push_back(r.mixedMs);
            memHT.push_back(r.memMB);
            if (r.N == 100000) { rqHT = r.rangeMs; ssHT = r.seasonMs; }
        }
    }

    // 2x2 overview SVG
    string svgPath = "benchmarks/charts_overview.svg";
    ofstream out(svgPath);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 920 620\" font-family=\"Segoe UI, Arial, sans-serif\">\n";
    out << "<rect width=\"920\" height=\"620\" fill=\"#f8fafc\"/>\n";
    out << "<text x=\"460\" y=\"28\" text-anchor=\"middle\" font-size=\"17\" font-weight=\"700\" fill=\"#0f172a\">"
        << "PSL Ball-by-Ball Engine — Empirical Benchmark Results (10,000 Mixed Ops per N)</text>\n";

    drawLinePanel(out, 20, 44, 430, 270,
                  "Mixed Ops Latency vs. N (log scale)", "Time (ms, log scale)",
                  xs, mixDA, mixBST, mixHT,
                  true, 0.5, 10000.0, {1, 10, 100, 1000, 10000}, true);

    drawLinePanel(out, 470, 44, 430, 270,
                  "Bulk Load Time vs. N (linear)", "Load Time (ms)",
                  xs, loadDA, loadBST, loadHT,
                  false, 0.0, 180.0, {0, 45, 90, 135, 180}, false);

    drawLinePanel(out, 20, 330, 430, 270,
                  "Tracked Memory Footprint vs. N", "Memory (MB)",
                  xs, memDA, memBST, memHT,
                  false, 0.0, 22.0, {0, 5, 10, 15, 20}, false);

    drawBarComparisonPanel(out, 470, 330, 430, 270,
                           rqDA, rqBST, rqHT, ssDA, ssBST, ssHT);

    out << "</svg>\n";
    out.close();

    writeCollisionSVG("benchmarks/collision_chart.svg", colRows);

    cout << "Charts generated successfully:\n"
         << "  - benchmarks/charts_overview.svg\n"
         << "  - benchmarks/collision_chart.svg\n";
    return 0;
}
