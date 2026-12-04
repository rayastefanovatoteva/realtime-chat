#!/usr/bin/env bash
#
# End-to-end test: adds two users, starts the server and two clients,
# "types" into the clients and checks what everyone printed.
#
# Usage: integration_test.sh <server> <client> <adduser>

SERVER=$(realpath "$1")
CLIENT=$(realpath "$2")
ADDUSER=$(realpath "$3")
PORT=$((20000 + RANDOM % 20000))
TMP=$(mktemp -d)
FAILURES=0

check() {   # check <file> <text that must be in it>
    if grep -qF -- "$2" "$1"; then
        echo "  ok:   $1 contains '$2'"
    else
        echo "  FAIL: $1 does not contain '$2'"
        FAILURES=$((FAILURES + 1))
    fi
}

cd "$TMP" || exit 1

echo "== users"
printf 'Raya12345678\n' | "$ADDUSER" raya > adduser.txt
printf 'Toiba1234567\n' | "$ADDUSER" toiba >> adduser.txt
printf 'weak\n' | "$ADDUSER" mallory >> adduser.txt
printf 'Raya12345678\n' | "$ADDUSER" raya >> adduser.txt
check adduser.txt "User raya registered!"
check adduser.txt "Invalid password"
check adduser.txt "raya is already registered"
printf 'first line\nsecond line\twith a tab\n' > notes.txt

echo "== chat on port $PORT"
"$SERVER" "$PORT" < /dev/null > server.txt 2>&1 &
SERVER_PID=$!
sleep 1

( echo "Toiba1234567"
  sleep 1.5
  echo "hello from toiba"
  echo "/who"
  sleep 2.5
  echo "/quit" ) | "$CLIENT" toiba 127.0.0.1 "$PORT" > toiba.txt 2>&1 &
TOIBA_PID=$!
sleep 0.5

( echo "Raya12345678"
  sleep 1.5
  echo "hi from raya"
  echo "/send notes.txt"
  echo "/hello"
  sleep 1
  echo "/history"
  sleep 1.5
  echo "/quit" ) | "$CLIENT" raya 127.0.0.1 "$PORT" > raya.txt 2>&1

wait "$TOIBA_PID"

echo "== wrong logins and arguments"
echo "Wrong1234567" | "$CLIENT" toiba 127.0.0.1 "$PORT" > wrong.txt 2>&1
echo "Mallory12345" | "$CLIENT" mallory 127.0.0.1 "$PORT" > unknown.txt 2>&1
"$CLIENT" toiba 127.0.0.1 99999 < /dev/null > port.txt 2>&1
"$CLIENT" 'bad nick!' < /dev/null > nick.txt 2>&1

kill "$SERVER_PID"
wait "$SERVER_PID" 2> /dev/null

check server.txt "toiba logged in"
check server.txt "toiba: hello from toiba"
check toiba.txt "*** raya joined the chat"
check toiba.txt "raya: hi from raya"
check toiba.txt "File saved as received_notes.txt"
check toiba.txt "Online: toiba raya"
check raya.txt "toiba: hello from toiba"
check raya.txt "Unknown command"
check raya.txt "--- last messages ---"
check raya.txt "*** toiba left the chat"
check raya.txt "Disconnected from the server."
check wrong.txt "wrong password"
check unknown.txt "unknown user"
check port.txt "Invalid port"
check nick.txt "Usage"
check chat_history.txt "raya: hi from raya"

if cmp -s notes.txt received_notes.txt; then
    echo "  ok:   the received file is the same"
else
    echo "  FAIL: the received file is different"
    FAILURES=$((FAILURES + 1))
fi

if [ "$FAILURES" -ne 0 ]; then
    for f in server.txt toiba.txt raya.txt; do echo "---- $f"; cat "$f"; done
    echo "$FAILURES check(s) failed"
    rm -rf "$TMP"
    exit 1
fi

rm -rf "$TMP"
echo "all checks passed"
