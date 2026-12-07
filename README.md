# Railway Waiting List System (C++ DSA Capstone)

Waiting list = Queue implemented with a singly linked list (head + tail pointers).
Cancel a confirmed ticket -> WL/1 is promoted to the freed seat.

Build:  g++ -std=c++11 -O2 railway_wl.cpp -o railway_wl
Run:    ./railway_wl       (menu option 6 runs a demo)
Test:   ./railway_wl --test
data.txt is created when you choose Save & Exit.

| Operation | Time |
|-----------|------|
| Enqueue at tail / Dequeue at head | O(1) |
| Remove cancelled WL ticket | O(n) |
| WL position lookup | O(n) |
