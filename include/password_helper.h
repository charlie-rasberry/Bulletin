// password_helper.h - password and OTP helpers
// 
#ifndef PASSWORD_HELPER_H
#define PASSWORD_HELPER_H

#include <string>

/**
 * generateSalt()
 * a random string of characters to add to passwords in order to ensure no two passwords are the same
 * @returns: string of random characters (salt) 
 */
std::string generateSalt();
/**
 * hashPassword()
 * 
 * Takes a plain-text password + a salt, combines them and creates a sha256 hash
 * @parameters:
 *  password - the users password in plaintext
 *  salt - random string of characters
 * @returns:
 *  string - containing the combined hexadecimal version of the sha256 hash
 */
std::string hashPassword(std::string password, std::string salt);

/**
 * generateOTP()
 * @brief
 * creates a random 6 digit number for 2fa
 * adds another security layer
 * @returns:
 *  string - containing 6 digits
 */
std::string generateOTP();


/**
 * generateAuthToken()
 * Creates 64 char hex for secure OTP code usage by
 * preventing attacks on hidden form fields
 */
std::string generateAuthToken();

/**
 * sendOTPEmail()
 * 
 * sends the otp code to the users email, currently writes to a file instead
 * @parameters:
 *  email - recipients email address (std::string)
 *  otp - 6 digit code  to send (std::string)
 */
void sendOTPEmail(std::string email, std::string otp);

/**
 * hexToBytes()
 * 
 * Converts a hex back into raw bytes
 * DB contains hex string, raw bytes for hashing
 * @parameters:
 *  hex - string of hexadecimal characters
 * @returns:
 *  string containing raw byte values
 */
std::string hexToBytes(const std::string& hex);

#endif