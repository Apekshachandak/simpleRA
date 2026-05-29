#!/bin/bash

echo "Running all test cases..."

cd src || exit

for i in {1..10}
do
  echo ""
  echo "===================================="
  echo "Running schedule$i.txt"
  echo "===================================="

  ./server << EOF
LOAD student
TRANSACTION schedule$i.txt
EOF

done

echo ""
echo "All tests completed."