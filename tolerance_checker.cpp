// tolerance_checker.cpp
// Reads measurement results from a CSV file and checks each feature
// against its nominal value and tolerance limits (e.g. CMM output).
//
// CSV format (header line required):
//   feature,nominal,measured,lower_tol,upper_tol
//   Bore_D1,25.000,25.012,-0.010,0.020
//
// Build:  g++ -std=c++17 -O2 -o tolerance_checker tolerance_checker.cpp
// Usage:  ./tolerance_checker measurements.csv

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Measurement {
    std::string feature;
    double nominal = 0.0;
    double measured = 0.0;
    double lowerTol = 0.0;  // negative or zero, e.g. -0.010
    double upperTol = 0.0;  // positive or zero, e.g. +0.020

    double deviation() const { return measured - nominal; }
    bool inTolerance() const {
        const double d = deviation();
        return d >= lowerTol && d <= upperTol;
    }
    // Share of the tolerance band used (100% = at the limit).
    double toleranceUsagePercent() const {
        const double d = deviation();
        const double limit = (d >= 0.0) ? upperTol : lowerTol;
        if (limit == 0.0) return (d == 0.0) ? 0.0 : 999.9;
        return 100.0 * d / limit;
    }
};

static std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) fields.push_back(field);
    return fields;
}

static bool parseMeasurement(const std::string& line, Measurement& m) {
    const auto f = splitCsvLine(line);
    if (f.size() != 5) return false;
    try {
        m.feature = f[0];
        m.nominal = std::stod(f[1]);
        m.measured = std::stod(f[2]);
        m.lowerTol = std::stod(f[3]);
        m.upperTol = std::stod(f[4]);
    } catch (const std::exception&) {
        return false;
    }
    return m.lowerTol <= m.upperTol;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <measurements.csv>\n";
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Error: cannot open file '" << argv[1] << "'\n";
        return 1;
    }

    std::vector<Measurement> results;
    std::string line;
    int lineNo = 0;
    std::getline(file, line);  // skip header
    ++lineNo;

    while (std::getline(file, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        Measurement m;
        if (parseMeasurement(line, m)) {
            results.push_back(m);
        } else {
            std::cerr << "Warning: skipping invalid line " << lineNo << ": " << line << "\n";
        }
    }

    if (results.empty()) {
        std::cerr << "No valid measurements found.\n";
        return 1;
    }

    int nok = 0;
    std::cout << std::left << std::setw(16) << "Feature" << std::right
              << std::setw(11) << "Nominal" << std::setw(11) << "Measured"
              << std::setw(11) << "Deviation" << std::setw(10) << "Usage%"
              << std::setw(8) << "Result" << "\n";
    std::cout << std::string(67, '-') << "\n";

    std::cout << std::fixed << std::setprecision(4);
    for (const auto& m : results) {
        const bool ok = m.inTolerance();
        if (!ok) ++nok;
        std::cout << std::left << std::setw(16) << m.feature << std::right
                  << std::setw(11) << m.nominal << std::setw(11) << m.measured
                  << std::setw(11) << m.deviation() << std::setw(9)
                  << std::setprecision(1) << m.toleranceUsagePercent() << "%"
                  << std::setprecision(4) << std::setw(8) << (ok ? "OK" : "NOK")
                  << "\n";
    }

    std::cout << std::string(67, '-') << "\n";
    std::cout << "Total: " << results.size() << "  OK: " << results.size() - nok
              << "  NOK: " << nok << "\n";

    return nok == 0 ? 0 : 2;  // exit code 2 if any feature is out of tolerance
}
