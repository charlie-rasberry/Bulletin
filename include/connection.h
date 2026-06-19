// connection.h
/**
 * @todo
 * adjust timeout
 * update on last active
 *
 */

#ifndef CONNECTION_H
#define CONNECTION_H

#include <mariadb/conncpp.hpp>
#include <iostream>
#include <string>
#include <cstdlib>

/**
 * @brief
 * Creates a database connection to the MariaDB database. Called frequently.
 *
 * Credentials and host are read from environment variables so that no secrets
 * live in source control. Set these in the environment that runs the CGI
 * binaries (e.g. the web server config or a sourced env file):
 *
 *   DB_HOST      (default: 127.0.0.1)
 *   DB_PORT      (default: 3306)
 *   DB_NAME      (default: blogsitedb)
 *   DB_USER      (required)
 *   DB_PASSWORD  (required)
 *
 * @returns
 * sql::Connection* on success, nullptr on failure.
 */

inline std::string envOr(const char* key, const std::string& fallback) {
    const char* v = std::getenv(key);
    return (v != nullptr && v[0] != '\0') ? std::string(v) : fallback;
}

inline sql::Connection* getDBConnection() {
    try {
        sql::Driver* driver = sql::mariadb::get_driver_instance();

        std::string host = envOr("DB_HOST", "127.0.0.1");
        std::string port = envOr("DB_PORT", "3306");
        std::string name = envOr("DB_NAME", "blogsitedb");
        std::string user = envOr("DB_USER", "");
        std::string pass = envOr("DB_PASSWORD", "");

        sql::SQLString url("jdbc:mariadb://" + host + ":" + port + "/" + name);
        sql::Properties properties({
            {"user", user},
            {"password", pass},
        });

        sql::Connection* conn = driver->connect(url, properties);
        return conn;
    } catch (sql::SQLException& e) {
        std::cout << "Database error: " << e.what() << std::endl;
        return nullptr;
    }
}

#endif
