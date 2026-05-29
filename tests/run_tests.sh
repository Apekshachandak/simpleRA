#!/bin/bash

ENGINE=../trial/server
QUERY_DIR=queries
OUTPUT_DIR=outputs

mkdir -p $OUTPUT_DIR

for file in $QUERY_DIR/*.query
do
    name=$(basename $file .query)

    echo "Running $name"

    $ENGINE < $file > $OUTPUT_DIR/$name.out

done