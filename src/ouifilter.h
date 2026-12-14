#ifndef OUIFILTER_H
#define OUIFILTER_H

#include <cctype>
#include <fstream>
#include <regex>
#include <string>

inline std::string getDynamicOuiFilter() {
    const std::string fallback = "^(b8:27:eb|dc:a6:32|e4:5f:01|d8:3a:dd|88:a2:9e|2c:cf:67|28:cd:c1|3a:35:41):";
    std::string joined;

    // 1. Read line-by-line from /var/lib/piserver/ouis.txt (immune to GUI settings overwrites)
    std::ifstream txtFile("/var/lib/piserver/ouis.txt");
    if (txtFile.is_open()) {
        std::string line;
        std::regex ouiRegex("^\\s*([0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2})\\s*$");
        std::smatch match;
        while (std::getline(txtFile, line)) {
            if (std::regex_match(line, match, ouiRegex)) {
                std::string oui = match[1].str();
                for (char &c : oui) c = std::tolower(static_cast<unsigned char>(c));
                if (!joined.empty()) joined += "|";
                joined += oui;
            }
        }
        if (!joined.empty()) return "^(" + joined + "):";
    }

    // 2. Fallback: Check "ouis" array in /var/lib/piserver/settings.json
    std::ifstream jsonFile("/var/lib/piserver/settings.json");
    if (jsonFile.is_open()) {
        std::string content((std::istreambuf_iterator<char>(jsonFile)), std::istreambuf_iterator<char>());
        std::smatch arrayMatch;
        std::regex arrayRegex("\"ouis\"\\s*:\\s*\\[([^\\]]*)\\]");
        if (std::regex_search(content, arrayMatch, arrayRegex)) {
            std::string arrayBody = arrayMatch[1].str();
            std::regex ouiRegex("\"([0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2})\"");
            auto begin = std::sregex_iterator(arrayBody.begin(), arrayBody.end(), ouiRegex);
            auto end = std::sregex_iterator();
            for (auto it = begin; it != end; ++it) {
                std::string oui = (*it)[1].str();
                for (char &c : oui) c = std::tolower(static_cast<unsigned char>(c));
                if (!joined.empty()) joined += "|";
                joined += oui;
            }
            if (!joined.empty()) return "^(" + joined + "):";
        }
    }

    return fallback;
}

#endif // OUIFILTER_H
