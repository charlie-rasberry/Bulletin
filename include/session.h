// session.h - session management
#ifndef SESSION_H
#define SESSION_H

#include <string>
#include <cgicc/CgiEnvironment.h>

/**
 * generateSessionToken()
 * Creates a random token for identifying a users session
 * token is 128 characters hex and expires
 * returns:
 *  std::string - contains 128 char hex
 */
std::string generateSessionToken();

/**
 * createSession()
 * Creates a session in the database for a user who just logged in
 * 1. Generates a token
 * 2. stores token + user_id + expiration time in db
 * 3. returns token for setting as a cookie
 * @param user_id - the database id of user (int)
 * @return session token string
 */
std::string createSession(int user_id);

/**
 * validateSession()
 * @brief Checks if a session token is valid
 */
int validateSession(std::string session_token);

/**
 * getUserId()
 * @brief Extracts session cookie from HTTP request and returns the user_id
 */
int getUserId(const cgicc::CgiEnvironment& env);

/**
 * isLoggedIn()
 * @brief yes/no check if user has a valid session
 */
bool isLoggedIn(const cgicc::CgiEnvironment& env);

/**
 * deleteSession()
 * used when logging out for clearing session from the db
 * @return true if successfully deleted, false if token not found
 */
bool deleteSession(const std::string& session_token);

#endif