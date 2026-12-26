# Battleships

The classic game of battleships for the terminal, written in C. Play against the computer, against a friend on the same
terminal, or over the network.

```
             ENEMY WATERS                          YOUR FLEET
    1  2  3  4  5  6  7  8  9 10         1  2  3  4  5  6  7  8  9 10
 A  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·      A  ■  ■  ■  ■  ·  ·  ·  o  ·  ·
 B  ·  ·  X  X  o  ·  ·  ·  ·  ·      B  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·
 C  ·  ·  ·  ·  ·  ·  ·  ·  ·  ·      C  ·  ·  X  ·  ·  ·  ■  ■  ■  ·
```

## Building and running

You need a C compiler, `make`, and a Unix-like system. The game was developed and tested on macOS.

```sh
make run
```

The boards are about 70 characters wide, so make sure that your terminal is wide enough. To play without colors, run
`NO_COLOR=1 ./battleships`.

## Rules

Each player has a 10x10 board that the other player can't see, and a fleet of 6 ships:

| Ship       | Size | Amount |
|------------|------|--------|
| Battleship | 4    | 1      |
| Cruiser    | 3    | 2      |
| Destroyer  | 2    | 3      |

1. Before the game starts, both players place their ships, horizontally or vertically.
2. Ships must be entirely on the board, and can't overlap or touch each other, not even diagonally.
3. The players take turns. In each turn you shoot at one point on the enemy's board, and find out if it was a hit or a
   miss. A hit doesn't give you another turn, and you can't shoot at the same point twice.
4. The game doesn't announce when a ship is sunk.
5. The first player to hit every part of all the enemy ships wins.

### Controls

| Input  | Meaning                                                          |
|--------|------------------------------------------------------------------|
| `B5 h` | Place a ship that starts at row B, column 5 and goes to the right |
| `B5 v` | Place a ship that starts at row B, column 5 and goes down         |
| `r`    | Place the whole fleet randomly                                   |
| `B5`   | Shoot at row B, column 5                                         |
| `q`    | Quit                                                             |

## Game modes

1. **Against the computer** - you shoot first. The computer shoots randomly until it hits something, and then goes after
   the rest of the ship. It doesn't cheat by looking at your ships.
2. **Two players on this terminal** - you share the keyboard. The screen is cleared between turns, so look away when the
   game tells the other player to get ready. This also clears the history (scrollback) of the terminal.
3. **Host a network game** - wait for another player to join. The host shoots first.
4. **Join a network game** - connect to a player that is hosting.

### Playing over the network

1. One player chooses to host, and picks a port (4242 by default).
2. The other player chooses to join, and enters the address of the host and the same port. If both terminals are on the
   same computer, press Enter to use the default address. Otherwise, the host can find their address on macOS with
   `ipconfig getifaddr en0`, or on Linux with `hostname -I`.

Your operating system may ask the host to allow incoming connections.

> **Warning**
> - **Anyone who can reach your computer on that port can join your game** while you are waiting for a player. There is no
>   password.
> - **The connection is not encrypted.** Play on a network that you trust, and don't open the port to the internet.
> - **The game trusts the other player.** Each side reports its own hits and misses, so someone with a modified version
>   of the game can cheat.

If the other player leaves, the game is over. If it happens during your turn, you will find out only after you shoot.

## License

This project is licensed under the GNU General Public License, version 2. See [LICENSE](LICENSE).
