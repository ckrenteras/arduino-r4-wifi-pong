# WiFi Pong

Two-player Pong on a pair of Arduino UNO R4 WiFi boards. Each player has their own screen, paddle knob, button, and speaker, and the boards talk directly to each other over WiFi.

One board (the **host**) creates the network and runs the game. The other (the **client**) sends its player's input and draws the same match on its own screen. There is also a local mode, where both players share the host board.

Built as a team project for CSCI 1600 at Brown University by Annika Baking, Jacqueline Casale, Constantine Krenteras, and Jacob Matten. This is my copy of our team repository, with the original commit history. The [project report](pong/report/Project_Report.pdf) has the full requirements, diagrams, and transition table.

## Features

- WiFi and local modes, with three speed settings
- Ball angle depends on where it hits the paddle, and the ball speeds up during long rallies
- Either player can pause or resume
- Automatic reconnection that returns to the same point in the match
- Sound effects driven by hardware timers and interrupts
- A watchdog timer that resets a board if its game loop hangs

## My contributions

- **Client state machine:** designed and wrote it, and helped integrate it with the host's.
- **Host state machine:** revised the code, state diagram, and transition table.
- **Testing:** turned the revised transition table into a suite covering each transition and branch of the host state machine, with a macro that runs every test and reports failures.
- **Networking:** wrote the initial host WiFi code that starts the network and sends the current game state.
- **Display:** helped debug the drawing functions, mainly on the client, to prevent dropped or overlapping frames.
- **Report and demo:** documented our testing approach, helped design the sequence diagrams, and contributed to the host state diagram, transition table, reflection, and demo flyer.

## How it works

The host handles the control of shared game information. A 200 Hz timer interrupt updates the ball and paddles, while the main loop runs at about 30 FPS to read input, step the state machine, draw, and send an update to the client.

| Packet | Direction | Size | Contents |
| --- | --- | --- | --- |
| `ClientPacket` | client to host | 4 bytes | sequence number, paddle position, button |
| `HostPacket` | host to client | 15 bytes | sequence number, game state, speed, scores, paddle and ball positions, sound, winner, redraw flag |

Two decisions made the game fast enough to play:

- **Send state, not frames.** We first planned to send finished frames to the client, which took far too long. Sending the game state and letting each board draw its own screen fixed that.
- **Redraw only what changed.** Clearing the whole screen every frame was too slow, so during play we erase and redraw only the parts that moved.

UDP can drop or reorder packets, so each one carries a sequence number. The receiver reads everything waiting, ignores anything older than what it has already seen, and uses the newest. If nothing arrives for 2 seconds, the board treats the connection as lost.

### Host state machine

```mermaid
stateDiagram-v2
    [*] --> MODE_SELECT
    MODE_SELECT --> WAIT_CONNECT: button, WiFi mode
    MODE_SELECT --> MENU: button, local mode
    WAIT_CONNECT --> MENU: client packet received
    WAIT_CONNECT --> MODE_SELECT: button, or network failed
    MENU --> WAIT_CONNECT: client timed out
    MENU --> SERVE: button

    state "Match in progress" as Match {
        SERVE --> PLAYING: 2 seconds
        SERVE --> PAUSED: either button
        PLAYING --> PAUSED: either button
        PAUSED --> SERVE: resume serve
        PAUSED --> PLAYING: resume play
    }

    PLAYING --> SCORE: ball out
    SCORE --> SERVE: nobody at 7
    SCORE --> GAME_OVER: a player has 7
    GAME_OVER --> MENU: button
    Match --> RECONNECTING: client timed out
    RECONNECTING --> Match: client packet, resume previous state
    RECONNECTING --> MODE_SELECT: host button
```

### Client state machine

```mermaid
stateDiagram-v2
    direction LR
    [*] --> C_MENU
    C_MENU --> C_CONNECTING: button
    C_CONNECTING --> C_MENU: could not join network
    C_CONNECTING --> C_LISTENING: host packet received
    C_LISTENING --> C_CONNECTING: host timed out
```

While listening, the client draws whatever state the host reports.

## Hardware

Gameplay requires two sets of the following, one per player:

- Arduino UNO R4 WiFi
- 160x128 ST7735 TFT display (SPI)
- Potentiometer
- Push button
- Small speaker

Both boards are wired identically:

| Part | Arduino pin |
| --- | --- |
| Display chip select (CS) | 10 |
| Display reset (RST) | 9 |
| Display data/command (DC) | 8 |
| Display data in (MOSI) | 11 |
| Display clock (SCK) | 13 |
| Button, other leg to GND | 2 |
| Potentiometer, middle pin | A1 |
| Speaker | 4 |

For local mode, connect a second potentiometer to **A2** on the host. Power and ground depend on your display module, so check its datasheet.

## Setup

1. Install [VS Code](https://code.visualstudio.com/) and the [PlatformIO extension](https://platformio.org/install/ide?install=vscode).
2. Clone this repo and open the `pong` folder in PlatformIO.
3. Create `pong/include/secrets.h` with a password for the network the host will create. Git ignores this file, and both boards must use the same password. It needs at least 8 characters.

   ```cpp
   #pragma once
   static constexpr char WIFI_PASSWORD[] = "choose-a-password";
   ```

   The network name, `pong_host`, is set in `pong/lib/protocol/protocol.h`.

4. Connect one board at a time and upload its firmware, either from the PlatformIO sidebar or from a terminal in the `pong` folder:

   ```bash
   pio run -e host -t upload     # first board
   pio run -e client -t upload   # second board
   ```

## How to play

1. On the host, turn the knob to choose **WiFi** or **Local**, then press the button.
2. In WiFi mode, press the client's button to join.
3. On the host, turn the knob to choose a speed, then press the button to start.
4. Turn your knob to move your paddle. Press either button to pause or resume.
5. The first player to 7 points wins. Press the host's button to play again.

If the connection drops, the match picks up where it left off once the client is back. Pressing the host's button while it is reconnecting returns to the mode menu.

## Testing

The test suite runs on an Arduino and covers the host state machine:

- **45 unit tests** covering its transitions and branches
- **3 sequence tests** that follow the report's scenarios: finishing a match, connecting, and losing the connection

In the test build, drawing, sound, and WiFi functions are replaced with stubs that log their calls. Each test sets a starting state and inputs, runs one step, and checks the next state, the variables, and the exact order of calls.

To run it, upload the test build to a board and open the serial monitor:

```bash
pio run -e host_test -t upload -t monitor
```

Each test prints `PASS` or `FAIL`, followed by an overall result.

We also used [`test_client.py`](pong/test_client.py), a mock client that runs on a laptop, to test the host before the Arduino client was ready. It is Windows-only and predates the final `HostPacket` format, so it can still send input but does not show the host's state. Steps are in [`pong/README.md`](pong/README.md).

## Project structure

```text
pong/
├── platformio.ini      build settings for host, client, and host_test
├── test_client.py      mock client for a laptop
├── include/            secrets.h goes here
├── lib/
│   ├── display/        drawing functions, shared by both boards
│   ├── protocol/       packet formats, game states, and shared constants
│   ├── sound/          sound effects
│   └── watchdog/       watchdog timer
├── src/
│   ├── host/           game state machine, physics, and access point
│   └── client/         client state machine and connection
├── test/               host state machine tests
└── report/             project report and demo slide
```

## License

[MIT](LICENSE)
