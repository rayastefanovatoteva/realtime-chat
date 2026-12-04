# Demo plan (recorded video)

Three terminals, big font.

**Before recording**

```bash
cmake -S . -B build && cmake --build build
ctest --test-dir build                 # all green
rm -f users.txt chat_history.txt
echo "hello from our chat" > notes.txt
```

1. **Users (30 s)**: `./build/src/adduser raya` with a weak password (refused,
   shows the rules), then a good one. Same for toiba. `cat users.txt`: only
   hashes, no passwords.
2. **Login (30 s)**: start `./build/src/server`, then `./build/src/client raya`
   and `./build/src/client toiba`. Show a wrong password once.
3. **Chat (40 s)**: write in both windows, `/who`.
4. **File and history (40 s)**: `/send notes.txt` from raya, `cat received_notes.txt`.
   Quit toiba and log in again: the last messages are shown. `/history`.
5. **Safety (20 s)**: log in as raya a second time (refused), unknown user.
6. **Code (rest)**: show `server.c` steps 1-6 and `client_thread()`,
   `client.c` steps 1-7 and `receive_messages()`, the mutex, `common.c` checks.
