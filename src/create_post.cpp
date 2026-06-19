// create_post.cpp
// allows verified users to create a post with title and description fields
#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>

#include "../include/connection.h"
#include "../include/common.h"
#include "../include/web.h"
#include "../include/session.h"

#include <cgicc/CgiEnvironment.h>
#include <cgicc/HTTPCookie.h>

using namespace std;
using namespace cgicc;


int main() {
    Cgicc cgi;
    const CgiEnvironment& env = cgi.getEnvironment();
    int user_id = getUserId(env);
    // Check session SR4
    if(!isLoggedIn(env)) {
        staticHTMLHandler("login_required.html");
        return 0;
    }
    
    // Handle form submission
    form_iterator title = cgi.getElement("title");
    form_iterator desc = cgi.getElement("description");
    
    
    if(title != cgi.getElements().end() && desc != cgi.getElements().end()) {
        // Insert the post if both fields are there
        sql::Connection* conn = getDBConnection();
        if(conn) {
            // SR6 sanitisation for sql injection
            sql::PreparedStatement* stmt = conn->prepareStatement(
                "insert into posts (user_id, title, description) values (?, ?, ?)"
            );
            stmt->setInt(1, user_id);
            stmt->setString(2, **title);    // dereference form iterators **
            stmt->setString(3, **desc);
            stmt->executeUpdate();
            delete stmt;
            delete conn;
            
            // Redirect to view posts
            redirect("view_posts.cgi");
            return 0;
        }
    }
    
    // Show the form
    staticHTMLHandler("create_post.html");
    return 0;
}