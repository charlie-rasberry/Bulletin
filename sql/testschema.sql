-- seed.sql - demo data for development
--
-- All demo accounts share the password: password123
-- These are throwaway local accounts only - not real credentials.

use blogsitedb;

-- Reset so the seeded IDs below are deterministic (posts reference users by id).
SET FOREIGN_KEY_CHECKS = 0;
TRUNCATE votes;
TRUNCATE ratings;
TRUNCATE posts;
TRUNCATE otp;
TRUNCATE sessions;
TRUNCATE users;
SET FOREIGN_KEY_CHECKS = 1;

-- Users (id 1..4 in this order). charlie is an admin; the rest are regular users.
-- Hashes are real: SHA-256 of (password + salt), salt stored as hex - matches the login path.
insert into users (username, password_hash, salt, isadmin, email) values
('charlie', 'a7c9aae0b1e5f4636d91d7bc847b408fd33fa4ee6a540428a1d6dd4c1d930d03', '8332ac5cb398335394f5bcb0ce716c3b', TRUE,  'charlie@example.com'),
('alice',   '529c41d63c26e4626ac4ff80987ba24d359d21224040c0b8a4f7b207b5059992', '79efb619a4628900877daa196584a009', FALSE, 'alice@example.com'),
('ben',     '3464680e4142eb9e9cf275f73fb54e3ed8c3bdbe9fb5ae2333d1ef433f258e23', '7b3318fdb0f4dbc10b2e288bdd68270f', FALSE, 'ben@example.com'),
('dana',    '8f6e1594b6c938cca83588ba4c43c115b222289ebe9d11bbf0a6664e15515a8d', 'a917344a5a6b6a2a674adeec7ff69d52', FALSE, 'dana@example.com');

-- Sample posts (id 1..5).
insert into posts (user_id, title, description) values
(1, 'Getting Started',            'A short walkthrough of posting, editing, and voting on the site.'),
(2, 'Building a CGI App in C++',  'Notes on wiring cgicc up to MariaDB and serving pages without a framework.'),
(3, 'In Praise of the Old Web',   'Minimal pages, fast loads, and a bit of retro styling go a long way.'),
(4, 'Weekend Project Roundup',    'A few small things worth building when you have an afternoon spare.'),
(1, 'Notes on Two-Factor Login',  'How the one-time passcode flow works here and what I would harden next.');

-- Pre-seeded rating totals so that it looks alive to begin with.
-- (Aggregate counts only; the votes table starts empty.)
insert into ratings (post_id, up_rating, down_rating) values
(1, 12, 1),
(2, 8,  0),
(3, 23, 4),
(4, 5,  2),
(5, 17, 3);
