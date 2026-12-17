import os
import sys
import time
import pexpect

DB_FILE = "RoomReservation.dat"

def send(child, text, delay=0.08):
    child.send(text)
    time.sleep(delay)

def sendEnter(child, delay=0.12):
    child.send("\r")
    time.sleep(delay)

def waitFor(child, pattern, label):
    try:
        child.expect(pattern, timeout=5)
        print(f"  [PASS] {label}")
    except (pexpect.TIMEOUT, pexpect.EOF) as err:
        print(f"\n  [FAIL] {label}")
        print("--- LAST OUTPUT ---")
        print(child.before)
        raise err

def spawnApp():
    return pexpect.spawn("./room_reservation", encoding="utf-8", timeout=5, dimensions=(32, 110))

def runInteractiveTests():
    if os.path.exists(DB_FILE):
        os.remove(DB_FILE)

    print("=== Phase 1: Admin Flow ===")
    child = spawnApp()
    # Uncomment to see raw terminal output in GitHub Actions logs:
    # child.logfile_read = sys.stdout

    waitFor(child, "SYSTEM LOGIN", "Login screen rendered")
    send(child, "superstaff")
    sendEnter(child)
    waitFor(child, "Password", "Password prompt shown")
    send(child, "iamthesuperstaff123")
    sendEnter(child)
    waitFor(child, "SYSTEM SETTINGS", "Admin dashboard loaded")

    # Fresh DB starts on Tab [2] Floors -> Add Floor 1 with 3 rooms @ 200/hr
    send(child, "a")
    waitFor(child, "Room Count", "Add Floor wizard started")
    send(child, "\x7f")  # backspace default '1'
    send(child, "3")
    sendEnter(child)
    waitFor(child, "Default Rate", "Add Floor rate prompt shown")
    send(child, "200")
    sendEnter(child)
    waitFor(child, "Floor  1:  3 rooms", "Floor 1 created with 3 rooms")

    # Switch to Tab [1] Rooms & Rates -> Add Room 4 @ 300/hr
    send(child, "1")
    waitFor(child, "Floor 1", "Rooms & Rates tab loaded")
    send(child, "a")
    waitFor(child, "New Room \\[4\\] Hourly Rate", "Add Room 4 prompt shown")
    send(child, "300")
    sendEnter(child)
    waitFor(child, "300/hr", "Room 4 added at 300/hr")

    # Edit Room 4 rate -> 350/hr
    sendEnter(child)
    waitFor(child, "New Hourly Rate", "Edit Rate prompt shown")
    for _ in range(3):
        send(child, "\x7f", 0.03)
    send(child, "350")
    sendEnter(child)
    waitFor(child, "350/hr", "Room 4 rate updated to 350/hr")

    # Switch to Tab [3] Staff Accounts -> Add teststaff
    send(child, "3")
    waitFor(child, "Staff Accounts", "Staff Accounts tab loaded")
    send(child, "a")
    waitFor(child, "Full Name", "Add Staff Name prompt shown")
    send(child, "Test Staff")
    sendEnter(child)
    waitFor(child, "Username", "Add Staff Username prompt shown")
    send(child, "teststaff")
    sendEnter(child)
    waitFor(child, "Password", "Add Staff Password prompt shown")
    send(child, "pass123")
    sendEnter(child)
    waitFor(child, "@teststaff", "New staff account saved and listed")

    # Switch to Tab [4] Logs -> verify admin log exists
    send(child, "4")
    waitFor(child, "Added Staff Test Staff", "Admin action log recorded")

    # Quit Admin session
    send(child, "q")
    waitFor(child, "Close Program\\?", "Quit confirmation shown")
    send(child, "y")
    child.expect(pexpect.EOF)
    child.close()
    assert child.exitstatus == 0, f"Admin exit code was {child.exitstatus}"
    print("  [PASS] Admin exited cleanly")

    print("\n=== Phase 2: Staff Flow ===")
    child = spawnApp()
    waitFor(child, "SYSTEM LOGIN", "Login screen rendered (staff)")
    send(child, "teststaff")
    sendEnter(child)
    waitFor(child, "Password", "Password prompt shown (staff)")
    send(child, "pass123")
    sendEnter(child)
    waitFor(child, "Test Staff \\(Staff\\)", "Staff front-desk view loaded")

    # Occupy Floor 1 Room 1
    sendEnter(child)
    waitFor(child, "Guest Name", "Check-in Guest Name prompt shown")
    send(child, "Juan Dela Cruz")
    sendEnter(child)
    waitFor(child, "Contact No", "Check-in Contact No prompt shown")
    send(child, "09171234567")
    sendEnter(child)
    waitFor(child, "Stay Time", "Check-in Stay Time prompt shown")
    send(child, "2h")
    sendEnter(child)
    waitFor(child, "Juan Dela Cruz", "Room 1 occupied by Juan Dela Cruz")

    # Update Stay (+1h)
    sendEnter(child)
    waitFor(child, "Update Stay", "Update Stay prompt shown")
    sendEnter(child)  # keep existing contact
    waitFor(child, "Add Stay Time", "Add Stay Time prompt shown")
    send(child, "1h")
    sendEnter(child)
    waitFor(child, "Juan Dela Cruz", "Room 1 stay updated")

    # Check Out / Unoccupy Room 1
    send(child, "d")
    waitFor(child, "Confirm Unoccupy Room", "Check-out confirmation shown")
    send(child, "y")
    waitFor(child, "Available", "Room 1 checked out and available again")

    # Verify Staff Logs (via hidden L hotkey)
    send(child, "l")
    waitFor(child, "Check Out F1 R1", "Staff log recorded Check Out")
    send(child, "\x1b")
    waitFor(child, "Test Staff \\(Staff\\)", "Returned to room grid from logs")

    # Quit Staff session
    send(child, "q")
    waitFor(child, "Close Program\\?", "Staff quit confirmation shown")
    send(child, "y")
    child.expect(pexpect.EOF)
    child.close()
    assert child.exitstatus == 0, f"Staff exit code was {child.exitstatus}"
    print("  [PASS] Staff exited cleanly")

    # Clean up test database
    if os.path.exists(DB_FILE):
        os.remove(DB_FILE)
    print("\nALL INTERACTIVE TESTS PASSED!")

if __name__ == "__main__":
    runInteractiveTests()