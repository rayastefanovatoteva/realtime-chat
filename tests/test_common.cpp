// Unit tests for common.c
#include <gtest/gtest.h>

#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

extern "C" {
#include "common.h"
}

TEST(Common, SendAndReceiveLines)
{
    int s[2];
    char line[64];
    ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, s), 0);

    // two lines sent together must come out as two lines
    send_line(s[0], "MSG one\nMSG two\n");
    EXPECT_EQ(recv_line(s[1], line, sizeof(line)), 1);
    EXPECT_STREQ(line, "MSG one");
    EXPECT_EQ(recv_line(s[1], line, sizeof(line)), 1);
    EXPECT_STREQ(line, "MSG two");

    close(s[0]);
    EXPECT_EQ(recv_line(s[1], line, sizeof(line)), 0); // closed
    close(s[1]);
}

TEST(Common, TooLongLineIsCut)
{
    int s[2];
    char line[8];
    ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, s), 0);

    send_line(s[0], "MSG this is far too long\nBYE\n");
    EXPECT_EQ(recv_line(s[1], line, sizeof(line)), 1);
    EXPECT_STREQ(line, "MSG thi");
    EXPECT_EQ(recv_line(s[1], line, sizeof(line)), 1);
    EXPECT_STREQ(line, "BYE");

    close(s[0]);
    close(s[1]);
}

TEST(Common, Nicknames)
{
    EXPECT_TRUE(is_valid_nick("toiba"));
    EXPECT_TRUE(is_valid_nick("raya_t-2"));
    EXPECT_FALSE(is_valid_nick(""));
    EXPECT_FALSE(is_valid_nick("has space"));
    EXPECT_FALSE(is_valid_nick("seventeen_chars__"));
}

TEST(Common, Passwords)
{
    EXPECT_TRUE(is_valid_password("Raya12345678"));
    EXPECT_FALSE(is_valid_password("Short1"));                  // too short
    EXPECT_FALSE(is_valid_password("raya12345678"));            // no uppercase
    EXPECT_FALSE(is_valid_password("RAYA12345678"));            // no lowercase
    EXPECT_FALSE(is_valid_password("RayaRayaRaya"));            // no digit
    EXPECT_FALSE(is_valid_password("Raya123456789012345678")); // too long
    EXPECT_FALSE(is_valid_password("Raya 12345678"));          // space
}

TEST(Common, FileNames)
{
    EXPECT_TRUE(is_safe_file_name("notes.txt"));
    EXPECT_FALSE(is_safe_file_name("../secret"));
    EXPECT_FALSE(is_safe_file_name(".bashrc"));
    EXPECT_FALSE(is_safe_file_name("a/b"));
}

TEST(Common, CleanText)
{
    char text[] = "hi\x1b[2J there";
    clean_text(text);
    EXPECT_STREQ(text, "hi[2J there");
}

TEST(Common, UsersFile)
{
    unsigned long hash;
    FILE *file;

    remove(USERS_FILE);
    EXPECT_FALSE(find_user("toiba", &hash)); // no file yet

    // the same thing adduser does
    file = fopen(USERS_FILE, "w");
    fprintf(file, "toiba %lu\n", hash_password("Toiba1234567"));
    fprintf(file, "raya %lu\n", hash_password("Raya12345678"));
    fclose(file);

    EXPECT_TRUE(find_user("raya", &hash));
    EXPECT_EQ(hash, hash_password("Raya12345678"));
    EXPECT_NE(hash, hash_password("Wrong1234567"));
    EXPECT_FALSE(find_user("mallory", &hash));

    remove(USERS_FILE);
}
