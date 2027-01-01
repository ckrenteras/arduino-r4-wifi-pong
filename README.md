# WiFi Pong

Two-player Pong on a pair of Arduino UNO R4 WiFi boards. Each player has their own screen, paddle knob, button, and speaker, and the boards talk directly to each other over WiFi.

One board (the **host**) creates the network and runs the game. The other (the **client**) sends its player's input and draws the same match on its own screen. There is also a local mode, where both players share the host board.

Built as a team project for CSCI 1600 at Brown University by Annika Baking, Jacqueline Casale, Constantine Krenteras, and Jacob Matten. This is my copy of our team repository, with the original commit history. The [project report](pong/docs/report/Project_Report.pdf) has the full requirements, diagrams, and transition table.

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

<p align="center">
  <img src="pong/docs/media/architecture_diagram.png" width="720" alt="Architecture diagram. Each controller reads a potentiometer and a button. The host and client controllers exchange game state and client input through the WiFi module, and both use the display and sound modules. Only the host connects to the physics module.">
  <br>
  <em>System architecture in WiFi mode. Arrows show the data passed between modules.</em>
</p>

- **Host only:** the physics module handles ball movement, collisions, and ball speed. The client reads only its own paddle position, sends it to the host, and gets everything else back.
- **Shared code:** the display and sound modules appear once in the diagram, but each board runs its own copy to drive its own screen and speaker.
- **Local mode:** the client and WiFi module are not used. Both potentiometers connect to the host, and its button is shared.

| Packet | Direction | Size | Contents |
| --- | --- | --- | --- |
| `ClientPacket` | client to host | 4 bytes | sequence number, paddle position, button |
| `HostPacket` | host to client | 15 bytes | sequence number, game state, speed, scores, paddle and ball positions, sound, winner, redraw flag |

Two decisions made the game fast enough to play:

- **Send state, not frames.** We first planned to send finished frames to the client, which took far too long. Sending the game state and letting each board draw its own screen fixed that.
- **Redraw only what changed.** Clearing the whole screen every frame was too slow, so during play we erase and redraw only the parts that moved.

UDP can drop or reorder packets, so each one carries a sequence number. The receiver reads everything waiting, ignores anything older than what it has already seen, and uses the newest. If nothing arrives for 2 seconds, the board treats the connection as lost.

### Host state machine

<p align="center">
  <img src="pong/docs/media/host_fsm.png" alt="Host state machine with ten numbered states, from 0 INIT to 9 RECONNECTING. The table below lists every state and its transitions.">
  <br>
  <em>Host state machine. Self-transitions are drawn only when they produce an output, such as redrawing the screen.</em>
</p>

The host's state machine controls the flow of the game, while the physics module handles the ball and paddles. Each state is left as follows:

| State | Next state |
| --- | --- |
| 0: `INIT` | `MODE_SELECT` immediately |
| 1: `MODE_SELECT` | `WAIT_CONNECT` (WiFi) or `MENU` (local) on the host's button |
| 2: `WAIT_CONNECT` | `MENU` when a client packet arrives<br>`MODE_SELECT` on the host's button, or if the network fails to start |
| 3: `MENU` | `SERVE` on the host's button<br>`WAIT_CONNECT` if the client times out |
| 4: `SERVE` | `PLAYING` after 2 seconds<br>`PAUSED` on either button<br>`RECONNECTING` if the client times out |
| 5: `PLAYING` | `SCORE` when a point ends<br>`PAUSED` on either button<br>`RECONNECTING` if the client times out |
| 6: `SCORE` | `GAME_OVER` if a player has 7 points, otherwise `SERVE` |
| 7: `GAME_OVER` | `MENU` on the host's button |
| 8: `PAUSED` | `SERVE` or `PLAYING`, whichever was paused, on either button<br>`RECONNECTING` if the client times out |
| 9: `RECONNECTING` | `SERVE`, `PLAYING`, or `PAUSED`, whichever was interrupted, when a client packet arrives<br>`MODE_SELECT` on the host's button |

Reading the diagram:

- **Paired arrows** are separate transitions with different causes or outputs. `WAIT_CONNECT` returns to `MODE_SELECT` either because the network failed or because the host pressed the button, and `SCORE` leads to `GAME_OVER` with either a win or a loss.
- **Timeouts** apply only in WiFi mode, after 2 seconds without a client packet.
- **Resuming** works because the host stores which state it was in before a pause or a lost connection.

Section 5 of the [project report](pong/docs/report/Project_Report.pdf) has the full transition table, with the exact guard, outputs, and variable updates for each arrow.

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
└── docs/
    ├── media/          diagrams used in this README
    └── report/         project report and demo slide
```

## License

[MIT](LICENSE)
