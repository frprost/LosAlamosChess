#!/bin/bash
# État du front : relevés récents avec total calculé, mémoire, température, batterie.
cd "$(dirname "$0")/../oracle/exploration"; date +%T; tail -2 un-par-un.log | cut -c1-200
grep "par pieces" front-e32.log | tail -${1:-6} | awk '{split($0,a,"par pieces "); n=split(a[2],b," "); p=m=g=0; for(i=1;i<=n;i++){split(b[i],c,":"); if(c[1]<=9)p+=c[2]; else if(c[1]<=12)m+=c[2]; else g+=c[2]} match($0,/table [0-9]+/); print $1"s petites "p" moyennes "m" grosses "g" total "p+m+g" | "a[2]" | "substr($0,RSTART,RLENGTH)}'
grep "mise au net" front-e32.log | tail -1 | cut -c1-230; tail -1 front-e32.log | cut -c1-120; wc -l < e32.acquis; free -g | sed -n 2p
for i in 1 2 3; do sensors | grep Package; sleep 3; done; cat /sys/class/power_supply/{AC*/online,BAT*/capacity}
