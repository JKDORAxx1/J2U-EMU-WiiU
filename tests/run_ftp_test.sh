#!/bin/bash
# Prueba del servidor FTP (source/ftp_server.cpp) con un cliente FTP real. Necesita g++ y python3.
set -e
cd "$(dirname "$0")"
g++ -std=gnu++17 -O1 -g -Wall -Wextra -o ftp_test ftp_test.cpp ../source/ftp_server.cpp -lpthread
python3 ftp_test.py ./ftp_test "${FTP_TEST_PORT:-2121}"
