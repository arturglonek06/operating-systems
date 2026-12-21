#!/bin/sh
# Zadanie 2 - demonstracja Round-Robin z kategoriami A, B, C.
# Uzycie:  sh test.sh        - uruchom procesy i zrob migawki ps
#          sh test.sh stop   - zabij procesy testowe

# ---- kwanty (w jednostkach 100 ms) - latwa zmiana ----
TA=1
TB=4
TC=6
# ---- ile procesow kazdej kategorii, ile migawek, odstep [s] ----
N=1
SNAPS=4
INTERVAL=20

cd `dirname $0`

if [ "$1" = stop ]; then
	kill `/usr/bin/ps -a | grep 'sched [ABC]' | grep -v grep | awk '{print $1}'` 2>/dev/null
	exit 0
fi

[ -x ./sched ] || cc -o sched sched.c || exit 1

./sched q $TA $TB $TC || { echo "SCHEDCTL nie dziala (stare jadro?)"; exit 1; }

i=0
while [ $i -lt $N ]; do
	./sched A &
	./sched B &
	./sched C &
	i=`expr $i + 1`
done

echo "Kwanty: TA=$TA TB=$TB TC=$TC  (oczekiwany stosunek czasow CPU $TA:$TB:$TC)"
s=1
while [ $s -le $SNAPS ]; do
	sleep $INTERVAL
	echo "--- migawka $s (po `expr $s \* $INTERVAL` s) ---"
	/usr/bin/ps -a | grep 'sched [ABC]' | grep -v grep
	s=`expr $s + 1`
done
echo "Procesy dzialaja dalej - obserwuj: /usr/bin/ps -a ; zakoncz: sh test.sh stop"
