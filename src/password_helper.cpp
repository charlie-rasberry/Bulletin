// password_helper.h - Helper functions for passwords
#include "../include/password_helper.h"
#include <string>
#include <openssl/sha.h>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <fstream>


using namespace std;

// generateSalt()
// salt - Randomize so passwords dont generate the same hash
// can make this more secure later
// returns 16 character string of random lowercase letters
string generateSalt() {

    string salt = "";
    // reseed rng - srand(time(0)); already done
    // loop 16 char
    for(int i = 0; i < 16; i++) {
        // generate a random number between 0 and 25
        // 'a' converts random number to letter
        char c = 'a' + (rand() % 26);
        // Append to salt string
        salt += c;
    }
    
    return salt;
}

// hashPassword()
// Create SHA256 hash of password + salt combination
//
// Parameters:
//  password - users plaintext password
//  salt - random string to keep unique
// returns 
//  64 character hexadecimal string
string hashPassword(string password, string salt) {
    string combined = password + salt;  // Combine password and salt
    // create array for hash output
    // 32 bytes
    unsigned char hash[SHA256_DIGEST_LENGTH];  // Place to store hash
    SHA256((unsigned char*)combined.c_str(), combined.length(), hash);
    
    // Convert to hex used from openssl documentation
    stringstream ss;
    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    }
    return ss.str();
}

// Generate 6-digit OTP
/**
 * generateOTP() 
 * 2FA implementation
 * @returns a string containing 6 digits
 */
string generateOTP() {
    // srand(time(0)); not good to do this multiple times
    // generate random number 
    int otp = 100000 + (rand() % 900000);  // Random 6-digit number
    return to_string(otp);
}

// generateAuthToken()
// Provides a 64 character hex token for a secure OTP verfication
// Stops user_id manipulation on hidden fields

string generateAuthToken() {
    string token = "";
    for (int i = 0; i < 64; i++) {
        int r = rand() % 16;
        char c = (r < 10) ? ('0' + r) : ('a' + r - 10);
        token += c;
    }
    return token;
}


// May change this to use curl or another library later, works for now and 
// does the job for now
/**
 * sendOTPEmail()
 * Writes to file at /usr/lib/cgi-bin/mail_spool.txt
 * Once completed will send as email or ideally text too
 * @param email - the users email
 * @param otp - the 6 digit code to send to file
 */
void sendOTPEmail(string email, string otp) {
    // open file for writing in append mode
    //ofstream f("mail_spool.txt", ios::app);  // append
    ofstream f("/var/spool/blog/mail_spool.txt", ios::app);
    if (!f.is_open()) {
        cout << "<p style='color:red;'>OTP spool write failed</p>" << endl;
        return;
    }
    // made to mimic a real email
    f << "===== EMAIL =====" << endl;
    f << "To: " << email << endl;
    f << "Subject: Your Login Code" << endl;
    f << "Your one time passcode is: " << otp << endl;
    f << "This code expires in 5 minutes." << endl;
    f << "=================" << endl << endl;

    f.close();
    
    cout << "<p>OTP sent to " << email << " (check mail_spool.txt)</p>" << endl;
}

// Convert hex string back to raw bytes
/**
 * hexToBytes()
 * 
 * raw bytes are required when hashing
 * 
 * @param hex - string of hex bytes, byte = 2 hex digits
 */
string hexToBytes(const string& hex) {
    string bytes;
    // loop through hex string 2 char at a time
    for(size_t i = 0; i < hex.length(); i += 2) {
        // get 2 character substring
        string byteStr = hex.substr(i, 2);
        // convert string to integer with base 16, (hexadecimal)
        char byte = (char)strtol(byteStr.c_str(), nullptr, 16);
        bytes += byte;
    }
    return bytes;
}
