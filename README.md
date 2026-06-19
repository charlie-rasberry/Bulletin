# Blog Site (C++ CGI)

A minimal multi-user blog built as C++ CGI binaries over a MariaDB database.
Users log in with password + a one time pass code for 2FA, create/edit their own posts, and up/downvote posts. Admins also get a separate user-management panel. The site is style deliberately as a retro/minimal "old web" look, while demonstrating secure principles.

> Part of University coursework. Kept here as an exercise in authentication, sessions,
> and server-side rendering in C++ - and to demonstrate security trade-offs
> involved (see the security notes below).

![Bulletin Board — post list](docs/posts.png)

## Features

- **Authentication with 2FA** - password check issues a 6-digit one-time passcode tied to a single-use auth token; creates the session on input of a valid code.
- **Server-side sessions** - random token stored in the DB with a one-hour expiry, set as an HttpOnly cookie; logout deletes the session and clears the cookie.
- **Posts** - logged-in users can create posts and edit only their own, with checks ran on the serverside.
- **Voting** - up/down-votes with the ability to change or undo a vote; rating totals kept in a separate table.
- **Admin panel** - protected (`isadmin`) page to create users and list existing accounts.
- **Output escaping** - whitelist-based HTML escaping helper to mitigate XSS.

## Stack & layout

- **Language:** C++11
- **Web layer:** [cgicc](https://www.gnu.org/software/cgicc/) CGI binaries, one per endpoint
  (`login`, `logout`, `view_posts`, `create_post`, `edit`, `vote`, `manage`)
- **Database:** MariaDB via `mariadb-connector-cpp`
- **Crypto:** OpenSSL (`libcrypto`) for SHA-256
- **Server:** Apache `cgi-bin`, static templates and CSS served from `/var/www/html`

Each endpoint is its own executable sharing common code: `session` (token create/validate/delete),
`password_helper` (hashing, salt, OTP, token generation), `web` (connection check, static page
handler, redirect), and `common` (cookie read, HTML escaping).

### Schema

`users`, `sessions`, `otp`, `posts`, `ratings` (one row per post, unique `post_id`), and
`votes` (unique on `user_id, post_id` so a user votes once per post). See `schema.sql`.

## Build & run

Requires `libcgicc`, `mariadb-connector-cpp`, and `libssl`/`libcrypto` dev packages, plus a
running MariaDB instance loaded with `schema.sql`.

Database credentials are read from the environment (see `connection.h`) - nothing is hardcoded.
Set them wherever the CGI binaries run:

```bash
export DB_HOST=127.0.0.1
export DB_PORT=3306
export DB_NAME=blogsitedb
export DB_USER=your_user
export DB_PASSWORD=your_password
```

Build and install:

```bash
make            # builds all .cgi binaries and copies the stylesheet
make install    # copies binaries to /usr/lib/cgi-bin and templates/css into /var/www/html
```

### Security notes

Here is what is handled or deliberately left as a known weakness:

**Handled**

- All user input goes through prepared statements - SQL injection is mitigated.
- Session cookies are `HttpOnly`.
- Passwords are stored hashed with a unique per-user salt.
- Login error is general and does not reveal whether a username exists.
- Rendered text fields are passed through a whitelist HTML-escaping helper.

**Known weaknesses / **must changes** before running live**

- **Password hashing uses SHA-256**,fast but not enough for passwords - use bcrypt or similar stronger methods.
- **Token, OTP, and salt generation use `rand()`**, not cryptographically secure - use OpenSSL `RAND_bytes`.
- **No CSRF protection** for the forms listed (vote, create, edit, manage). Issue and verify per-form CSRF tokens to mititgate.
- **Output escaping is applied inconsistently** - admin panel`username`/`email` is unescaped. Encoding should be centralised at the render
  layer so it can't be skipped.
- **Cookies lack `Secure` and `SameSite` attributes.**
- **`checkConnection()`'s return value is ignored** in several handlers, so a failed connection is dereferenced rather than handled.
- **Manual `new`/`delete` throughout** - connections and statements leak on exception paths use of smart pointers would fix this.
