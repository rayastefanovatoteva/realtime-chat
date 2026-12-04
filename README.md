# Real-time Chat in C

A group chat for the terminal. One person runs the **server**, and up to
10 people connect to it with the **client**, on the same laptop or on
laptops on the same Wi-Fi. What one person writes appears straight away
on everyone else's screen.

It is built on the TCP echo server and client from our network labs and
on the threads labs: the server gives every client its own thread, and
the client has two threads (one reads the keyboard, one prints what
arrives).

```
Password:
Logged in! Type /help to see the commands.
Online: raya toiba
--- last messages ---
raya: is this working?
---------------------
yes it works!
raya: great :)
*** raya left the chat
```

## Features

- **Group chat** for up to 10 users at the same time (one thread per
  client, the list of clients is protected with a mutex).
- **Login**: only users saved in `users.txt` can join. The file keeps the
  nickname and a hash of the password, never the password itself.
  Passwords follow the rules from the User Registration lab
  (10-20 characters, an uppercase letter, a lowercase letter and a digit).
- **Last 10 messages**: shown when you join and with `/history`. They are
  also saved in `chat_history.txt`, so they are still there after a restart.
- **Send text files** with `/send`, saved as `received_<name>`.
- **Safety checks**: wrong password, unknown user, the same user logged in
  twice and a full chat are refused; nicknames and file names are checked
  (so nobody can send a file called `../../something`); control characters
  are removed from messages; too long lines are cut.

## Build

You need a C compiler, CMake and Git (or use `conda env create -f environment.yml`).

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/src/adduser raya          # once per user, asks for a password
./build/src/adduser toiba
./build/src/server                # terminal 1
./build/src/client raya           # terminal 2
./build/src/client toiba          # terminal 3
```

On another laptop on the same Wi-Fi: `./build/src/client toiba <server ip>`
(find the IP of the server laptop with `ipconfig getifaddr en0` on a Mac).
The default port is 6000 (5000 is used by AirPlay on macOS). Another port:
`./build/src/server 7000` and `./build/src/client toiba 127.0.0.1 7000`.

Start the server and `adduser` in the same folder, because that is where
`users.txt` and `chat_history.txt` are.

### Commands

| Type | What happens |
|---|---|
| `hello!` | sends a message to everyone |
| `/who` | who is online |
| `/history` | the last 10 messages |
| `/send notes.txt` | sends a text file to everyone |
| `/help` | the list of commands |
| `/quit` | leave (Ctrl+D also works) |

Stop the server with Ctrl+C.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

- `tests/test_common.cpp` (GoogleTest): sending and receiving lines, the
  nickname, password and file name checks, removing control characters
  and finding users in `users.txt`.
- `tests/integration_test.sh`: registers two users, starts a real server
  and two clients, chats, sends a file, tries a wrong password and an
  unknown user, and checks what everyone printed.

GitHub Actions runs everything on Linux and macOS on every push, also with
the sanitizers (`-DENABLE_SANITIZERS=ON`) and cppcheck (`-DENABLE_CPPCHECK=ON`).

## Files

```
include/common.h   constants and shared functions
src/common.c       send/receive a line, the checks, the password hash, users.txt
src/server.c       the server: steps 1-6 like the echo server + one thread per client
src/client.c       the client: steps 1-7 like the echo client + a receive thread
src/adduser.c      adds a user to users.txt
tests/             unit tests and the end-to-end test
docs/              how the messages look and the demo plan
```

## Known limitations

- Only text files can be sent, and if two people send a file at the same
  time the files get mixed.
- The password is visible while typing and travels as normal text, like
  all the messages (nothing is encrypted). The hash (djb2) is fine for a
  course project, not for real use.
- If a message arrives while you are typing, it is printed in the middle
  of your line; what you typed is not lost.
