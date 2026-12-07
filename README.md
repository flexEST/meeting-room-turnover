# Meeting Room Turnover

Audit a single day of room bookings against setup and cleanup buffers,
closures, and staffed hours. Reports exact conflict intervals and the
earliest opening for a new meeting in every declared room. Read-only,
offline, and no calendar account required.

```sh
c++ -O2 -Wall -Wextra -std=c++17 turnover.cpp -o meeting-room-turnover
./meeting-room-turnover examples/studio.txt 08:30 17:00 10:00 30 10
sh test.sh
```

In this demo the workshop's cleanup overlaps the next meeting's setup by
five minutes in studio A. Studio B reports the three-minute overlap with its
inventory closure. The first available 30-minute slot with a 10-minute room
reset starts at 11:00 in both studios. The demo's expected exit status is 1.

## Input

Whitespace-separated rows, in any order after each room's declaration:

```
room ROOM
booking ROOM BOOKING_ID START END SETUP_MIN CLEANUP_MIN
closure ROOM CLOSURE_ID START END
```

Use local, zero-padded `HH:MM` times (24:00 is a valid day end).
Blocks are half-open: a block ending at 10:00 and one starting at 10:00
do not overlap. Booking occupancy runs from start minus setup to end plus
cleanup. Closures can overlap each other without generating a conflict.
IDs contain 1–80 ASCII letters, digits, periods, hyphens, or underscores;
block IDs are unique per room. Empty lines and lines starting with `#`
are ignored. Max 2,000 data rows per run.

The CLI arguments after the file are staffed opening and closing times,
the earliest acceptable start, the proposed meeting's duration, and the
required minutes of cleanup **after** the proposed meeting. Use a duration
that includes any setup for the proposed meeting. Gap search treats all
occupied intervals as blocking, including conflicting bookings. A room
with no fitting gap is labeled `none`. Bookings and buffers may extend
outside staffed hours, but must remain within the single day. The tool
doesn't model dates, time zones, or recurring meetings.

Exit 0 means no existing conflict, 1 means existing conflicts (including
out-of-hours bookings), and 2 means invalid input. Missing availability
alone is not an existing conflict.

MIT licensed.
