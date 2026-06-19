// logout.cpp
// handles user logout for SR2, deletes the session and clear cookie from server and client
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/HTTPCookie.h>
#include <cgicc/CgiEnvironment.h>
#include "../include/connection.h"
#include "../include/common.h"
#include "../include/session.h"
#include "../include/web.h"



using namespace cgicc;
using namespace std;

int main() {
    Cgicc cgi;
    // extract the session token 
    std::string session_token = get_cookie(cgi.getEnvironment(), "session_id");
    // SR2 Kill cookie + redirect  
    deleteSession(session_token);
    // SR2
    // Dont leave dead cookies on client side
    cout << "Set-Cookie: session_id=; Path=/; Max-Age=0; HttpOnly\r\n";
    // show static logout success page
    staticHTMLHandler("logout_success.html");
    return 0;
}
