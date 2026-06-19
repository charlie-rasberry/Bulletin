create database if not exists blogsitedb
	CHARACTER SET utf8mb4
	COLLATE utf8mb4_unicode_ci;
use blogsitedb;

create table users (
	id int auto_increment primary key,
	username varchar(24) character set utf8mb4 collate utf8mb4_unicode_ci not null unique,
	password_hash varchar(64) not null,
	salt varchar(32) not null,
	isadmin bool not null default false,
	email varchar(100) character set utf8mb4 collate utf8mb4_unicode_ci not null,
	account_created_at timestamp default current_timestamp
);

create table sessions (
	id char(128) primary key,
    	user_id int not null,	
	foreign key (user_id) references users(id),

	session_created_at timestamp default current_timestamp,
	session_expires_at timestamp not null
);

create table otp (
	id int auto_increment primary key,
	user_id int not null,
	foreign key (user_id) references users(id),

	code varchar(6) not null,
	auth_token varchar(64) not null,
	otp_created_at timestamp default current_timestamp,
	otp_expires_at timestamp not null
);

create table posts (
	id int auto_increment primary key,
	user_id int not null,
	foreign key (user_id) references users(id),

	title varchar(255) character set utf8mb4 collate utf8mb4_unicode_ci not null,
	description text character set utf8mb4 collate utf8mb4_unicode_ci not null,
	post_created_at timestamp default current_timestamp
);
-- unique post_id avoids duplication on vote
create table ratings (
	id int auto_increment primary key,
	post_id int not null unique,
	foreign key (post_id) references posts(id),

	up_rating int default 0,
	down_rating int default 0
);

create table votes (
	vote_id int auto_increment primary key,
	user_id int not null,
	post_id int not null,
	foreign key (user_id) references users(id),
 	foreign key (post_id) references posts(id),

	vote_type enum('up', 'down') not null,
	vote_created_at timestamp default current_timestamp,
	unique(user_id, post_id)
);



