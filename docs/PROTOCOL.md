# How the messages look

Every message is one line of text that ends with `\n`. TCP can join two
messages together or cut one in half, so `recv_line()` reads until it
finds the `\n`. Lines longer than 1024 characters are cut.

## Logging in

```
client                                   server
  |  ----- LOGIN toiba Toiba1234567 ---->  |   is toiba in users.txt?
  |                                        |   hash(password) == saved hash?
  |  <---- OK --------------------------   |
  |  <---- Online: raya toiba ----------   |
  |  <---- --- last messages --- -------   |
  |  <---- raya: hi --------------------   |
  |  <---- --------------------- -------   |
```

If something is wrong the server sends `ERROR: <reason>` instead of `OK`
and closes the connection: `unknown user`, `wrong password`,
`you are already logged in`, `wrong login message` or `the chat is full`.

## After logging in

The client sends what the user types, the server decides what to do:

| The client sends | The server |
|---|---|
| `hello` | sends `toiba: hello` to the others and saves it |
| `/who` | answers `Online: raya toiba` |
| `/history` | answers with the last 10 messages |
| `/quit` | closes the connection |
| `/file toiba notes.txt` | passes it on to the others |
| `/data <one line of the file>` | passes it on to the others |
| `/endfile` | passes it on to the others |
| anything else starting with `/` | answers `Unknown command, type /help` |

The server also sends `*** toiba joined the chat` and
`*** toiba left the chat` to everyone.

The client prints every line it receives, except the `/file`, `/data` and
`/endfile` lines, which it writes into `received_<name>`.
