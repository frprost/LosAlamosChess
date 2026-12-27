#!/bin/bash
# État d'un passage « toute la machine » : etat_lot.sh [coup-réponse]
cd "$(dirname "$0")/../oracle/aide"; c=${1:-f6e6-b1c1}; date +%T
grep -E " PROUVE|non resolu|refute" tm-$c.log | awk '{x=$2; n=gsub(/[A-Za-z]/,"",x); r=($0~/ PROUVE/)?"prouvees":($0~/refute/)?"refutees":"resistent"; c[n" p. "r]++; t[r]++; for(i=1;i<=NF;i++) if($i=="secondes") s+=$(i+1)} END{for(k in c) print k, c[k]; for(k in t) print "total", k, t[k]; print "traitees", NR, "secondes", s}' | sort -V
tail -3 ../exploration/un-par-un.log | cut -c1-200; tail -2 tm-$c.verif 2>/dev/null; pgrep -af 'prouveur4' | grep -v timeout | cut -c1-90
free -g | sed -n 2p; for i in 1 2 3; do sensors | grep Package; sleep 3; done; cat /sys/class/power_supply/{AC*/online,BAT*/capacity}
