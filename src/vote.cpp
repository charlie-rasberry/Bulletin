// vote.cpp - handle post voting with ability to change rating decision
#include <iostream>

#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/CgiEnvironment.h>

#include "../include/connection.h"
#include "../include/session.h"
#include "../include/common.h"
#include "../include/web.h"


using namespace std;
using namespace cgicc;

int main() {
    Cgicc cgi;
    const CgiEnvironment& env = cgi.getEnvironment();
    // validate the token found or... SR4
    int user_id = getUserId(env);
    // redirect to login
    if (!isLoggedIn(env)) {
        staticHTMLHandler("login_required.html");
        return 0;
    }
    // get the post and the up or down rating
    form_iterator p = cgi.getElement("post_id");
    form_iterator v = cgi.getElement("vote_type");
    
    // Validate vote type, Missing params -> redirect to posts
    if (p == cgi.getElements().end() || v == cgi.getElements().end()) {
        std::cout << "Status: 302 Found\r\n"
              << "Location: /cgi-bin/view_posts.cgi" << "\r\n"
              << "Content-Type: text/html\r\n\r\n";
        return 0;
    }
    
    int post_id = stoi(**p); // get from vals
    string vote_type = **v;
    
    // Validate vote_type to ensure data integrity
    if (vote_type != "up" && vote_type != "down") {
        std::cout << "Status: 302 Found\r\n"
              << "Location: /cgi-bin/view_posts.cgi" << "\r\n"
              << "Content-Type: text/html\r\n\r\n";
        return 0;
    }
    
    sql::Connection* conn = getDBConnection();
    checkConnection(conn);
    try {
        // Prevent race conditions
        conn->setAutoCommit(false);
        
        // Check if user already voted
        auto check = conn->prepareStatement(
            "select vote_type from votes where user_id = ? and post_id = ?"
        );
        check->setInt(1, user_id);
        check->setInt(2, post_id);
        auto existing = check->executeQuery();
        
        if (existing->next()) {
            // Undo vote
            string old_vote = existing->getString("vote_type").c_str();
            delete existing;
            delete check;
    
            if (old_vote == vote_type) {
                // Undo vote 
                sql::PreparedStatement* del = conn->prepareStatement(
                "delete from votes where user_id = ? and post_id = ?"
                );
                del->setInt(1, user_id);
                del->setInt(2, post_id);
                del->executeUpdate();
                delete del;
                // decrease rating
                string sql = (vote_type == "up")
                    ? "update ratings set up_rating = up_rating - 1 where post_id = ?"
                    : "update ratings set down_rating = down_rating - 1 where post_id = ?";
                sql::PreparedStatement* dec = conn->prepareStatement(sql);
                dec->setInt(1, post_id);
                dec->executeUpdate();
                delete dec;
            } else {
                // switch
                auto upd = conn->prepareStatement(
                "update votes set vote_type = ? where user_id = ? and post_id = ?"
                );
                upd->setString(1, vote_type);
                upd->setInt(2, user_id);
                upd->setInt(3, post_id);
                upd->executeUpdate();
                delete upd;

                string switch_sql = (vote_type == "up")
                    ? "update ratings set up_rating = up_rating + 1, down_rating = down_rating - 1 where post_id = ?"
                    : "update ratings set up_rating = up_rating - 1, down_rating = down_rating + 1 where post_id = ?";
                sql::PreparedStatement* sw = conn->prepareStatement(switch_sql);
                sw->setInt(1, post_id);
                sw->executeUpdate();
                delete sw;
            }
            conn->commit();
            conn->setAutoCommit(true);
            std::cout << "Status: 302 Found\r\n"
              << "Location: /cgi-bin/view_posts.cgi" << "\r\n"
              << "Content-Type: text/html\r\n\r\n";
            return 0;
        }
        delete existing;
        delete check;
        
        // First time insert vote
        auto vote_stmt = conn->prepareStatement(
            "insert into votes (user_id, post_id, vote_type) values (?, ?, ?)"
        );
        vote_stmt->setInt(1, user_id);
        vote_stmt->setInt(2, post_id);
        vote_stmt->setString(3, vote_type);
        vote_stmt->executeUpdate();
        delete vote_stmt;
        
        // Ensure ratings row exists and update
        // on duplicate key handles insertion and updating
        auto upsert = conn->prepareStatement(
            "insert into ratings (post_id, up_rating, down_rating) values (?, ?, ?) "
            "on duplicate key update "
            "up_rating = up_rating + values(up_rating), "
            "down_rating = down_rating + values(down_rating)");
        upsert->setInt(1, post_id);
        upsert->setInt(2, vote_type == "up" ? 1 : 0);
        upsert->setInt(3, vote_type == "down" ? 1 : 0);
        upsert->executeUpdate();
        delete upsert;

        conn->commit();
    } catch (sql::SQLException& e) {
        try { conn->rollback(); } catch (...) {}
    }

    conn->setAutoCommit(true);
    delete conn;
    std::cout << "Status: 302 Found\r\n"
              << "Location: /cgi-bin/view_posts.cgi" << "\r\n"
              << "Content-Type: text/html\r\n\r\n";
    return 0;
}