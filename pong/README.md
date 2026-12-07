Hardware Connections:

8, 9, 10, 11, 13 (rainbow, white at the end)
button: 2
pot: A1

to do: 
- host paddle initializes wrong 
- client pause doesn't work
- eating the line/score
- unpause starts blank
- game over first press the menu doesn't work
- doesn't display You Won to client
- host can't move paddle in serve (doesn't get drawn)
- sound
- reconnecting doesn't do anything

test client instructions:
1. flash the host onto a board
2. open the serial monitor on your computer
3. select wifi mode
4. connect to the pong_host wifi network on your computer
5. in the terminal, navigate to the folder containing this README and test_client.py
6. in that terminal, run "py test_client.py"
7. now you can control the client: p to pause, w to move the paddle up, s to move the paddle down