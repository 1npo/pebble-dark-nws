#!/bin/sh
# Build and run the C tests with the host compiler.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
gcc -std=c11 -Wall -Wextra -Werror -o build/test_forecast \
	test/test_forecast.c src/c/forecast.c src/c/scale.c
build/test_forecast
