// view_posts.cpp - main point of the site (FR1, FR2)
// shows posts with voting buttons and edit links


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
    //sr4 check users authenticated
    const CgiEnvironment& env = cgi.getEnvironment();
    int user_id = getUserId(env);
    // show a session error and redirect
    if(!isLoggedIn(env)) {
        staticHTMLHandler("login_required.html");
        return 0;
    }
    

    //  Page Head
    cout << HTTPHTMLHeader() << endl;
    // build the initial part of the page
    cout << R"(
<!DOCTYPE html>
<html lang="en">
<header>
    <div style="display: flex; justify-content: space-between;">
        <a href="/cgi-bin/logout.cgi">Logout</a>
        <a href="/cgi-bin/manage.cgi">Manage</a>
    </div>
</header>
<head>
    <meta charset="UTF-8">
    <title>Posts</title>
<link rel='stylesheet' href='/css/style.css'>
</head>
<body>
    <h1>Bulletin Board</h1> 
    <div class="container">    
    <h1><a href='create_post.cgi' style="display: block; text-align: left; font-size: 12px;">New Post</a>Board Posts</h1>
    )"<< endl;
    
    sql::Connection* conn = getDBConnection();
    if(conn == nullptr) {
        cout << "<p style=color:red;>Database connection error!</p>" << endl;
        cout << "</body></html>" << endl;
        return 1;
    }
    
    try {
        // Create HTML table header
        cout << R"(
<table>
    <thead>
        <tr>
            <th>ID</th>
            <th>Title</th>
            <th>Author</th>
            <th>Description</th>
            <th>Upvotes</th>
            <th style='text-align:center';>Vote</th>
            <th>Downvotes</th>
            <th>Created At</th>
        </tr>
    </thead> 
      
        )"<< endl;
        sql::Statement* stmt = conn->createStatement();

        // left join because not all posts will have a rating
        // coalesce to use rating only if not null and return 0 if it is null
        string query = "select p.id, p.user_id, p.title, p.description, u.username," 
        "coalesce(r.up_rating, 0) as up_rating,"   // handles null
        "coalesce(r.down_rating, 0) as down_rating, "
        "p.post_created_at from posts p "
        "join users u on p.user_id = u.id "
        "left join ratings r on p.id = r.post_id "  // left join because not all posts have ratings
        "order by p.post_created_at desc";

        sql::ResultSet* result = stmt->executeQuery(query);

        // Main HTML tables 
        // Show each row in table
        while(result->next()) {
            cout << R"(<tr><td>)"
                 << result->getInt("id") << endl
                 << R"(</td><td>)";
                 // SR6
            safePrint(result, "title");
            cout << R"(</td><td>)";
            safePrint(result, "username");
            cout << R"(</td><td>)";
            safePrint(result, "description");
            cout << R"(</td>)" << endl;
                 // Center align vote counts
            cout << R"(<td style='text-align:center;'>)"
                 << result->getInt("up_rating") << R"(</td>)" << endl;
                
    int post_user_id = result->getInt("user_id");


    // Votes FR2
    cout << R"(
<td style='text-align:center;'>
    <form method='POST' action='vote.cgi' style='display:inline'>)"
    << "<input type='hidden' name='post_id' value='" << result->getInt("id") << "'>"
         << R"(
        <input type='hidden' name='vote_type' value='up'>
        <button type='submit'>^</button>
        </form>
        <form method='POST' action='vote.cgi' style='display:inline'>
        )"
          << "<input type='hidden' name='post_id' value='" << result->getInt("id") << "'>"
          << R"(
        <input type='hidden' name='vote_type' value='down'>
        <button type='submit'>v</button>
    </form>)";
    // FR1 only show edit link for their own post
    if (post_user_id == user_id) {
        cout << " <a href='edit.cgi?post_id=" << result->getInt("id") << "'>Edit</a>";
    }
    cout << R"(
</td>
<td style='text-align:center;'>)";
    // Down Rating
            cout << result->getInt("down_rating") << endl;
            cout << R"(
    </td>
    <td>
    )";
    // Post Created
            cout << result->getString("post_created_at") <<endl;
            cout << R"(
    </td>
    </tr>
    )" << endl;
        }
        cout << R"(
                </tbody>
            </table>
        </div>
        </body>
        </html>
        )" << endl;

        delete result;
        delete stmt;
    // Errors
    } catch(sql::SQLException& e) {
        cout << "<p style='color:red;'>Error: " << e.what() << "</p>" << endl;
        // cerr << "SQLException: " << e.what() << endl;
    }
    // Clean up
    delete conn;

    cout << "</body></html>" << endl;
    
    return 0;
}