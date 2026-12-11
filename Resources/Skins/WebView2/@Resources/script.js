// Script executed when you click on Execute Script File on the BangCommand skin.
// It creates a draggable label that displays the current page title.
(() => {
  const title = document.createElement('div');

  Object.assign(title.style, {
    position: 'fixed',
    top: '20px',
    right: '20px',
    padding: '8px 14px',
    background: '#161a1f',
    color: '#f2f4f7',
    border: '1px solid #3abb65',
    borderRadius: '8px',
    boxShadow: '0 0 12px #3abb6530',
    font: '13px sans-serif',
    cursor: 'grab',
    userSelect: 'none',
    zIndex: '2147483647',
    maxWidth: '300px',
    overflowWrap: 'anywhere',
  });

  title.textContent = document.title;
  document.body.appendChild(title);

  let dragging = false;
  let offsetX = 0;
  let offsetY = 0;

  title.addEventListener('pointerdown', e => {
    dragging = true;

    const rect = title.getBoundingClientRect();
    offsetX = e.clientX - rect.left;
    offsetY = e.clientY - rect.top;

    title.style.left = `${rect.left}px`;
    title.style.top = `${rect.top}px`;
    title.style.right = 'auto';
    title.style.cursor = 'grabbing';
    title.setPointerCapture(e.pointerId);
  });

  title.addEventListener('pointermove', e => {
    if (!dragging) return;

    title.style.left = `${e.clientX - offsetX}px`;
    title.style.top = `${e.clientY - offsetY}px`;
  });

  title.addEventListener('pointerup', () => {
    dragging = false;
    title.style.cursor = 'grab';
  });

  title.addEventListener('pointercancel', () => {
    dragging = false;
    title.style.cursor = 'grab';
  });
})();
