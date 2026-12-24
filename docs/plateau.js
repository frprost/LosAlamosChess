// Dessine un échiquier 6x6 dans chaque <div class="plateau" data-fen="...">
const P={K:'♔',Q:'♕',R:'♖',N:'♘',P:'♙',k:'♚',q:'♛',r:'♜',n:'♞',p:'♟'};
for(const d of document.querySelectorAll('.plateau')){
  d.setAttribute('role','img');d.setAttribute('aria-label','Position '+d.dataset.fen);
  d.dataset.fen.split('/').forEach((l,r)=>{let c=0;for(const x of l)for(let i=0;i<(+x||1);i++){
    const s=document.createElement('span');if((r+c)%2)s.className='f';if(P[x])s.textContent=P[x]+'\uFE0E';d.append(s);c++}})}
