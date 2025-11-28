Multithreading, Synchronization, Socket Programming & System Simulation Assignment

This project contains implementations of five independent systems programming questions, each focusing on Linux-based C and Assembly development. The solutions demonstrate concepts such as multithreading, synchronization, producer–consumer modeling, file handling, function pointers, and client-server communication using TCP sockets.

Question 1 – Embedded System Sensor Log Counter (Assembly)
Overview

This module simulates an embedded system that records sensor readings into a text log file. The provided Assembly program (sensor_counter.asm) reads the log file line by line and counts how many valid sensor readings appear.

How It Works

The program opens sensor_log.txt.

It reads the file contents into a buffer.

It counts every line that contains a non-empty sensor value.

Finally, it prints the total number of sensor readings.

How to Run
nasm -f elf64 sensor_counter.asm -o sensor_counter.o
ld sensor_counter.o -o sensor_counter
./sensor_counter

Expected Output

If your log file contains 5 valid readings, for example:

23
89

44
19


You will see:

Total sensor readings: 5

Notes

sensor_log.txt must exist in the same directory.

The program outputs nothing after the colon (:) if the file is empty or unreadable.

Question 2 – Salary Calculator Using Pointers & Functions (C)
Overview

This program reads an employee’s basic details and calculates their salary using:

pointers

custom salary calculation functions

dynamic memory handling

It also includes error handling and formatted output.

Features

Uses a structured Employee type.

Computes allowances, gross salary, and net salary.

Demonstrates pointer usage to pass values to functions.

Question 3 – Name Sorting Using Function Pointers & Bubble Sort (C)
Overview

This module loads a list of names and sorts them alphabetically using:

function pointers

bubble sort

Highlights

Sorting strategy is fully modular.

Function pointers allow choosing ascending or descending order.

Includes input validation and clean memory usage.

Question 4 – Barista & Waiter Multithreading Simulation (Producer–Consumer)
Overview

This simulation models the interaction between:

Barista (Producer thread)

Waiter (Consumer thread)

using mutex locks and condition variables to manage a shared drink queue.

Key Behaviors

Barista creates one drink every 4 seconds, but waits if the queue is full (max: 8).

Waiter serves one drink every 3 seconds, but waits if the queue is empty.

The queue size updates in real-time.

No race conditions occur due to proper synchronization.

Expected Console Output (Example)
[Barista] Prepared drink. Queue size: 1
[Waiter] Served drink. Queue size: 0
[Barista] Queue full, waiting...
[Waiter] Queue empty, waiting...

Question 5 – Real-Time Client–Server Online Exam System (Sockets)
Overview

This module implements a real-time online examination system using TCP sockets.
Up to 4 clients can connect to the server concurrently.

Server Features

Listens on port 5555.

Authenticates students using usernames (IDs).

Sends exam questions upon successful authentication.

Receives answers and returns immediate feedback:

Correct!

Incorrect

Maintains and broadcasts a list of active students.

Rejects unauthenticated clients.

Client Features

Prompts for username.

Displays exam question from server.

Sends answer and receives real-time feedback.

Displays session termination message on exit.

Concurrency

The server uses:

threads (pthread) or

I/O multiplexing (select)

to handle multiple students independently.

How to Run

Compile Server

gcc server.c -o server -pthread
./server


Compile Client

gcc client.c -o client
./client

Example Interaction

Server:

Client connected: S1234
Authenticated: S1234
Sent question to S1234
Received answer from S1234
Feedback: Correct!
Active students: [S1234]


Client:

Enter username: S1234
Authentication successful.
Question: What is 2 + 2?
Your answer: 4
Server: Correct!
Exam session ended. Thank you, S1234.
