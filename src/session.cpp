#include <string>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include "connection.h"
#include "common.h"

using namespace std;

// creates a random 128 char hex token for session IDs
// uses rand(), can be improved in future using OpenSSL RAND_bytes
string generateSessionToken() {
    string token = "";
    for(int i = 0; i < 128; i++) {
        int r = rand() % 16;
        char c = (r < 10) ? ('0' + r) : ('a' + r - 10);
        token += c;
    }
    return token;
}

// add session to db with 1 hour limit
// returns session token to be set as cookie
string createSession(int user_id) {
    string token = generateSessionToken();      // create token
    
    sql::Connection* conn = getDBConnection();  // get connection
    if(conn == nullptr) return "";              // verify connection
    
    sql::PreparedStatement* stmt = conn->prepareStatement( 
        "insert into sessions (id, user_id, session_expires_at) "   // sql transactions
        "values (?, ?, date_add(now(), interval 3600 second))"
    );
    stmt->setString(1, token);
    stmt->setInt(2, user_id);
    stmt->executeUpdate();
    
    delete stmt;
    delete conn;
    
    return token;
}
// check if a token is valid and not expired yet
// Returns user_id if valid, else -1 
int validateSession(string session_token) {
    
    sql::Connection* conn = getDBConnection();  // get connection
    if(conn == nullptr) return -1;              // verify connection
    // SR2
    sql::PreparedStatement* stmt = conn->prepareStatement(
        "select user_id from sessions "
        "where id = ? and session_expires_at > now()"
    );
    stmt->setString(1, session_token);
    
    sql::ResultSet* result = stmt->executeQuery();
    
    int user_id = -1;
    if(result->next()) {
        user_id = result->getInt("user_id");
    }
    
    delete result;
    delete stmt;
    delete conn;
    
    return user_id;
}

// Gets and validates session cookie 
// return -1 if no valid session is found
int getUserId (const CgiEnvironment& env) {
    string session_token = get_cookie(env, "session_id");
    if (session_token.empty()) return -1;
    return validateSession(session_token);
}

// Checks if a user is logged in 
bool isLoggedIn(const CgiEnvironment& env) {
    return getUserId(env) != -1;
};

// Get session and delete from the database, used in logout
// Returns true if successfule false if not
bool deleteSession (const string& session_token){
    if (session_token.empty()) return false;
        sql::Connection* conn = getDBConnection();
        if(!conn) return false;
    try {
        auto stmt = conn->prepareStatement("delete from sessions where id = ?");
        stmt->setString(1, session_token);
        stmt->executeUpdate();
        delete stmt;
        delete conn;
        return true;
    } catch (...) {}
        delete conn;
        return false;
    } 