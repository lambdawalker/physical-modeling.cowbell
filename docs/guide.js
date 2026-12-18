const player = document.querySelector('#player');
function choose(selector, handle) {
  const choices = document.querySelectorAll(selector);
  for (const button of choices) {
    button.addEventListener('click', () => {
      for (const item of choices) item.setAttribute('aria-pressed', String(item === button));
      handle(button);
    });
  }
}
choose('[data-src]', button => {
  document.querySelector('#track').textContent = button.textContent;
  player.src = button.dataset.src;
  player.play().catch(() => { /* Native controls remain available. */ });
});
choose('[data-os]', button => {
  for (const panel of document.querySelectorAll('article')) panel.hidden = panel.id !== button.dataset.os;
});
