#ifndef CSV_SERVICE_H
#define CSV_SERVICE_H

#include <string>
#include <vector>
#include <Models/Entry.h>

class CsvService {
public:
    static std::vector<Entry> parseCsvContent(const std::string& csvData);
    static std::vector<std::string> parseCsvLine(const std::string& line);
};

#endif // CSV_SERVICE_H
