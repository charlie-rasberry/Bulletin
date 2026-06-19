// web.cpp
// assorted non specific web tasks
#include "web.h"
#include <iostream>
#include <fstream>
#include <cgicc/HTTPHTMLHeader.h>

// check if the connection to the database is valid, show an error if not
bool checkConnection (sql::Connection* conn) {
    if (conn == nullptr) {
        std::cout << cgicc::HTTPHTMLHeader() << std::endl;
        std::cout << "<html><body><p style='color:red;'>Database connection error!</p></body></html>";
        return false;
    } else return true;
}

// read and output static html files used for simple pages
int staticHTMLHandler (std::string path) {
    std::cout << cgicc::HTTPHTMLHeader() << std::endl;
    std::cout.flush();
    std::ifstream file (PATH_TO_TEMPLATES + path);
    if (!file.is_open()) {
        std::cout <<  R"(<html><body><p style='color:red;'>Error showing page!</p></body></html>)";
        return 1;
    }
    std::cout << file.rdbuf();
    return 0;
}

