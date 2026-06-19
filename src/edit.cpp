// edit.cpp - edit user's own posts
// handles allowing a logged in user to edit one of THEIR existing posts.
// Performs security, validation and ownership checks and DB queries to finally print html or POST request
#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/CgiEnvironment.h>
#include <cgicc/HTTPCookie.h>
#include "../include/connection.h"
#include "../include/session.h"
#include "../include/common.h"
#include "../include/web.h"


using namespace std;
using namespace cgicc;

int main() {
    Cgicc cgi;

    // Sr4 cookies session, login
    const CgiEnvironment& env = cgi.getEnvironment();
    int user_id = getUserId(env);
    if(!isLoggedIn(env)) {
        staticHTMLHandler("login_required.html");
        return 0;
    }

    // Get post_id from query string or form
    form_iterator pid = cgi.getElement("post_id");
    if (pid == cgi.getElements().end()) {
        redirect("view_posts.cgi");
        return 0;
    }
    // dereference twice *pid is pointer-like
    // **pid actual string val 
    int post_id = stoi(**pid);
    
    sql::Connection* conn = getDBConnection();
    checkConnection(conn);
    
    // check user owns this post
    sql::PreparedStatement* stmt = conn->prepareStatement(
        "select user_id, title, description from posts where id = ?"
    );
    stmt->setInt(1, post_id);
    sql::ResultSet* post = stmt->executeQuery();

    // stop user from editing deleted or someone elses post
    if (!post->next() || post->getInt("user_id") != user_id) {
        delete post; 
        delete stmt; 
        delete conn;
        staticHTMLHandler("not_your_post.html");
        return 0;
    }

    // Handle form submission (POST)
    string title = post->getString("title").c_str();
    string desc  = post->getString("description").c_str();

    delete post; 
    delete stmt;
    
    // HTML Escape form for safe output, kind of redundant
    string safeT, safeD;
    htmlEscape(title, &safeT);
    htmlEscape(desc, &safeD);
    
    
    if (cgi.getEnvironment().getRequestMethod() == "POST") {
        string new_title = cgi("title");    // get new form data
        string new_desc  = cgi("description");
        // update fields for title and desc only
        sql::PreparedStatement* update = conn->prepareStatement(
            "update posts set title = ?, description = ? where id = ? and user_id = ?"
        );
        update->setString(1, new_title);
        update->setString(2, new_desc);
        update->setInt(3, post_id);
        update->setInt(4, user_id);
        // execute update query
        update->executeUpdate();
        delete update;
        delete conn;
        redirect("view_posts.cgi");
        return 0;
    }
    
    
    // Show edit form with current values
    cout << HTTPHTMLHeader() << endl;
    cout << R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>Edit Post</title>
    <link rel='stylesheet' href='/css/style.css'>
</head>
<body>
    <div class='container'>
        <h1>Edit Post</h1>
        <form method='POST' action='edit.cgi'>
            <input type='hidden' name='post_id' value=')" << post_id << R"('>

            <label>Title:</label><br>
            <input type='text' name='title' maxlength='255' required value=')" << safeT << R"('required><br><br>
            <label>Description:</label><br>
            <textarea name='description' rows='10' cols='50' required>)" << safeD << R"(</textarea><br><br>
            <input type='submit' value='Save Changes'><br><br>
            <a href='/cgi-bin/view_posts.cgi'>Cancel</a>
        </form>
    </div>
</body>
</html>
    )" << endl;
    // clean
    delete conn;
    return 0;
}