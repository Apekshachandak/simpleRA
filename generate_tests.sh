#!/bin/bash

echo "Generating strong test cases..."

mkdir -p data

############################
# Test 1 — Shared Reads
############################

cat << EOF > data/schedule1.txt
BEGIN T1
BEGIN T2

READ T1 student 0
READ T2 student 0

COMMIT T1
COMMIT T2
EOF

############################
# Test 2 — Younger Dies
############################

cat << EOF > data/schedule2.txt
BEGIN T1
BEGIN T2

READ T1 student 0
WRITE T2 student 0

COMMIT T1
COMMIT T2
EOF

############################
# Test 3 — Older Waits
############################

cat << EOF > data/schedule3.txt
BEGIN T1
BEGIN T2

WRITE T2 student 0
WRITE T1 student 0

COMMIT T2
COMMIT T1
EOF

############################
# Test 4 — Lock Upgrade
############################

cat << EOF > data/schedule4.txt
BEGIN T1
BEGIN T2

READ T1 student 0
READ T2 student 0
WRITE T1 student 0

COMMIT T2
COMMIT T1
EOF

############################
# Test 5 — Multi-page Conflict
############################

cat << EOF > data/schedule5.txt
BEGIN T1
BEGIN T2

READ T1 student 0
WRITE T2 student 1

COMMIT T1
COMMIT T2
EOF

############################
# Test 6 — Triple Conflict
############################

cat << EOF > data/schedule6.txt
BEGIN T1
BEGIN T2
BEGIN T3

READ T1 student 0
READ T2 student 0
WRITE T3 student 0

COMMIT T1
COMMIT T2
COMMIT T3
EOF

############################
# Test 7 — Restart Scenario
############################

cat << EOF > data/schedule7.txt
BEGIN T1
BEGIN T2

WRITE T1 student 0
WRITE T2 student 0

READ T2 student 0

COMMIT T1
COMMIT T2
EOF

############################
# Test 8 — Cross-page Heavy
############################

cat << EOF > data/schedule8.txt
BEGIN T1
BEGIN T2
BEGIN T3

READ T1 student 0
WRITE T2 student 1
WRITE T3 student 0

COMMIT T1
COMMIT T2
COMMIT T3
EOF

############################
# Test 9 — Multiple Upgrades
############################

cat << EOF > data/schedule9.txt
BEGIN T1
BEGIN T2

READ T1 student 1
READ T2 student 1
WRITE T1 student 1
WRITE T2 student 1

COMMIT T1
COMMIT T2
EOF

############################
# Test 10 — Stress Mini
############################

cat << EOF > data/schedule10.txt
BEGIN T1
BEGIN T2
BEGIN T3

READ T1 student 0
READ T2 student 1
WRITE T3 student 0
WRITE T1 student 1
WRITE T2 student 0

COMMIT T1
COMMIT T2
COMMIT T3
EOF

echo "All 10 strong test cases generated."