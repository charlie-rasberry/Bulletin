// web.h

#ifndef WEB_H
#define WEB_H

#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include "connection.h"
#include <string>
// path to static templates
const std::string PATH_TO_TEMPLATES = "/var/www/html/templates/";

bool checkConnection(sql::Connection* conn);

int staticHTMLHandler(std::string path);

inline void redirect(std::string page) {
    std::cout << "Location: /cgi-bin/" << page << "\r\n\r\n";
}


#endif