#!/bin/bash
# Tries src/net and src/line without the game. What has not changed is not compiled again; the tests run side by side.
set -e; cd "$(dirname "$0")/.."; B=build-test; W=$B/work; mkdir -p $W; ln -sfn ../../mod $W/mod
# The tests run in build-test/work, with models of their own there: what build.sh made is left alone. Made again when a tool has changed.
L=build/lines_power; F=$W/$L/lines_power_models/figures.toml
[ -f $F ] && [ -z "$(find tools -name '*.py' -newer $F)" ] || python3 tools/models.py $W/$L/lines_power_models $W/${L}_items/official/lines_power > /dev/null
P=$W/build/poses.txt; [ -f $P ] && [ ! $F -nt $P ] && [ ! tools/poses.py -nt $P ] || python3 tools/poses.py $W/${L}_items/official/lines_power $F $P
cat > $B/Makefile <<'M'
F := -std=c++20 -Wno-misleading-indentation -O1 -g -Wall -Wextra -fsanitize=address,undefined -MMD -MP
CORE := $(patsubst src/net/%.cpp,build-test/%.o,$(wildcard src/net/*.cpp)) $(patsubst src/line/%.cpp,build-test/%.o,$(wildcard src/line/*.cpp)) $(patsubst src/base/%.cpp,build-test/%.o,$(wildcard src/base/*.cpp))
TESTS := $(patsubst test/%.cpp,build-test/t_%,$(wildcard test/*.cpp))
all: $(TESTS)
build-test/%.o: src/net/%.cpp
	g++ $(F) -c $< -o $@
build-test/%.o: src/base/%.cpp
	g++ $(F) -c $< -o $@
build-test/%.o: src/line/%.cpp
	g++ $(F) -c $< -o $@
build-test/t_%.o: test/%.cpp
	g++ $(F) -c $< -o $@
build-test/t_%: build-test/t_%.o $(CORE)
	g++ -fsanitize=address,undefined $^ -o $@
.SECONDARY:
-include $(wildcard build-test/*.d)
M
make -s -j8 -f $B/Makefile
pids=(); for t in test/*.cpp; do n=$(basename "$t" .cpp); (cd $W; exec ../t_$n) > $B/$n.txt 2>&1 & pids+=($!); done
bad=0; for p in "${pids[@]}"; do wait "$p" || bad=1; done
for t in test/*.cpp; do n=$(basename "$t" .cpp); echo "== $n"; cat $B/$n.txt; done; exit $bad
