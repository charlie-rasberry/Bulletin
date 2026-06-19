# Makefile
CXX = g++
CXXFLAGS = -Wall -std=c++11 -I./include
LDFLAGS = -L/lib -L/usr/lib/x86_64-linux-gnu
LIBS = -lmariadbcpp -lcgicc -lcrypto

all: manage.cgi view_posts.cgi login.cgi logout.cgi create_post.cgi vote.cgi edit.cgi copy-css 

view_posts.cgi: src/view_posts.cpp src/session.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

login.cgi: src/login.cpp src/session.cpp src/password_helper.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

test_db: test_db.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) -lmariadbcpp

logout.cgi: src/logout.cpp src/session.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

create_post.cgi: src/create_post.cpp src/session.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

vote.cgi: src/vote.cpp src/session.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

edit.cgi: src/edit.cpp src/session.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

manage.cgi: src/manage.cpp src/session.cpp src/password_helper.cpp src/web.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LIBS)

copy-css:
	sudo mkdir -p /var/www/html/css
	sudo cp css/style.css /var/www/html/css/style.css
	sudo chown www-data:www-data /var/www/html/css/style.css
	sudo chmod 644 /var/www/html/css/style.css

clean:
	rm -f *.cgi test_db

install:
	sudo cp *.cgi /usr/lib/cgi-bin/
	sudo chmod 755 /usr/lib/cgi-bin/*.cgi
	sudo mkdir -p /var/www/html/css
	sudo cp css/style.css /var/www/html/css/style.css
	sudo chown www-data:www-data /var/www/html/css/style.css
	sudo chmod 644 /var/www/html/css/style.css
	sudo mkdir -p /var/www/html/templates
	sudo cp static/*.html /var/www/html/templates/
	sudo chmod 644 /var/www/html/templates/*.html
