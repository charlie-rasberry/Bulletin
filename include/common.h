// common.h - shared utilities across the project
#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <sstream>
#include <algorithm>
#include <cgicc/CgiEnvironment.h>
#include <cgicc/HTTPCookie.h>

using namespace std;
using namespace cgicc;

// SR3 cookie helper used in create_post.cpp, edit_post.cpp etc
// retrieves cookie from CGI environment
inline string get_cookie(const CgiEnvironment& env, const string& name) {
    for (const auto& c : env.getCookieList())
        if (c.getName() == name) return c.getValue();
    return "";
}
// SR6 XSS attack helper for escape characters
// SR6 String length validation
// SR6 Email formatting santisation
// SR6
/**
 * htmlEscape() - Whitelist-based HTML character escaping (SR6)
 * 
 * Prevents execution shell scripting attacks
 * preserving UTF-8, had trouble with using latin encoding in browser for some reason
 * which changed the displayed character versus the inputted one
 * @param input the potentially unsafe string
 * @param output safe string you use for the display
 */
inline void htmlEscape(const std::string& input, std::string* output) {
    std::string tmp;
    for (unsigned char c : input) {
                if ((c >= '0' && c <= '9') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z')) {
            tmp += c;
        }
        else if (c == ' ' || c == '\n' || c == '\t' || c == '\r') {
            tmp += c;
        }
        else if (c == '!' || c == '?' || c == '.' || c == ',' ||
                 c == ':' || c == ';' || c == '-' || c == '_' ||
                 c == '(' || c == ')' || c == '[' || c == ']' ||
                 c == '{' || c == '}' || c == '/' || c == '\\' ||
                 c == '@' || c == '#' || c == '$' || c == '%' ||
                 c == '*' || c == '+' || c == '=' || c == '~' ||
                 c == '|' || c == '^') {
            tmp += c;
        }
        else if (c >= 0x80) {
            tmp += c;
        }
        else {
            tmp += "&#";
            tmp += std::to_string((int)c);
            tmp += ";";
        }
    }
    *output = tmp;
}

inline void safePrint(sql::ResultSet* result, const std::string& entry) {
    std::string fieldValue = result->getString(entry).c_str();
    std::string safeValue;
    htmlEscape(fieldValue, &safeValue);
    std::cout << safeValue;
}

#endif