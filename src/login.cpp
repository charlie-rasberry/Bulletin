// login.cpp - handle user login
#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/HTMLClasses.h>
#include <cgicc/HTTPRedirectHeader.h>
#include "../include/connection.h"
#include "../include/password_helper.h"
#include "../include/session.h"
#include "../include/common.h"
#include "../include/web.h"


using namespace std;
using namespace cgicc;



int main() {
    Cgicc cgi; 
    const CgiEnvironment& env = cgi.getEnvironment();
    if (isLoggedIn(env)) {
        redirect("view_posts.cgi");
        return 0;
    }
    
    srand(time(0)); // required for OTP generation security
                    // without this OTP may be relatively predictable
                    // can remove srand() to use something more secure later
    form_iterator action = cgi.getElement("action");
    // Handle OTP verification 
    if(action != cgi.getElements().end() && **action == "verify_otp") {
        form_iterator otp = cgi.getElement("otp");
        form_iterator token = cgi.getElement("auth_token");
        // ensure both fields were entered
        // ensure a valid connection
        // query for an otp row
        if (otp != cgi.getElements().end() && token != cgi.getElements().end()) {
            string entered_otp = **otp;
            string auth_token = **token;
            
            sql::Connection* conn = getDBConnection();
            checkConnection(conn);

            sql::PreparedStatement* stmt = 
                conn->prepareStatement("select user_id from otp where auth_token = ? and code = ? "
                "and otp_expires_at > now()"
            );
            stmt->setString(1, auth_token);
            stmt->setString(2, entered_otp);
            // if row exists, otp is valid
            sql::ResultSet* result = stmt->executeQuery();

            // success
            if (result->next()) {
                // get the uid from the database rather than a form
                // otp is valid create session
                // delete old otp so it can't be reused
                int uid = result->getInt("user_id");
                string session_token = createSession(uid);
                sql::PreparedStatement* del_stmt = conn->prepareStatement(
                    "delete from otp where auth_token = ?"
                );
                del_stmt->setString(1, auth_token);
                del_stmt->executeUpdate();
                delete del_stmt;

                cout << "Status: 302 Found\r\n";
                cout << "Set-Cookie: session_id=" << session_token  // HttpOnly, JS cant read the cookie
                     << "; Path=/; Max-Age=3600; HttpOnly\r\n"; // now 1 hour session
                redirect("view_posts.cgi");     // move to main page                
                delete result;
                delete stmt;
                delete conn;
                return 0;   
            } else {    //  unsuccessful otp verification, could be static
                cout << HTTPHTMLHeader() << endl;
                cout << R"(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>Invalid Code</title>
    <link rel='stylesheet' href='/css/style.css'>
</head>
<body>
        <div class='alert alert-error'>INVALID PASSCODE</div>
        <a href='login.cgi'>Retry Login</a>
    </div>
</body>
</html>
)" << endl;
                delete result; 
                delete stmt; 
                delete conn;
                return 0;

            } 
        }       
    }
        // fetch password and username fields
        form_iterator p = cgi.getElement("password");
        form_iterator u = cgi.getElement("username");
        // Default login form
        cout << HTTPHTMLHeader() << "\r\n";
        cout << R"(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>Login</title>
    <link rel='stylesheet' href='/css/style.css'>
</head>
<body>
<h1>Bulletin Board, Please Login</h1>
<div class='container-login'>
    )";
        //  if username or password are missing show the login form again, could move to static
        if (u == cgi.getElements().end() || p == cgi.getElements().end()) {
            cout << R"(
<form method='POST' action='login.cgi'>
    <label>Username:</label><br>
    <input type='text' name='username' required><br><br>
    <label>Password:</label><br>
    <input type='password' name='password' required><br><br>
    <input type='submit' value='Login'>
</form>
)" << endl;
    }
        // try get form data check username and password
        if(u != cgi.getElements().end() && 
            p != cgi.getElements().end()) {
            // User submitted the form
            string username = **u; 
            string password = **p;  
        
            // open validate
            sql::Connection* conn = getDBConnection();
            checkConnection(conn);
        
            sql::PreparedStatement* stmt = 
            conn->prepareStatement("select id, email, password_hash, salt from users where username = ?");
            stmt->setString(1, username);
            sql::ResultSet* result = stmt->executeQuery();
                
            // if user exists
            if(result->next()) {
                int user_id = result->getInt("id");
                string email = result->getString("email").c_str();
                
                // --- conversions for upcoming comparison entered_hash == stored_hash ---
                sql::SQLString hash_sql = result->getString("password_hash");
                sql::SQLString salt_sql = result->getString("salt");
                // Convert SQLString to std::string properly
                string stored_hash = string(hash_sql.begin(), hash_sql.end());
                string stored_salt = hexToBytes(string(salt_sql.begin(), salt_sql.end()));

                string entered_hash = hashPassword(password, stored_salt);
                // if password is correct issue an otp to the user
                if (entered_hash == stored_hash) {
                    cout << "<div class='alert alert-success'>AUTHENTICATION SUCCESS</div>" << endl;  
                    // generate the one time passcode                  
                    string otp = generateOTP();
                    string auth_token = generateAuthToken();
                    sql::PreparedStatement* otp_stmt = conn->prepareStatement(
                        "insert into otp (user_id, code, auth_token, otp_expires_at) "
                        "values (?, ?, ?, date_add(now(), interval 5 minute))"
                    );
                    otp_stmt->setInt(1, user_id);
                    otp_stmt->setString(2, otp);
                    otp_stmt->setString(3, auth_token);
                    otp_stmt->executeUpdate();
                    delete otp_stmt;
                    // append otp to file spool
                    sendOTPEmail(email, otp);
cout << R"(
    <div class='container-otp'>
    <h2>Enter 6-Digit Code</h2>
    <form method="POST" action="login.cgi">
        <input type="hidden" name="action" value="verify_otp">
        <input type="hidden" name="auth_token" value=")" << auth_token << R"(">
        
        <label for="otp">One-Time Passcode:</label><br>
        <input type="text" 
               name="otp" 
               id="otp"
               maxlength="6" 
               size="6"
               autocomplete="off" 
               autofocus 
               required 
               style="font-size: 1.5em; letter-spacing: 0.5em; text-align: center;">
        <br><br>
        <input type="submit" value="Verify Code" class="btn">
    </form>
    </div>
)" << endl;
                } else {    // wrong pass
                    cout << "<div class='alert alert-error'>Invalid Credentials</div>" << endl;
                    cout << "<div style='text-align:center'><a href='login.cgi'>Retry Login</a></div>" << endl;
                } 
            } else {
                // wrong user
                cout << "<div class='alert alert-error'>Invalid Credentials</div>" << endl;
                cout << "<div style='text-align:center'><a href='login.cgi'>Retry Login</a></div>" << endl;
            }
        
            delete result;
            delete stmt;
            delete conn;
            cout << "</div>" << endl;

    }
    

    cout << "</div></body></html>" << endl;
    
    return 0;
}
