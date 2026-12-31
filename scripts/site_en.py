# English version of the site: python3 scripts/site.py && python3 scripts/site_en.py
D='docs/en/'
nav=[('index.html','Home'),('method.html','Method'),('sizes.html','Sizes'),('trials.html','Trials and errors'),('compute.html','Compute'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('log.html','Log')]
FR={'index.html':'index.html','method.html':'methode.html','sizes.html':'tailles.html','trials.html':'essais.html','compute.html':'calcul.html','baby.html':'baby.html','gardner.html':'gardner.html','log.html':'journal.html'}
# Pages edited by hand since 25 December: do not regenerate them.
MAIN=('index.html','sizes.html')
def page(f,title,body):
    if f in MAIN: return
    n="".join(f'<a href="{a}"{" aria-current=page" if a==f else ""}>{b}</a>' for a,b in nav)
    open(D+f,'w').write(f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{title} · Los Alamos chess</title><link rel="stylesheet" href="../style.css"><link rel="alternate" hreflang="fr" href="../{FR[f]}"></head><body>
<header><nav><span class="titre">Solving Los Alamos chess</span>{n}<a href="../{FR[f]}" lang="fr">Français</a></nav></header>
<main>{body}</main>
<footer>Status on 30 December 2026. Engine derived from Stockfish, GPL v3 licence. Sources and data: <a href="https://github.com/frprost/LosAlamosChess">project repository</a>.</footer>
<script src="../plateau.js"></script></body></html>''')
def tab(h,rows,num=()):
    c=lambda i:' class="n"' if i in num else ''
    return '<div class="defile"><table><thead><tr>'+''.join(f'<th{c(i)}>{x}</th>' for i,x in enumerate(h))+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td{c(i)}>{x}</td>' for i,x in enumerate(r))+'</tr>' for r in rows)+'</tbody></table></div>'
def fig(fen,t): return f'<figure><div class="plateau" data-fen="{fen}"></div><figcaption>{t}</figcaption></figure>'
nb=lambda x:f'{x:,}'

page('index.html','Home',f'''
<h1>Can we prove that Los Alamos chess is a draw?</h1>
<p class="chapeau">Los Alamos chess is played on a 6 by 6 board, without bishops. This project tries to prove that the game is a draw when both sides play well, using the method that solved Gardner’s 5x5 chess.</p>
<div class="etat"><p><strong>The draw is not proved.</strong></p>
<p>Proved: 37 of the 48 positions of a model game, for White. The oracle of step 30 has {nb(1986700)} positions, that of step 37 about 63 million before optimisation.</p>
<p>Step 38 is in progress: only one of its 14 Black replies is still open, with the +3 cut. The <a href="log.html">log</a> tells the story. The Black oracles will come after that.</p></div>
<div class="plateaux">{fig('rnqknr/pppppp/6/6/PPPPPP/RNQKNR','Starting position. No castling, no double step, no en passant.')}{fig('n5/r5/4p1/k3P1/2RKN1/6','Final position of the model game, Black to move. The proof starts here and climbs back to the beginning.')}</div>
<h2>The idea in brief</h2>
<p>To prove that White at least draws, it is enough to give White <em>one</em> good answer to <em>every</em> Black move. This set of answers is called an oracle. If it leaves no Black move unanswered, it is closed, and the draw is proved for White. The same must then be done for Black.</p>
<h2>Read on</h2>
<ul><li><a href="method.html">Method</a>: the philosophy of the solution, and the order of the rules.</li>
<li><a href="sizes.html">Sizes</a>: how many positions there are, and what can be hoped for on 6x6.</li>
<li><a href="trials.html">Trials and errors</a>: what failed, why, and what each failure taught.</li>
<li><a href="compute.html">Compute</a>: time, positions studied and oracle size for each White move.</li>
<li><a href="log.html">Log</a>: what was done, day by day.</li></ul>
''')

page('method.html','Method',f'''
<h1>Method</h1>
<p class="note">Updated on 30 December 2026. The principle has not changed since the start, but the rules have: the old ones are kept at the bottom of the page, with what remains of them. The results are on the <a href="compute.html">Compute</a> page.</p>
<p class="chapeau">We do not look for the best move. We look for the one that finishes the proof soonest.</p>
<h2>Solving without searching everything</h2>
<p>A <em>strong</em> solution would give the value of every position. A <em>weak</em> solution gives only that of the starting position, with a strategy for each side. The second is the goal here, as in the paper by Mehdi Mhalla and Frédéric Prost, <a href="https://arxiv.org/abs/1307.7118">Gardner’s Minichess Variant is solved</a> (2013).</p>
<p>The search is very asymmetric:</p>
<ul><li><strong>Black moves:</strong> every legal move is examined, without judging or sorting.</li>
<li><strong>White moves:</strong> one is enough. The engine suggests it, but proves nothing.</li></ul>
<h2>When is an oracle closed?</h2>
<p>Only positions with Black to move are kept. The oracle is closed if, after every legal Black move, some White move leads back into the oracle or ends the game without White being mated. Cycles are allowed: going round for ever inside the set is a draw.</p>
{tab(['State','Meaning','Proof?'],[['Expanded','Every Black move has an answer in the oracle','Yes, if the oracle is closed and has no leaf to finish'],['Leaf to finish (<code>F</code>)','The engine puts White at least three points ahead (+3) and the prover does not close it within one second: the branch is set aside','<strong>No.</strong> It must be replaced by a real proof'],['Open','Still to be processed','No'],['Rejected','No acceptable White answer: the previous choice is made again','No, only a help for the search']])}
<h2>Starting from the end</h2>
<p>The engine first plays a good game against itself: 56 moves, evaluated at 0.00 from Black’s 8th move on. The oracle of its final position is closed first, then we climb back one Black move at a time. Each step reuses everything already closed. There are 48 positions to climb, not 56, because <a href="compute.html">eight moves give back a position already seen</a>. The Black oracles come next, one for each of White’s 10 first moves.</p>
<h2>The current rules for White</h2>
<p>The prover keeps a list of positions that White is assumed to hold, and looks for an answer to every Black move:</p>
<ol><li><strong>Game over, or position already proved.</strong> Mate, stalemate, Black without mating material, or a return into the oracle: nothing to add.</li>
<li><strong>Repetition.</strong> The positions of the main line are assumed to hold. A White move that goes back to one of them then counts as a draw. Every assumption must itself be covered before the end, and the verifier checks everything without any assumption. This is what unblocked steps 33 and 35.</li>
<li><strong>Direct proof.</strong> The prover searches on its own, without the engine: 3 seconds, or 30 seconds with 10 pieces or fewer. It first tries the White moves that lead near positions already proved. This changes the order of the attempts, never what counts as proof. When a move stays stuck, its open positions are taken up one by one with almost the whole machine, up to 15 minutes each. If that is not enough, we go back one move and look for another White move, preferably towards a position already proved.</li>
<li><strong>Engine advice.</strong> Otherwise the engine suggests several moves. The program keeps the one that holds and adds the least work: few pieces, few unanswered Black moves, no material given away.</li>
<li><strong>Simplify endgames.</strong> With 10 pieces or fewer, it prefers to take or attack Black’s last pawns and to exchange rooks. With no pawn and no rook, a lone knight cannot mate.</li>
<li><strong>Forbidden endgames.</strong> A losing or oversized endgame is avoided, unless White is winning in it. The list is reopened when a line stays blocked: too strict a ban can close the only good path.</li>
<li><strong>Going back.</strong> If no move holds, or if the engine puts Black a point or more ahead, the position is ruled out after a longer think, and the previous choice is made again.</li>
<li><strong>Find the door.</strong> When the list swells, we look for the White answer on which the most open positions depend. If the engine has something better, that move is ruled out and White tries another. This proves nothing and makes nothing wrong.</li></ol>
<h2>Cutting on the engine’s opinion: an idea that evolved</h2>
<p>The idea is simple: if White is clearly ahead, White will not lose, so the branch can wait. Only the threshold has changed.</p>
{tab(['Period','Threshold','Why'],[['First trials','+0.90, then +0.60','To go fast: fewer positions to open. <strong>Dropped:</strong> the advantage is too thin to rely on, and those leaves were mixed with the rest'],['New prover, 24 December','none','Prove everything. This is how the first 30 positions were closed'],['Since the evening of 24 December','+3','To move forward despite heavy positions. The leaves are marked F, counted, and kept in separate files']])}
<p><strong>A result obtained with this cut is not a proof.</strong> It will become one when every F leaf has been proved.</p>
<h2>The old rules</h2>
<p>This is the order followed during the first 22 trials. The first rule that applied won.</p>
<ol><li><strong>End of the game, or lemma.</strong> The game is over, Black can no longer mate, or the position is already in a lemma.</li>
<li><strong>Forced draw.</strong> White can force insufficient material, even by a sacrifice: taking the last pawn with a knight, giving the queen for the rook.</li>
<li><strong>Win.</strong> The engine saw +0.60 or better: the branch was cut. This threshold is no longer used.</li>
<li><strong>Path to a draw.</strong> The engine’s main line ends with insufficient material.</li>
<li><strong>Known position.</strong> Going back into the oracle costs nothing.</li>
<li><strong>Economical move.</strong> Among the moves that hold: give no material, stay in place if the pawns are blocked, simplify, and add as few positions as possible.</li></ol>
<p>One last rule watched the whole: if an entry opened too many positions, the program <strong>went back to the node before</strong> and tried another move. The forced draw, the return into the oracle, economy and going back all remain in the new prover, in another form.</p>
<h2>The example that changed the method</h2>
<div class="plateaux">{fig('6/2n3/4p1/k3P1/3KN1/6','White to move. Nc3 threatens to take the last Black pawn. If Black recaptures, only a knight is left.')}</div>
<p>The old rules forbade giving a knight for a pawn. So the program expanded an endgame of about 78,000 positions. With the sacrifice, the same branch closes in 9 positions.</p>
<h2>Lemmas</h2>
<p>A lemma is a small oracle closed on its own, without any accepted leaf, then reused everywhere.</p>
{tab(['Lemma','Starting endgames','Positions','Accepted leaves','Verifier errors'],[['Knights','knight against one or two knights',nb(279526),'0','0'],['Lone rook','Black has only a rook, against a rook, one or two knights, or rook and knight (contains the first lemma)',nb(716058),'0','0']],(2,3,4))}
<p>A lemma contains only positions that were met and checked. It is not a table of all positions of an endgame.</p>
<h2>What is still an assumption</h2>
<ul><li>The F leaves, cut at +3, rest on the engine’s opinion. The proofs of the first 37 positions contain none.</li>
<li>The new prover treats a Black knight as harmless only against a bare white king, where mate is impossible. The old one also did so when White still had pieces, which was not proved.</li>
<li>The verifier uses the same move generator as the program. A check by an independent program is still to be done.</li></ul>
''')

def big(x): return nb(int(round(x,-5))) if x<1e7 else f'{x/1e6:.0f} million' if x<1e9 else f'{x/1e9:.1f} billion' if x<1e12 else f'{x/1e12:.0f} trillion'
def size(x): return 'about 135,000 TB' if x>=1e15 else f'{x/1e6:.0f} MB' if x<1e9 else f'{x/1e9:.1f} GB' if x<1e12 else f'{x/1e12:.1f} TB'
rows=[[f'{round((s-1)*100)}%',big(2e5*s**47),size(3.3*2e5*s**47),size(150*2e5*s**47)] for s in (1.02,1.05,1.08,1.10,1.15,1.20,1.50)]
page('sizes.html','Sizes',f'''
<h1>Sizes</h1>
<p class="chapeau">The space of Los Alamos chess is about a million times larger than Gardner’s. The proof might be only a thousand times larger, in the ideal case.</p>
<h2>How many positions?</h2>
<p>Placements were counted exactly, then filtered by random sampling: kings in check, pawn structure, possible promotions.</p>
{tab(['','Gardner 5x5','Los Alamos 6x6','Chess 8x8'],[['Raw placements, side to move included','1.5 × 10<sup>24</sup>','2.0 × 10<sup>30</sup>','4.8 × 10<sup>49</sup>'],['After all filters','1.08 × 10<sup>22</sup>','5.95 × 10<sup>27</sup>','9.8 × 10<sup>44</sup>'],['<strong>Corrected estimate</strong>','<strong>≈ 5 × 10<sup>21</sup></strong>','<strong>≈ 3 × 10<sup>27</sup></strong>','<strong>≈ 4.8 × 10<sup>44</sup></strong>'],['Without promotion, before filters','2.0 × 10<sup>18</sup>','5.7 × 10<sup>24</sup>','1.4 × 10<sup>41</sup>']],(1,2,3))}
<p class="note">On 8x8, the filter gives about twice John Tromp’s reference value. The same correction is applied on 5x5 and 6x6: only the order of magnitude is reliable. The paper on Gardner chess gives about 9 × 10<sup>18</sup> positions. The gap is not explained; it may come from multiple promotions. The program is <code>scripts/positions.cpp</code>.</p>
<h2>Strong solution: out of reach</h2>
<p>With a single bit per position, a table of 3 × 10<sup>27</sup> positions would need about 4 × 10<sup>26</sup> bytes, or nearly 400 million billion GB. So the solution has to be weak.</p>
<h2>Weak solution: what Gardner suggests</h2>
<p>An oracle keeps only one move for the side it defends. We now have a complete measurement on 5x5: <a href="gardner.html">the Gardner proof</a>, redone with our prover and checked in full. This is its size, next to <a href="baby.html">Baby chess</a>, which has the same material:</p>
<div class="defile"><table><thead><tr><th>Positions with a chosen move</th><th class="n">White oracle</th><th class="n">Black oracles</th><th class="n">Total</th></tr></thead><tbody><tr><td><strong>Gardner 5x5, our proof</strong></td><td class="n"><strong>3,310,121</strong></td><td class="n"><strong>15,050,146</strong></td><td class="n"><strong>18.4 million</strong></td></tr><tr><td>Gardner 5x5, moves quoted in the 2013 paper</td><td class="n">≈ 150</td><td class="n">≈ 2,000</td><td class="n">≈ 2,200</td></tr><tr><td>Baby 5x5, Cunningham</td><td class="n">863,055</td><td class="n">≈ 15 million</td><td class="n">≈ 15 million</td></tr><tr><td>Baby 5x5, our oracle</td><td class="n">637,752</td><td class="n">not done</td><td class="n">–</td></tr></tbody></table></div>
<p>So the moves quoted in the paper say nothing about the size of a real proof. The paper stopped at an announced mate or at a position judged to be blocked; an oracle has to go all the way, against every move.</p>
<h3>From 5x5 to 6x6</h3>
<p>In the ideal case, where the right move is chosen at once, the proof grows like the square root of the space. From Gardner to Los Alamos, the space is multiplied by 590,000 to 2.8 million, so the proof by 770 to 1,680. Starting from Gardner, this gives:</p>
<div class="defile"><table><thead><tr><th>Los Alamos 6x6, order of magnitude</th><th class="n">Positions</th><th class="n">On disk, moves only</th></tr></thead><tbody><tr><td>White oracle</td><td class="n">2.5 to 5.6 billion</td><td class="n">0.7 to 1.5 GB</td></tr><tr><td>Black oracles</td><td class="n">12 to 25 billion</td><td class="n">3 to 7 GB</td></tr><tr><td><strong>Total</strong></td><td class="n"><strong>14 to 31 billion</strong></td><td class="n"><strong>4 to 8 GB</strong></td></tr></tbody></table></div>
<p class="note">Disk: 2.15 bits per position, measured on the oracle of position 30 when only the moves are kept. The search itself would need far more memory.</p>
<p><strong>This is not a forecast.</strong> Our earlier target, 2 million positions, was based on the moves quoted in the paper. It is dropped, because the White oracle of position 30 of 48 already reaches it on its own. The new figure may also be wrong, in either direction:</p>
<ul><li><strong>Too high</strong>, because our Gardner oracles are barely reduced and follow the paper’s moves. Starting from Baby, the White oracle would be five times smaller: 0.5 to 1.1 billion positions.</li><li><strong>Too low</strong>, because the square root assumes that the right move is always chosen at once.</li></ul>
<h2>Everything depends on the growth per step</h2>
<p>There are 47 steps between the final position and the start of the chain. At each step the oracle grows by some percentage. The first position closed at about 200,000 positions:</p>
{tab(['Growth per step','Final White oracle','On disk, compressed','Memory, current program'],rows,(0,1,2,3))}
<p class="note">Formula: 200,000 × (1 + growth)<sup>47</sup>. Disk: about 3.3 bytes per position, measured on our files. Memory: about 25 bytes per proved position, with 6 proved positions for each one kept in the oracle.</p>
<p><strong>What can be reached:</strong> the project’s computer has 30 GB of memory, or about 100 million oracle positions with the new prover. That is enough if the growth stays below about 14% per step. At 50%, it is out of reach. The Black oracles come on top of this.</p>
<p><strong>First measure:</strong> 8.3% per step on average over the first 30, with jumps. Nothing guarantees that this pace will hold when pieces come back on the board: the table shows scenarios, not a forecast.</p>
<h2>Where does the space go?</h2>
<p>In trial O, stopped at {nb(1340342)} positions, 93% have 5 pieces or fewer. Only 112 positions have 7 or 8 pieces. This is why lemmas matter so much: these small endgames will serve at every step.</p>
{tab(['Pieces','Useful positions in O'],[['Knight lemma',nb(279526)],['3 or 4',nb(212815)],['5',nb(753966)],['6',nb(93923)],['7 and 8','112']],(1,))}
''')

T=[('W90',971351,48442,23742,'Threshold +0.90, no material rule','Bogged down in rook against rook and knight.'),
('W60',547282,41553,44653,'Threshold +0.60, no material rule','Bogged down in the same endgame.'),
('M90',1293808,19496,252720,'Do not enter with less material','A single mistake, a knight move judged too quickly, opens the whole endgame.'),
('N90',1296978,15010,405672,'Longer search with 6 pieces','The problem moves: rook against rook and knight comes back through another door.'),
('S90',1003676,27453,158518,'A draw is enough: simplify','An exchange helps only if the resulting endgame is easy to hold.'),
('S91',1020158,13024,10347,'Set aside positions where material must be given','Far fewer rejections.'),
('S60',1287943,410,1010026,'Threshold +0.60, then no knight promotion','Grew to 2,958,536 positions overnight because of a single endgame.'),
('C',808442,30514,3542,'Several engine lines, a cost for each endgame','Starting from scratch beats carrying old choices.'),
('D',939633,13789,7749,'Stay in place when the pawns are blocked','White was letting its knight be taken.'),
('E',1085916,41328,60771,'Do not give material','The rule is blind when every move loses the same.'),
('F',811864,7302,61645,'Compare with the material before the Black move','The blocked-pawn endgame goes round in circles.'),
('G',1134448,1287,62554,'Deeper search at the doors of endgames','Promotions to a rook instead of a queen.'),
('H',1109260,1489,63444,'Queen by default','Rooks given for nothing: the program reused a known position without asking the engine.'),
('I',616500,312,63988,'Look for a win before reusing','A 7-piece endgame is too large.'),
('J',632286,1074,64119,'Exchange first with 7 pieces','The blockage moves down to 6 pieces.'),
('K',694048,1319,64380,'Exchange with 6 pieces too','Rook against two knights expanded for nothing.'),
('L',706604,1253,64551,'Chase the king with the rook','A first version looked for a draw even in won positions: 20 minutes lost.'),
('M',804960,5839,64899,'Stay in place, with rooks','First 6-piece endgame with rooks closed. A simple missed win reopens everything.'),
('N',898288,4052,181442,'Win first with 7 pieces','Giving a pawn looked free: rook against rook and knight is back.'),
('O',1340342,829,194026,'Three corrections, one night of computing','After almost 9 hours, 9 of the 11 initial Black moves were not even expanded.'),
('P',547528,5634,74,'Forced draw before any other rule','6 min 40 s: 4 Black moves already under way, almost no rejection.'),
('Q',435565,17748,39,'Go back to the node that explodes','4 min. Endgames against a lone rook still have to be closed.')]
m=1340342; lem={'S90','S91','S60',*'CDEFGHIJKLMNOPQ'}; bars=''
for n,u,*_ in T:
    b=279526 if n in lem else 0
    seg=(f'<i class="base" style="width:{b/m*74:.1f}%"></i>' if b else '')+f'<i style="width:{(u-b)/m*74:.1f}%"></i>'
    bars+=f'<div class="nom">{n}</div><div class="ligne" title="{n}: {nb(u)} useful positions">{seg}<b>{nb(u)}</b></div>'
page('trials.html','Trials and errors',f'''
<h1>Trials and errors</h1>
<p class="chapeau">Twenty-two trials on the same position, in two days. None of them closed. The position was proved later, by another method: see the <a href="compute.html">Compute</a> page. Almost all failed for a precise reason, often a single bad choice or a badly thought-out rule.</p>
<h2>Size when stopped</h2>
<div class="barres">{bars}</div>
<p class="legende"><span><i style="background:var(--serie2)"></i>knight lemma</span><span><i style="background:var(--serie)"></i>positions of the trial itself</span></p>
<p class="note">Expanded, accepted and open positions. <strong>These sizes cannot be compared directly:</strong> no oracle is closed, and running times go from 4 minutes to almost 9 hours. A small number may only mean that the trial was stopped earlier. Several trials also start from the state saved by the one before.</p>
<h2>The log</h2>
{tab(['Trial','New rule','Useful positions','Open','Rejected','What it taught'],[[n,r,nb(u),nb(t),nb(x),a] for n,u,t,x,r,a in T],(2,3,4))}
<p class="note">Trials A and B only compared settings for 12 minutes, without a conclusion.</p>
<h2>The lessons</h2>
<h3>A cautious rule can forbid the draw</h3>
<p>“Do not give material” looked like common sense. It forbade sacrificing a knight for the last pawn, and so the simplest draw. The mistake lasted through almost all the trials. A human look at one position revealed it, not the counters.</p>
<h3>Forbidding an endgame only moves the problem</h3>
<p>A safeguard kept away endgames that grew too large. Another one took their place at once. It is better to go back to the choice that leads there.</p>
<h3>Few open positions does not mean almost finished</h3>
<p>The program handles small endgames first. O had only 829 open positions left, but most of the initial branches were still waiting. Progress has to be watched at the top of the proof.</p>
<h3>Reusing a known position is not always free</h3>
<p>The program preferred a known draw to an immediate win, or gave a rook to reach a known position. Forced draws and wins must be looked for before reusing.</p>
<h3>Closed endgames should become lemmas</h3>
<p>Every trial computed the same small endgames again. The lone rook lemma closed in less than 25 minutes, and will not have to be done again.</p>
<h2>Running it again</h2>
<p>The full logs are in <code>oracle/journaux/</code>, the settings in <code>oracle/essais/*.options</code>. <code>SPECS.en.md</code> describes the options.</p>
''')

import sys; sys.path.insert(0,'scripts')
import site_calcul
page('compute.html','Compute',site_calcul.corps(False,nb,tab))

import site_journal
page('log.html','Log',site_journal.corps(False,nb,tab,fig))
