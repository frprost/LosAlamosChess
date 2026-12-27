#!/bin/bash
# reste.sh NOM POSITIONS SECONDES... : prouve chaque position, par passes de plus en plus longues, les moins chargées d'abord ; tout va dans connu.set
cd "$(dirname "$0")"; nom=$1 pos=$2; shift 2; touch faites.txt
for t in "$@"; do
  python3 - $pos > $nom.reste <<'P'
import sys
ok=set(open('faites.txt').read().split('\n')); r=[l.strip() for l in open(sys.argv[1]) if l.strip() and ' '.join(l.split()[:2]) not in ok]
print('\n'.join(sorted(dict.fromkeys(r),key=lambda l:sum(c.isalpha() for c in l.split()[0]))))
P
  [ "$(tr -d '\n' < $nom.reste)" ] || { echo "$nom : tout est prouve"; exit 0; }
  ./lot.sh $nom.set $nom.reste $t lemme connu.set > $nom-$t.log 2>&1; grep ^P $nom.set | sort -u - connu.set > connu.tmp && mv connu.tmp connu.set
  sed -nE 's/^[0-9]+ (\S+ [wb]) .* PROUVE noeuds.*/\1/p' $nom-$t.log >> faites.txt
  echo "$(date +%T) $nom $t s : $(grep -c ' PROUVE noeuds' $nom-$t.log) prouvees sur $(wc -l < $nom.reste), refutees $(grep -c ' refute noeuds' $nom-$t.log), connues $(wc -l < connu.set)"
done
