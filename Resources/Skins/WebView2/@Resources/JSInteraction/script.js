let updateCount = 0;

// Called once when the plugin is ready
window.OnInitialize = function() {
    log("🚀 OnInitialize called!");
	RainmeterAPI.Bang(`[!SetOption MeterStatus Text "Status: 🚀 OnInitialize called!"][!UpdateMeter MeterStatus][!Redraw]`)
};

// Called on every Rainmeter update cycle
window.OnUpdate = function() {
    updateCount++;
    const message = `Update #${updateCount}`;
    
    // Update the display in HTML
    const display = document.getElementById('update-display');
    if (display) {
        display.textContent = message;
    }
    
	RainmeterAPI.Bang(`[!SetOption MeterStatus Text "Status: ${message}"][!UpdateMeter MeterStatus][!Redraw]`)
	
};

// Function callable from Rainmeter via [Measure:CallJS('addNumbers', 'a', 'b')]
window.addNumbers = function(a, b) {
    const sum = parseInt(a) + parseInt(b);
    log(`🧮 addNumbers called: ${a} + ${b} = ${sum}`);
    return sum;
};

// Helper to log to HTML
function log(message) {
    const container = document.getElementById('log-container');
    if (container) {
        const entry = document.createElement('div');
        entry.className = 'log-entry';
        entry.textContent = `[${new Date().toLocaleTimeString()}] ${message}`;
        container.insertBefore(entry, container.firstChild);
        
        // Keep log size manageable
        if (container.children.length > 50) {
            container.removeChild(container.lastChild);
        }
    }
    console.log(message);
}

// ========================================
// Drag the skin
// ========================================
// Pressing the left mouse button anywhere on the page starts a native skin drag (needs ApiAccess=1).
// Rainmeter moves the window itself, so snapping, KeepOnScreen and saving the position work as usual.
// The drag starts once the cursor moves 4 pixels, so plain clicks still work.
document.addEventListener('mousedown', e => {
    if (e.button !== 0 || typeof RainmeterAPI === 'undefined') return;
    // Leave text fields and the value boxes alone, so text can be typed and selected.
    // Buttons drag too: a click that doesn't move 4 pixels still reaches them.
    if (e.target.closest('input, select, textarea, .value-display, .log-container')) return;
    // Leave scrollbars alone: a click on a scrollbar lands outside the element's client area
    // (inline elements report a client size of 0, so they're skipped by this check)
    const t = e.target;
    if ((t.clientWidth && e.offsetX >= t.clientWidth) || (t.clientHeight && e.offsetY >= t.clientHeight)) return;
    RainmeterAPI.Drag(4);
});
