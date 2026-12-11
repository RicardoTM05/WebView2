async function refreshValues() {
    // 1. Read Variable (String)
    updateField('var', async () => {

        return await RainmeterAPI.ReadStringFromSection('Variables', 'TestVar', 'N/A');
    });

    // 2. Read Measure String
    updateField('measure', async () => {
        return await RainmeterAPI.ReadStringFromSection('MeasureTest', 'String', 'N/A');
    });

    // 3. Read Measure Int (Int)
    updateField('measure-int', async () => {
        const val = await RainmeterAPI.ReplaceVariables('[MeasureCalc]'); 
        return val;
    });

    // 5. Read Variable Double (Double)
    updateField('var-double', async () => {
        const val = await RainmeterAPI.ReadDoubleFromSection('Variables', 'DoubleExample', 0); 
        return val;
    });
}

async function updateField(id, fetchFn) {
    const output = document.getElementById(`${id}-output`);
    const status = document.getElementById(`${id}-status`);

    try {
        status.textContent = 'Reading...';
        status.className = 'status loading';

        const value = await fetchFn();

        output.textContent = value;
        status.textContent = 'Updated';
        status.className = 'status success';
    } catch (e) {
        console.error(e);
        output.textContent = 'Error';
        status.textContent = e.message;
        status.className = 'status error';
    }
}

// Initial load
window.addEventListener('DOMContentLoaded', () => {
    if (window.RainmeterAPI) {
        refreshValues();
    } else {
        document.querySelectorAll('.status').forEach(el => {
            el.textContent = 'API Not Found';
            el.className = 'status error';
        });
    }
});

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
