// ========================================
// Custom Events
// ========================================
// The plugin sends a "CustomEvents" event to the page whenever something changes.
// Which events are sent is set with the CustomEvents option of the measure (see CustomEvents.ini).
//
// Every event has the same shape:
//   e.detail.event   -> the category: "Display", "Window", "Input" or "Skin"
//   e.detail.changes -> a list of what changed, e.g. ["position", "size"]
//   ...and the current values of that category, e.g. e.detail.window
//
// The first event of each category after the page loads has changes: ["init"].

window.addEventListener('CustomEvents', e => {
    const detail = e.detail;

    // Show the event in the log (dragMove is skipped: it arrives many times per second)
    if (detail.changes[0] !== 'dragMove') {
        log(`${detail.event}: ${detail.changes.join(', ')}`);
    }

    // Each category has its own card
    switch (detail.event) {
        case 'Display': showDisplay(detail); break;
        case 'Window':  showWindow(detail);  break;
        case 'Input':   showInput(detail);   break;
        case 'Skin':    showSkin(detail);    break;
    }
});

// ========================================
// Cards
// ========================================

// Display: the monitor the skin is on
function showDisplay(d) {
    show('display', d.changes, [
        `Monitor:  ${d.index} of ${d.count}${d.primary ? ' (primary)' : ''}`,
        `Device:   ${d.device}`,
        `DPI:      ${d.dpi} (factor ${d.dpiFactor})`,
        `Refresh:  ${d.refreshRate} Hz`,
        `Bounds:   ${rect(d.bounds)}`,
        `WorkArea: ${rect(d.workArea)}`
    ]);
}

// Window: the skin window and the WebView area
function showWindow(d) {
    show('window', d.changes, [
        `Window:  ${rect(d.window)}`,
        `Visible: ${d.visible}`,
        `Scale:   ${d.skinScale} (DPI ${d.skinDpiFactor} × zoom ${d.skinZoomFactor})`,
        `Area:    ${rect(d.area)}`,
        `WebView: ${rect(d.webView)}`
    ]);
}

// Input: dragging and the Ctrl key
function showInput(d) {
    // Ctrl events only have "pressed"
    if (d.changes[0] === 'ctrl') {
        show('input', d.changes, [
            `Ctrl pressed: ${d.pressed}`
        ]);
        return;
    }

    // Drag events: dragStart, dragMove or dragEnd
    show('input', d.changes, [
        `Drag:    ${d.changes[0]} (source: ${d.source})`,
        `Cursor:  ${d.cursor.x}, ${d.cursor.y}`,
        `Moved:   ${d.delta.x}, ${d.delta.y}`,
        `Time:    ${d.elapsed} ms`,
        `Window:  ${rect(d.window)}`
    ]);
}

// Skin: the skin's own settings (Rainmeter 5.0 or later)
function showSkin(d) {
    show('skin', d.changes, [
        `Scale:        ${d.skinScale} (DPI ${d.skinDpiFactor} × zoom ${d.skinZoomFactor})`,
        `Transparency: ${d.transparency}`,
        `ClickThrough: ${d.clickThrough}`,
        `Draggable:    ${d.draggable}`,
        `Position:     ${d.zPosition}`
    ]);
}

// ========================================
// Helpers
// ========================================

// Writes the values in a card and what changed under them
function show(id, changes, lines) {
    document.getElementById(`${id}-output`).textContent = lines.join('\n');

    const status = document.getElementById(`${id}-status`);
    status.textContent = `Changed: ${changes.join(', ')}`;
    status.className = 'status success';
}

// Formats a rectangle like "x, y  width×height"
function rect(r) {
    return `${r.x}, ${r.y}  ${r.width}×${r.height}`;
}

// Adds a line at the top of the event log
function log(message) {
    const container = document.getElementById('log-container');
    const entry = document.createElement('div');
    entry.className = 'log-entry';
    entry.textContent = `[${new Date().toLocaleTimeString()}] ${message}`;
    container.insertBefore(entry, container.firstChild);

    // Keep the last 50 entries
    if (container.children.length > 50) {
        container.removeChild(container.lastChild);
    }
}

// ========================================
// Drag the skin
// ========================================
// Pressing the left mouse button anywhere on the page starts a native skin drag (needs ApiAccess=1).
// With CustomEvents=Input, the drag also sends dragStart, dragMove and dragEnd events (source: "script").
// The drag starts once the cursor moves 4 pixels, so plain clicks still work.
document.addEventListener('mousedown', e => {
    if (e.button !== 0 || typeof RainmeterAPI === 'undefined') return;
    // Leave the value boxes and the log alone, so their text can be selected
    if (e.target.closest('.value-display, .log-container')) return;
    // Leave scrollbars alone: a click on a scrollbar lands outside the element's client area
    // (inline elements report a client size of 0, so they're skipped by this check)
    const t = e.target;
    if ((t.clientWidth && e.offsetX >= t.clientWidth) || (t.clientHeight && e.offsetY >= t.clientHeight)) return;
    RainmeterAPI.Drag(4);
});
