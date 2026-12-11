function getSyncApi() {
    const chromeApi = (window.chrome && window.chrome.webview && window.chrome.webview.hostObjects && window.chrome.webview.hostObjects.sync && window.chrome.webview.hostObjects.sync.RainmeterAPI) || null;
    return chromeApi || window.RainmeterAPI || null;
}

function setStatus(id, text, cls) {
    const el = document.getElementById(id);
    el.textContent = text;
    el.className = `status ${cls || ''}`.trim();
}

async function readProperty(prop, outputId, statusId) {
    setStatus(statusId, 'Reading...', 'loading');
    try {
        const api = getSyncApi();
        if (!api) throw new Error('RainmeterAPI not available');
        let value = api[prop];
        if (typeof value === 'function') {
            value = value();
        }
        value = await Promise.resolve(value);
        document.getElementById(outputId).textContent = value;
        setStatus(statusId, 'Updated', 'success');
    } catch (e) {
        setStatus(statusId, e.message || 'Error', 'error');
    }
}

function refreshAll() {
    readProperty('MeasureName', 'measure-output', 'measure-status');
    readProperty('SkinName', 'skin-output', 'skin-status');
    readProperty('SkinWindowHandle', 'handle-output', 'handle-status');
    readProperty('SettingsFile', 'settings-output', 'settings-status');
}

async function waitForApi(timeoutMs = 3000, intervalMs = 100) {
    const start = Date.now();
    while (Date.now() - start < timeoutMs) {
        const api = getSyncApi();
        if (api) return api;
        await new Promise(r => setTimeout(r, intervalMs));
    }
    return null;
}

window.addEventListener('DOMContentLoaded', async () => {
    const api = await waitForApi();
    const ready = !!api;
    const msg = ready ? 'API Ready' : 'Waiting for API...';
    const cls = ready ? 'loading' : 'error';
    setStatus('measure-status', msg, cls);
    setStatus('skin-status', msg, cls);
    setStatus('handle-status', msg, cls);
    setStatus('settings-status', msg, cls);
    document.getElementById('refresh-btn').addEventListener('click', refreshAll);
    if (ready) refreshAll();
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
