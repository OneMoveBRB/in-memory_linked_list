#!/bin/bash

make run

./bin/run

dot -Tsvg dump/output.txt > dump/img.svg