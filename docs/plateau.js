// Dessine un échiquier (6x6 ou 5x5) dans chaque <div class="plateau" data-fen="...">
const P={K:'♔',Q:'♕',R:'♖',B:'♗',N:'♘',P:'♙',k:'♚',q:'♛',r:'♜',b:'♝',n:'♞',p:'♟'};
for(const d of document.querySelectorAll('.plateau')){
  d.setAttribute('role','img');d.setAttribute('aria-label','Position '+d.dataset.fen);
  const L=d.dataset.fen.split('/');L.forEach((l,r)=>{let c=0;for(const x of l)for(let i=0;i<(+x||1);i++){
    const s=document.createElement('span');if((r+c+L.length)%2)s.className='f';if(P[x])s.textContent=P[x]+'\uFE0E';d.append(s);c++}})}
