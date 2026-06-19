// manage.cpp - Admin only user management FR3
// Allows admins to make new accounts
// requires isadmin=true in database for user
#include <iostream>
#include <sstream>
#include <iomanip>

#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/CgiEnvironment.h>
#include <cgicc/HTTPCookie.h>

#include "../include/web.h"
#include "../include/connection.h"
#include "../include/session.h"
#include "../include/password_helper.h"
#include "../include/common.h"

using namespace std;
using namespace cgicc;

int main() {
    Cgicc cgi;
    const CgiEnvironment& env = cgi.getEnvironment();
    // SR4
    int user_id = getUserId(env);
    if(!isLoggedIn(env)) {
        staticHTMLHandler("login_required.html");
        return 0;
    }
    
    // Check if user is admin
    sql::Connection* conn = getDBConnection();
    checkConnection(conn);
    sql::PreparedStatement* admin_check = conn->prepareStatement(
        "select isadmin from users where id = ?"
    );
    admin_check->setInt(1, user_id);
    sql::ResultSet* admin_result = admin_check->executeQuery();
    
    bool is_admin = false;
    if (admin_result->next()) {
        is_admin = admin_result->getBoolean("isadmin");
    }
    delete admin_result;
    delete admin_check;
    
    if (!is_admin) {
        delete conn;
        cout << HTTPHTMLHeader() << endl;
        cout << R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>Access Denied</title>
    <link rel='stylesheet' href='/css/style.css'>
</head>
<body>
<div class='container'>
    <div class='alert alert-error'>Site permissions not met</div>
    <a href='/cgi-bin/view_posts.cgi'>Back to Posts</a>
</div>
</body></html>
        )";
        return 0;
    }
    
    string message = "";
    string message_class = "";
    form_iterator username = cgi.getElement("username");
    form_iterator password = cgi.getElement("password");
    form_iterator email = cgi.getElement("email");
    form_iterator make_admin = cgi.getElement("isadmin");
    
    if (username != cgi.getElements().end() && 
        password != cgi.getElements().end() && 
        email != cgi.getElements().end()) {
        
        string username = cgi("username");
        string password = cgi("password");
        string email    = cgi("email");
        string make_admin = cgi("isadmin");
        
        // Basic validation
        if (username.length() < 3 || username.length() > 24) {
            message = "Username must be 3-24 characters";
            message_class = "alert-error";
        } else if (password.length() < 6) {
            message = "Password must be at least 6 characters";
            message_class = "alert-error";
        } else if (email.length() < 5 || email.find('@') == string::npos) {
            message = "Invalid email address";
            message_class = "alert-error";
        } else {
            // Check if username already exists
            sql::PreparedStatement* check_stmt = conn->prepareStatement(
                "select id from users where username = ?"
            );
            check_stmt->setString(1, username);
            sql::ResultSet* exists = check_stmt->executeQuery();
            
            if (exists->next()) {
                message = "Username already exists";
                message_class = "alert-error";
            } else {
                // Create the user with hashed password (SR5)
                string salt = generateSalt();
                string hash = hashPassword(password, salt);
                
                // Convert salt to hex for db
                stringstream ss;
                for (unsigned char c: salt) {
                    ss << hex << setw(2) << setfill('0') << (int)c;
                }
                string salt_hex = ss.str();
                
                // Create a new users row 
                sql::PreparedStatement* insert = conn->prepareStatement(
                    "insert into users (username, password_hash, salt, isadmin, email) "
                    "values (?, ?, ?, ?, ?)"
                );
                // Fill in placeholders
                insert->setString(1, username);
                insert->setString(2, hash);
                insert->setString(3, salt_hex);
                insert->setBoolean(4, !make_admin.empty()); // isadmin 1, !empty() = true, make admin
                insert->setString(5, email);
                insert->executeUpdate();
                delete insert;
                
                string safeUname;
                htmlEscape(username, &safeUname);
                message = "User <strong>" + safeUname + "</strong> created!";
                message_class = "alert-success";
            }
            delete exists;
            delete check_stmt;
        }
    }
    
    // ======================= PAGE OUTPUT ==========================
    cout << HTTPHTMLHeader() << endl;
    cout << R"(
<!DOCTYPE html>
<html>
<head> 
    <meta charset="UTF-8">
    <title>User Management</title>
    <link rel='stylesheet' href='/css/style.css'>
</head>
<body>
    <div class='container'>
        <h1>User Management (Admin)</h1>
        <p><a href='/cgi-bin/view_posts.cgi'>Back to Posts</a> | 
           <a href='/cgi-bin/logout.cgi'>Logout</a></p>
    )";
    
    // Show message if any
    if (!message.empty()) {
        cout << "<div class='alert " << message_class << "'>" << message << "</div>";
    }
    
    // Create user form
    cout << R"(
        <h2>Create New User</h2>
        <form method='POST' action='manage.cgi'>
            <label>Username:</label><br>
            <input type='text' name='username' minlength='3' maxlength='24' required><br><br>
            
            <label>Password:</label><br>
            <input type='password' name='password' minlength='6' required><br><br>
            
            <label>Email:</label><br>
            <input type='email' name='email' maxlength='100' required><br><br>
            
            <label>
                <input type='checkbox' name='isadmin' value='1'> Make Admin
            </label><br><br>
            
            <input type='submit' value='Create User'>
        </form>
        
        <h2>Existing Users</h2>
        <table>
            <thead>
                <tr>
                    <th>ID</th>
                    <th>Username</th>
                    <th>Email</th>
                    <th>Admin</th>
                    <th>Created</th>
                </tr>
            </thead>
            <tbody>
    )";
    
    // List existing users
    try {
        sql::PreparedStatement* list_stmt = conn->prepareStatement(
            "select id, username, email, isadmin, account_created_at from users order by id"
        );
        sql::ResultSet* result = list_stmt->executeQuery();
        
        while (result->next()) {
            cout << "<tr><td>" << result->getInt("id")
                 << "</td><td>" << result->getString("username")
                 << "</td><td>" << result->getString("email")
                 << "</td><td>" << (result->getBoolean("isadmin") ? "Yes" : "No")
                 << "</td><td>" << result->getString("account_created_at")
                 << "</td></tr>" << endl;
        }
        delete result;
        delete list_stmt;
    } catch (sql::SQLException& e) {
        cout << "<tr><td colspan='5' style='color:red;'>Error loading users</td></tr>";
    }
    
    cout << R"(
            </tbody>
        </table>
    </div>
</body>
</html>
    )";
    
    delete conn;
    return 0;
}
