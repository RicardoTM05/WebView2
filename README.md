# WebView2 Plugin for Rainmeter

<div align="center">

![WebView2 Plugin Banner](https://img.shields.io/badge/WebView2-Rainmeter_Plugin-0078D4?style=for-the-badge&logo=microsoft-edge&logoColor=white)

**Embed modern web content directly into your Rainmeter skins with full JavaScript interactivity**

[![Version](https://img.shields.io/badge/version-1.1.0-blue?style=flat-square)](../../releases)
[![License](https://img.shields.io/badge/license-MIT-green?style=flat-square)](LICENSE)
[![Rainmeter](https://img.shields.io/badge/rainmeter-4.5+-orange?style=flat-square)](https://www.rainmeter.net/)
[![Windows](https://img.shields.io/badge/windows-10%2B-0078D6?style=flat-square&logo=windows&logoColor=white)](https://www.microsoft.com/windows)

[📥 Download](#-installation) • [📖 Documentation](#-quick-start) • [💡 Examples](#-examples) • [🤝 Contributing](#-contributing)

</div>

---

## 🚀 Quick Navigation

- ✨ [What Can You Build?](#-what-can-you-build)
- 🎯 [Key Features](#-key-features)
- 📋 [Requirements](#-requirements)
- 📥 [Installation](#-installation)
- 🔄 [Migrating from 1.0.0](#-migrating-from-100)
- 🚀 [Quick Start](#-quick-start)
- ⚙️ [Measure](#️-measure)
    - [Measure Values](#-measure-values)
    - [Measure Options](#️-measure-options)
    - [Measure Actions](#️-measure-actions)
        - [Placeholders](#placeholders)
        - [Navigation Errors](#navigation-errors)
    - [Bang Commands](#-bang-commands)
    - [Section Variables](#-section-variables)
        - [Page Icon](#page-icon)
    - [Defaults Map](#️-defaults-map)
    - [User Data Folder](#user-data-folder)
    - [User Settings File](#user-settings-file)
    - [Extensions](#extensions)
- 🔥 [JavaScript Integration](#-javascript-integration)
    - [Lifecycle Hooks](#lifecycle-hooks)
    - [Call JavaScript from Rainmeter](#call-javascript-from-rainmeter)
    - [Inject JS to Web Sites](#inject-js-to-web-sites)
        - [Execute Errors](#execute-errors)
    - [Use app-region CSS Style](#use-app-region-css-style)
- 🌉 [RainmeterAPI Bridge](#-rainmeterapi-bridge)
    - [Enable the API](#enable-the-api)
    - [Read Skin Options](#read-skin-options)
    - [Execute Bangs](#execute-bangs)
    - [Get Skin Information](#get-skin-information)
    - [Window, WebView and Monitors](#window-webview-and-monitors)
    - [Logging](#logging)
    - [Complete API Reference](#complete-api-reference)
- 📡 [Custom Events](#-custom-events)
    - [Display](#display)
    - [Window](#window)
    - [Input](#input)
    - [Skin](#skin)
- 🖱️ [Clickthrough](#️-clickthrough)
- 📐 [Scaling](#-scaling)
- ❓ [How to Make a Draggable Skin](#-how-to-make-a-draggable-skin)
    - [Using Clickthrough](#using-clickthrough)
    - [Using app-region](#using-app-region)
    - [Using Drag() from JavaScript](#using-drag-from-javascript)
- ☄️ [Setting Up a Virtual Host](#️-setting-up-a-virtual-host)
    - [How it works](#how-it-works)
- 💡 [Examples](#-examples)
- 🛠️ [Building from Source](#️-building-from-source)
- 🆘 [Troubleshooting](#-troubleshooting)
    - [WebView Errors](#-webview-errors)
    - ["WebView2 Runtime is not installed"](#-webview2-runtime-is-not-installed)
    - ["Failed to create WebView2 controller"](#-failed-to-create-webview2-controller)
    - ["RainmeterAPI is not defined" in JavaScript](#-rainmeterapi-is-not-defined-in-javascript)
    - [WebView not visible](#-webview-not-visible)
    - [A virtual host page stopped loading after updating to 1.1.0](#-a-virtual-host-page-stopped-loading-after-updating-to-110)
    - [Settings, extensions or logins are gone after updating to 1.1.0](#-settings-extensions-or-logins-are-gone-after-updating-to-110)
- 📄 [License](#-license)
- 🤝 [Contributing](#-contributing)
- 🙏 [Acknowledgments](#-acknowledgments)

---

## ✨ What Can You Build?

<table>
<tr>
<td width="33%" align="center">
<img src="https://img.icons8.com/fluency/96/000000/clock.png" width="64" alt="Clock"/><br/>
<b>Animated Widgets</b><br/>
<sub>Create stunning animated clocks, weather displays, and visualizers</sub>
</td>
<td width="33%" align="center">
<img src="https://img.icons8.com/fluency/96/000000/web.png" width="64" alt="Web"/><br/>
<b>Web Dashboards</b><br/>
<sub>Embed live web content and interactive dashboards</sub>
</td>
<td width="33%" align="center">
<img src="https://img.icons8.com/fluency/96/000000/api.png" width="64" alt="API"/><br/>
<b>Smart Integrations</b><br/>
<sub>Connect to APIs and control Rainmeter with JavaScript</sub>
</td>
</tr>
</table>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🎯 Key Features

### 🚀 Modern Web Engine

Powered by Microsoft Edge WebView2, supporting:
- ✅ HTML5, CSS3, JavaScript ES6+
- ✅ Modern frameworks (React, Vue, Svelte)
- ✅ WebGL, Canvas, SVG animations
- ✅ Transparent backgrounds by default

### 🔌 Seamless JavaScript Bridge

Two-way communication between web and Rainmeter:
- ✅ Call Rainmeter API from JavaScript (opt-in per measure)
- ✅ Execute JavaScript from Rainmeter
- ✅ Real-time data synchronization
- ✅ Custom events for monitor, window, drag, Ctrl key and skin-setting changes

### ⚡ Dynamic & Flexible

- ✅ Load local HTML or remote URLs
- ✅ Multiple WebView instances per skin, each with its own options
- ✅ DPI-aware: follows the monitor's DPI and the skin's zoom
- ✅ Native skin dragging from JavaScript
- ✅ Hot-reload without flickering
- ✅ Developer tools (F12) built-in

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 📋 Requirements

> **Before you begin**, make sure you have:

| Requirement | Version | Status |
|------------|---------|---------|
| **Windows** | 10 (1803+) or 11 | ![Windows](https://img.shields.io/badge/required-critical-red?style=flat-square) |
| **Rainmeter** | 4.5 or higher | ![Rainmeter](https://img.shields.io/badge/required-critical-red?style=flat-square) |
| **WebView2 Runtime** | Latest | ![WebView2](https://img.shields.io/badge/required-critical-red?style=flat-square) |

> **ℹ️ Rainmeter version:** Everything works on Rainmeter 4.5 or later, except the `Skin` [custom event](#-custom-events), which needs Rainmeter 5.0 or later.

<details>
<summary>📦 <b>Don't have WebView2 Runtime?</b></summary>

<br/>

**Good news!** Windows 11 includes it by default. For Windows 10:

1. 🔗 [Download WebView2 Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/)
2. 🎯 Choose "Evergreen Standalone Installer"
3. ⚡ Run the installer (takes ~1 minute)

</details>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 📥 Installation

### 🎁 Method 1: One-Click Install (Recommended)

**The easiest way to get started!**

1. 📦 [Download the .rmskin file](../../releases/latest)
2. 🖱️ Double-click to install
3. ✨ Done! Plugin and examples are ready to use

<sub>Rainmeter will automatically install everything you need</sub>

### 🛠️ Method 2: Manual Installation

<details>
<summary>Click to expand manual installation steps</summary>

<br/>

1. **Download** the plugin DLLs from [Releases](../../releases)

2. **Choose** the right version:
   ```
   📁 x64/WebView2.dll  ← For 64-bit Rainmeter (most common)
   📁 x32/WebView2.dll  ← For 32-bit Rainmeter
   ```

3. **Copy** to your Rainmeter plugins folder:
   ```
   %AppData%\Rainmeter\Plugins\
   ```

4. **Restart** Rainmeter

</details>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🔄 Migrating from 1.0.0

Version 1.1.0 changes a few defaults. Most 1.0.0 skins need one or two edits:

1. **Turn on the API where you use it.** `RainmeterAPI` is no longer injected into every page. Add `ApiAccess=1` to measures whose page calls `RainmeterAPI` (or `ApiAccess=2` if iframes need it too, which was the 1.0.0 behavior). See [`ApiAccess`](#️-measure-options).

2. **Update hard-coded virtual host URLs.** Virtual host names now end in `.rm`: `https://illustro-clock/` is now `https://illustro-clock.rm/`. Relative `URL`s (e.g. `URL=index.html` with `HostPath`) keep working as they are.
   > ⚠️ The origin changed too, so local storage, IndexedDB and cookies saved under the old `https://name/` origin are not visible to the new `https://name.rm/` page.

3. **Set `W` and `H`.** They now default to `0` instead of `800`×`600`; a measure without them shows nothing.

4. **Remove manual DPI fixes.** `X`, `Y`, `W`, `H` and the page's zoom now follow Rainmeter's DPI and skin zoom. Skins that compensated by hand (for example with `ZoomFactor` or by multiplying sizes by a DPI variable) may now be scaled twice.

5. **Move your WebView2 data (optional).** The [user data folder](#user-data-folder) moved from `%TEMP%\RainmeterWebView2\` to `#SETTINGSPATH#Plugins\WebView2\`. To keep your `UserSettings.ini`, extensions and browser data:
   1. Exit Rainmeter.
   2. Copy everything inside `%TEMP%\RainmeterWebView2\` into `#SETTINGSPATH#Plugins\WebView2\` (usually `%AppData%\Rainmeter\Plugins\WebView2\`).
   3. Start Rainmeter.

### Other behavior changes

- `OnUpdate()` must exist when the page finishes loading, or be defined inside `OnInitialize()`. One added later isn't called until the page loads again.
- `CallJS` arguments arrive in JavaScript exactly as written, including quotes and backslashes, and results are decoded (`\n` becomes a real line break).
- `Clickthrough` is now independent per measure: changing one WebView no longer affects other WebViews in the same skin.
- Errors are written to the Rainmeter log instead of showing message boxes.
- The context menu adds **Open link in default browser**.

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🚀 Quick Start

### Your First WebView Skin

Create a new skin with this minimal configuration:

<details>
<summary><b>skin.ini</b></summary>

```ini
[Rainmeter]
Update=1000

[WebView2]
Measure=Plugin
Plugin=WebView2
URL=#@#index.html
W=800
H=600
X=0
Y=0

[Background]
Meter=Image
W=800
H=600
X=0
Y=0
SolidColor=0,0,0,1
```
</details>

Create `index.html` in your `@Resources` folder:

<details>
<summary><b>index.html</b></summary>

```html
<!DOCTYPE html>
<html>
	<head>
		<style>
			body {
				background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
				color: white;
				font-family: 'Segoe UI', sans-serif;
				display: flex;
				flex-direction: column;
				justify-content: center;
				align-items: center;
				height: 100vh;
				width: 100vw;
				margin: 0;
			}
			h1, p { animation: fadeIn 1s; }
			h1 { font-size: 2.8em; user-select: none;}
			p { font-size: 1.3em;}
			p + p { margin-top: 0.1em; }
			@keyframes fadeIn { from { opacity: 0; } to { opacity: 1; } }
		</style>
	</head>
	<body>
		<h1>🎉 Hello Rainmeter!</h1>
		<p>Hold CTRL to drag the skin</p>
		<p>CTRL + Right Click to open the Skin Menu</p>
	</body>
</html>
```
</details>

**That's it!** Load the skin and see your first WebView in action.

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## ⚙️ Measure

### 👑 Measure Values

WebView's measure returns the following values:

---

**Number Value**

The number value represents the internal state of the WebView2 instance while it's initializing. When the WebView2 instance is initialized, the number value represents the navigation state.
* `-2` WebView failed during initialization.
* `-1` WebView2 is idle.
* `0`  WebView2 is initializing.
* `1`  WebView2 is initialized.
* `100` Navigation has started.
* `200` Web content is loading.
* `300` Web is loaded.
* `400` Navigation has finished.
* `500`–`518` The page failed to load: `500` plus its [web error status](#navigation-errors), e.g. `513` = `HostNameNotResolved`.

Whenever the state changes, the plugin triggers `OnStateChangeAction`.

---

**String Value**

The string value is the current URL. It changes when the page navigates, whether the user clicks a link or a `Navigate` command is used. It's the same as the `Url()` [section variable](#-section-variables).

Whenever the URL changes, the plugin triggers `OnUrlChangeAction`.

### 🛠️ Measure Options

<table>
<thead>
<tr>
<th scope="col">Option</th>
<th scope="col">Description</th>
<th scope="col">Default</th>
<th scope="col">Examples</th>
</tr>
</thead>

<tbody>

<!-- WebView Options -->

<tr>
<th colspan="4" align="center">WebView Options</th>
</tr>

<tr>
<th scope="row"><code>AutoStart</code></th>
<td>
Automatically load WebView on skin load.<br />
<code>0</code> = Disabled,
<code>1</code> = Enabled
</td>
<th><code>1</code></th>
<td><code>AutoStart=0</code></td>
</tr>

<tr>
<th scope="row"><code>URL</code></th>
<td>
The URL WebView will navigate to when it starts.<br />
This is the URL the <code>Navigate Home</code> command navigates to.<br />
Supports: file paths and web URLs<br />
Supported schemes: <code>file:///</code>, <code>http://</code>, <code>https://</code>, <code>view-source:</code><br />
Relative paths are also supported: <code>URL=file.html</code><br />
Paths are relative to <code>#CURRENTPATH#</code>.<br />
When <code>HostPath</code> is set to a valid folder path, this option is relative to that folder and will navigate to the default virtual host: <code>https://rootconfig.rm/file.html</code><br />
See <a href="#️-setting-up-a-virtual-host">Setting Up a Virtual Host</a>.
</td>
<th><em>Required</em></th>
<td>
<code>URL=#@#file.html</code><br />
<code>URL=http://example.com</code><br />
<code>URL=path\to\file.html</code><br />
<code>URL=path\to\img.gif</code><br />
<code>URL=file.html</code>
</td>
</tr>

<!-- Virtual Host Options -->

<tr>
<th colspan="4" align="center">Virtual Host Options</th>
</tr>

<tr>
<th scope="row"><code>HostSecurity</code></th>
<td>
Set a preferred protocol for the virtual host:<br />
<code>0</code> = http (not secure), <code>1</code> = https (secure)<br />
Https allows to use JavaScript APIs that are normally blocked by CORS.<br />
See <a href="#️-setting-up-a-virtual-host">Setting Up a Virtual Host</a>.
</td>
<th><code>1</code></th>
<td><code>HostSecurity=0</code></td>
</tr>

<tr>
<th scope="row"><code>HostOrigin</code></th>
<td>
Set a preferred host name for the virtual host:<br />
<code>0</code> = current-config (not shared), <code>1</code> = rootconfig (shared)<br />
When current-config <code>0</code> is used, the local storage is isolated to the current skin's origin, e.g. <code>https://illustro-clock.rm</code><br />
When rootconfig <code>1</code> is used, the local storage is shared between all configs that are part of the same suite, e.g. <code>https://illustro.rm</code><br />
See <a href="#️-setting-up-a-virtual-host">Setting Up a Virtual Host</a>.
</td>
<th><code>1</code></th>
<td><code>HostOrigin=0</code></td>
</tr>

<tr>
<th scope="row"><code>HostPath</code></th>
<td>
The path to the folder that contains the <code>index.html</code> that the virtual host will load.<br />
When this option is set to a folder path, the <code>URL</code> option will become relative to the path set on this option.<br />
See <a href="#️-setting-up-a-virtual-host">Setting Up a Virtual Host</a>.
</td>
<th><code>""</code></th>
<td>
<code>HostPath=path\to\folder</code><br />
<code>HostPath=#CURRENTPATH#</code><br />
<code>HostPath=#@#</code>
</td>
</tr>

<!-- Window Options -->

<tr>
<th colspan="4" align="center">Window Options</th>
</tr>

<tr>
<th scope="row"><code>W</code></th>
<td>
WebView width, in skin units.<br />
Sizes follow the monitor's DPI and the skin's zoom, like any other meter.<br />
Nothing is shown while <code>W</code> or <code>H</code> is <code>0</code>.
</td>
<th><code>0</code></th>
<td><code>W=400</code></td>
</tr>

<tr>
<th scope="row"><code>H</code></th>
<td>WebView height, in skin units.</td>
<th><code>0</code></th>
<td><code>H=300</code></td>
</tr>

<tr>
<th scope="row"><code>X</code></th>
<td>Horizontal position of the WebView inside the skin, in skin units.</td>
<th><code>0</code></th>
<td><code>X=100</code></td>
</tr>

<tr>
<th scope="row"><code>Y</code></th>
<td>Vertical position of the WebView inside the skin, in skin units.</td>
<th><code>0</code></th>
<td><code>Y=50</code></td>
</tr>

<tr>
<th scope="row"><code>Margin</code></th>
<td>
Inset applied to every side of the <code>X</code>/<code>Y</code>/<code>W</code>/<code>H</code> area, in skin units.<br />
Useful to leave room for a border drawn by a meter behind the WebView.
</td>
<th><code>0</code></th>
<td><code>Margin=4</code></td>
</tr>

<tr>
<th scope="row"><code>ZoomFactor</code></th>
<td>
Page zoom, applied on top of the skin's zoom.<br />
With <code>ZoomFactor=1</code> the page's CSS viewport is exactly <code>W</code>×<code>H</code> pixels (minus <code>Margin</code>) at any DPI.<br />
The name comes from WebView2's own <a href="https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2controller"><code>ZoomFactor</code></a> property. It's not Rainmeter's skin zoom (<code>[$SkinZoomFactor]</code>).<br />
See <a href="#-scaling">Scaling</a>.
</td>
<th><code>1.0</code></th>
<td><code>ZoomFactor=1.5</code></td>
</tr>

<tr>
<th scope="row"><code>MeterName</code></th>
<td>
Name of a meter whose <code>X</code>, <code>Y</code>, <code>W</code> and <code>H</code> the plugin keeps equal to the WebView area.<br />
It's updated whenever the area changes, including from JavaScript. Typically a background or border meter.
</td>
<th><code>""</code></th>
<td><code>MeterName=Background</code></td>
</tr>

<tr>
<th scope="row"><code>Hidden</code></th>
<td>
Window visibility<br />
<small>
<code>0</code> = Visible,
<code>1</code> = Hidden
</small>
</td>
<th><code>0</code></th>
<td><code>Hidden=1</code></td>
</tr>

<tr>
<th scope="row"><code>Clickthrough</code></th>
<td>
Mouse interaction mode<br />
<small>
<code>0</code> = Interactive,
<code>1</code> = Click Through,
<code>2</code> = Interactive, hold <code>CTRL</code> to click through,
<code>3</code> = Click through, hold <code>CTRL</code> to interact<br />
With <code>2</code>, hold <code>CTRL</code> to drag the skin or open the Skin Menu with <code>RMB</code>.<br />
Each measure has its own setting, even when several WebViews share a skin.<br />
See <a href="#️-clickthrough">Clickthrough</a>.
</small>
</td>
<th><code>2</code></th>
<td><code>Clickthrough=1</code></td>
</tr>

<!-- Browser Options -->

<tr>
<th colspan="4" align="center">Browser Options</th>
</tr>

<tr>
<th scope="row"><code>UserAgent</code></th>
<td>
Custom user-agent string override
</td>
<th><code>""</code></th>
<td><code>UserAgent=MyBrowser/1.0</code></td>
</tr>

<tr>
<th scope="row"><code>ZoomControl</code></th>
<td>
Allow user-controlled zoom through:<br />
<code>CTRL+SCROLL</code>, <code>CTRL + PLUS</code>, <code>CTRL + MINUS</code> and <code>CTRL + 0</code><br />
<code>0</code> = Disabled,
<code>1</code> = Enabled
</td>
<th><code>1</code></th>
<td><code>ZoomControl=0</code></td>
</tr>

<tr>
<th scope="row"><code>NewWindow</code></th>
<td>
Allow opening links in a new window<br />
<code>0</code> = Disabled,
<code>1</code> = Enabled
</td>
<th><code>0</code></th>
<td><code>NewWindow=1</code></td>
</tr>

<tr>
<th scope="row"><code>Notifications</code></th>
<td>
Override JavaScript's Notification API permission.<br />
<code>0</code> = Deny,
<code>1</code> = Allow
</td>
<th><code>0</code></th>
<td><code>Notifications=1</code></td>
</tr>

<tr>
<th scope="row"><code>AssistiveFeatures</code></th>
<td>
Allow <code>Print</code>, <code>Find</code> and <code>Caret Browsing</code> features.<br />
<code>0</code> = Disabled,
<code>1</code> = Enabled
</td>
<th><code>1</code></th>
<td><code>AssistiveFeatures=0</code></td>
</tr>

<tr>
<th scope="row"><code>DefaultFavicon</code></th>
<td>
Image returned by <code>Favicon()</code> and <code>$Favicon$</code> when the page has no icon or failed to load.<br />
Any image an Image meter can show. Paths are relative to <code>#CURRENTPATH#</code>.<br />
See <a href="#page-icon">Page Icon</a>.
</td>
<th><code>""</code></th>
<td><code>DefaultFavicon=#@#Images\Globe.png</code></td>
</tr>

<!-- JavaScript Options -->

<tr>
<th colspan="4" align="center">JavaScript Options</th>
</tr>

<tr>
<th scope="row"><code>ApiAccess</code></th>
<td>
Makes <a href="#-rainmeterapi-bridge"><code>RainmeterAPI</code></a> available to the page.<br />
<code>0</code> = Off,
<code>1</code> = Main page only,
<code>2</code> = Main page and every iframe (any origin)<br />
⚠️ A page with the API can run any bang. Only enable it for content you trust.
</td>
<th><code>0</code></th>
<td><code>ApiAccess=1</code></td>
</tr>

<tr>
<th scope="row"><code>FileAccess</code></th>
<td>
Lets local pages read and write files through the File System Access API without a permission prompt.<br />
Applies to <code>file:///</code> pages, <code>localhost</code> / <code>127.0.0.1</code> / <code>[::1]</code> and this skin's virtual host. Other sites keep the normal prompt.<br />
<code>0</code> = Ask,
<code>1</code> = Allow for local pages
</td>
<th><code>0</code></th>
<td><code>FileAccess=1</code></td>
</tr>

<tr>
<th scope="row"><code>CustomEvents</code></th>
<td>
Events sent to the page: a comma-separated list of <code>Display</code>, <code>Window</code>, <code>Input</code>, <code>Skin</code>, or <code>All</code> / <code>None</code> (case-insensitive).<br />
See <a href="#-custom-events">Custom Events</a>.
</td>
<th><code>""</code></th>
<td>
<code>CustomEvents=All</code><br />
<code>CustomEvents=Window, Input</code>
</td>
</tr>
</tbody>
</table>

> **💡 Pro Tip:** When `DynamicVariables=1`, the WebView updates smartly:
> - **URL changes** → Sets a new Home Page
> - **Size/Position changes** → Applied instantly, no flicker
> - **Visibility changes** → Instant toggle
> - All options can be updated dynamically
> - A size or position set from JavaScript (`UpdateWebViewArea`) is kept until the option itself changes

### ▶️ Measure Actions

<table>
<thead>
<tr>
<th scope="col">Action</th>
<th scope="col">Description</th>
<th scope="col">Example</th>
</tr>
</thead>

<!-- WebView State Actions -->

<tr>
<th colspan="3" align="center">WebView State Actions</th>
</tr>

<tr>
<th scope="row"><code>OnWebViewLoadAction</code></th>
<td>
   Triggers when WebView starts.
</td>
<td><code>OnWebViewLoadAction=[!Log "WebView2 loaded successfully!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnWebViewFailAction</code></th>
<td>
Triggers when WebView fails.
</td>
<td><code>OnWebViewFailAction=[!log "WebView2 failed :("]</code></td>
</tr>

<tr>
<th scope="row"><code>OnWebViewStopAction</code></th>
<td>
Triggers when WebView stops.
</td>
<td><code>OnWebViewStopAction=[!log "WebView2 has stopped!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnStateChangeAction</code></th>
<td>
Triggers when WebView initialization or navigation states change.
</td>
<td><code>OnStateChangeAction=[!UpdateMeasure #CURRENTSECTION#][!UpdateMeter CurrentState][!Redraw]</code></td>
</tr>

<!-- Navigation Actions -->

<tr>
<th colspan="3" align="center">Navigation Actions</th>
</tr>

<tr>
<th scope="row"><code>OnUrlChangeAction</code></th>
<td>
Triggers when the current URL changes.
</td>
<td><code>OnUrlChangeAction=[!UpdateMeasure #CURRENTSECTION#][!UpdateMeter CurrentURL][!Redraw]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageLoadStartAction</code></th>
<td>
Triggers when navigation starts. Runs once per navigation, even when it goes through redirects.
</td>
<td><code>OnPageLoadStartAction=[!log "Navigation has started!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageLoadingAction</code></th>
<td>
Triggers when the page starts loading.
</td>
<td><code>OnPageLoadingAction=[!log "Page is loading!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageDOMLoadAction</code></th>
<td>
Triggers when the DOM content is loaded.
</td>
<td><code>OnPageDOMLoadAction=[!log "DOM content loaded!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageFirstLoadAction</code></th>
<td>
Triggers the first time a page is loaded.
</td>
<td><code>OnPageFirstLoadAction=[!log "First time on this page!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageReloadAction</code></th>
<td>
Triggers when the page is reloaded.
</td>
<td><code>OnPageReloadAction=[!log "Page has been reloaded!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageLoadFinishAction</code></th>
<td>
Triggers when the navigation is finished.
</td>
<td><code>OnPageLoadFinishAction=[!log "Navigation has finished!"]</code></td>
</tr>

<tr>
<th scope="row"><code>OnPageLoadFailAction</code></th>
<td>
Triggers when the page fails to load, after the state changes to <code>500</code>+ and before <code>OnPageLoadFinishAction</code>.<br />
<code>$Error$</code> is the reason. See <a href="#navigation-errors">Navigation Errors</a>.
</td>
<td><code>OnPageLoadFailAction=[!log "Can't load $URL$: $Error$" Warning]</code></td>
</tr>

<!-- Page Actions -->

<tr>
<th colspan="3" align="center">Page Actions</th>
</tr>

<tr>
<th scope="row"><code>OnTitleChangeAction</code></th>
<td>
Triggers when the page's title changes.
</td>
<td><code>OnTitleChangeAction=[!SetOption PageTitle Text """$Title$"""][!UpdateMeter PageTitle][!Redraw]</code></td>
</tr>

<tr>
<th scope="row"><code>OnFaviconChangeAction</code></th>
<td>
Triggers when the page's icon changes, or the page no longer has one.<br />
See <a href="#page-icon">Page Icon</a>.
</td>
<td><code>OnFaviconChangeAction=[!UpdateMeter PageIcon][!Redraw]</code></td>
</tr>
</tbody>
</table>

> **ℹ️ How navigations are reported**
> - When a new navigation replaces one that is still loading (a clicked link, or a `Navigate` command), the first one reports nothing more: the state and the actions follow the new one.
> - `Navigate Stop` ends the navigation normally (`OnPageLoadFinishAction` runs) and isn't logged as a failure.
> - When a page fails to load, WebView2's error page retries on its own after a while. Those retries report nothing unless the page finally loads; then the usual actions run.

#### Placeholders

Every action can use these placeholders, in any letter case. The plugin replaces them with the current values when the action runs:

| Placeholder | Value |
|---|---|
| `$URL$` | The current URL |
| `$Title$` | The page's title |
| `$Error$` | Why the last navigation failed (see [Navigation Errors](#navigation-errors)); empty once a new navigation starts |
| `$Favicon$` | The path of the page's icon (see [Page Icon](#page-icon)) |

```ini
OnPageLoadFailAction=[!SetOption Status Text "Failed: $Error$"][!UpdateMeter Status][!Redraw]
```

`$URL$` and `$Title$` come from the web page. So a page can't break the bang they're in or add bangs of its own, the plugin changes some of their characters: `"` becomes `'`, `[` and `]` become `(` and `)`, and `#` becomes the full-width `＃` (so Rainmeter doesn't read it as a variable). The [section variables](#-section-variables) return the values unchanged.

#### Navigation Errors

When a page fails to load, the state becomes `500` plus the reason's number, `OnPageLoadFailAction` runs, and `$Error$` and `Error()` give the reason's name. The log gets `WebView2: Navigation failed (WebErrorStatus: N).`

| State | `$Error$` | | State | `$Error$` |
|---|---|---|---|---|
| `500` | `Unknown` | | `510` | `ConnectionReset` |
| `501` | `CertificateCommonNameIsIncorrect` | | `511` | `Disconnected` |
| `502` | `CertificateExpired` | | `512` | `CannotConnect` |
| `503` | `ClientCertificateContainsErrors` | | `513` | `HostNameNotResolved` |
| `504` | `CertificateRevoked` | | `514` | `OperationCanceled` |
| `505` | `CertificateIsInvalid` | | `515` | `RedirectFailed` |
| `506` | `ServerUnreachable` | | `516` | `UnexpectedError` |
| `507` | `Timeout` | | `517` | `ValidAuthenticationCredentialsRequired` |
| `508` | `ErrorHttpInvalidServerResponse` | | `518` | `ValidProxyAuthenticationRequired` |
| `509` | `ConnectionAborted` | | | |

The names come from WebView2's [web error status](https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/winrt/microsoft_web_webview2_core/corewebview2weberrorstatus?view=webview2-winrt-1.0.4314.35). `Navigate Stop` isn't a failure.

```ini
IfCondition=WebView2 >= 500
IfTrueAction=[!SetOption Status Text "Failed ([&WebView2:0])"][!UpdateMeter Status][!Redraw]
```

### 💥 Bang Commands

Control your WebView with Rainmeter bangs:

<table>
<thead>
<tr>
<th>Command</th>
<th>Description</th>
<th>Example</th>
</tr>
</thead>
<tbody>

<!-- WebView -->
<tr>
<th colspan="3" align="center">WebView</th>
</tr>
<tr>

<th><code>WebView Start</code></th>
<td>Starts the WebView instance.</td>
<td><code>[!CommandMeasure WebView2 "WebView Start"]</code></td>
</tr>
<tr>

<th><code>WebView Stop</code></th>
<td>Stops the WebView instance.</td>
<td><code>[!CommandMeasure WebView2 "WebView Stop"]</code></td>
</tr>
<tr>

<th><code>WebView Restart</code></th>
<td>Restarts the WebView instance.</td>
<td><code>[!CommandMeasure WebView2 "WebView Restart"]</code></td>
</tr>

<!-- Navigate -->
<tr>
<th colspan="3" align="center">Navigate</th>
</tr>
<tr>

<th><code>Navigate Home</code></th>
<td>Navigates to <code>URL</code> option.</td>
<td><code>[!CommandMeasure WebView2 "Navigate Home"]</code></td>
</tr>
<tr>

<th><code>Navigate Back</code></th>
<td>Navigates to the previous page.</td>
<td><code>[!CommandMeasure WebView2 "Navigate Back"]</code></td>
</tr>
<tr>

<th><code>Navigate Forward</code></th>
<td>Navigates to the next page.</td>
<td><code>[!CommandMeasure WebView2 "Navigate Forward"]</code></td>
</tr>
<tr>

<th><code>Navigate Reload</code></th>
<td>Reloads the current page.</td>
<td><code>[!CommandMeasure WebView2 "Navigate Reload"]</code></td>
</tr>
<tr>

<th><code>Navigate Stop</code></th>
<td>Stops any navigation.</td>
<td><code>[!CommandMeasure WebView2 "Navigate Stop"]</code></td>
</tr>
<tr>

<th><code>Navigate URL</code></th>
<td>Navigates to a URL.</td>
<td><code>[!CommandMeasure WebView2 "Navigate http://example.com"]</code></td>
</tr>

<!-- Open -->
<tr>
<th colspan="3" align="center">Open</th>
</tr>
<tr>

<th><code>Open DevTools</code></th>
<td>Opens DevTools.</td>
<td><code>[!CommandMeasure WebView2 "Open DevTools"]</code></td>
</tr>

<tr>
<th><code>Open TaskManager</code></th>
<td>Opens the web task manager. Logs a warning on WebView2 runtimes that don't support it.</td>
<td><code>[!CommandMeasure WebView2 "Open TaskManager"]</code></td>
</tr>

<!-- Execute -->
<tr>
<th colspan="3" align="center">Execute</th>
</tr>
<tr>
<th>
<code>Execute Script</code><br />
<code>Execute File.js</code><br />
</th>
<td>Executes given JS script or .js script file.<br />
Errors are written to the Rainmeter log. See <a href="#execute-errors">Execute Errors</a>.</td>
<td>
<code>[!CommandMeasure WebView2 "Execute alert('Hello Rainmeter!')"]</code> <br />
<code>[!CommandMeasure WebView2 "Execute #@#script.js"]</code>
</td>
</tr>

</tbody>
</table>

### 🧮 Section Variables

Values to use in meters and formulas. Like any section variable, they need `DynamicVariables=1` where they're used.

| Section Variable | Returns |
|---|---|
| `[WebView2:Url()]` | The current URL, the same as the measure's string value (`[&WebView2]`) |
| `[WebView2:Title()]` | The page's title |
| `[WebView2:Error()]` | Why the last navigation failed (see [Navigation Errors](#navigation-errors)); empty once a new navigation starts |
| `[WebView2:Favicon()]` | The path of the page's icon (see [Page Icon](#page-icon)) |
| `[WebView2:CanGoBack()]` | `1` when there's a page to go back to, `0` otherwise or while the WebView isn't running |
| `[WebView2:CanGoForward()]` | `1` when there's a page to go forward to, `0` otherwise |
| `[WebView2:CallJS('function', 'arg'…)]` | What a JavaScript function returns. See [Call JavaScript from Rainmeter](#call-javascript-from-rainmeter) |

The names are case-sensitive: `[WebView2:Title()]` works, `[WebView2:title()]` doesn't. They also work with the `&` syntax, e.g. `[&WebView2:Title()]` in a bang.

Unlike the [placeholders](#placeholders), they return the values unchanged. To update a meter when they change, use the matching action:

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
URL=https://www.google.com
W=800
H=600
Y=40
OnTitleChangeAction=[!UpdateMeter PageTitle][!Redraw]
OnUrlChangeAction=[!UpdateMeter Back][!Redraw]

[PageTitle]
Meter=String
Text=[WebView2:Title()]
DynamicVariables=1

; Dimmed when there's no page to go back to
[Back]
Meter=String
X=760
Text=Back
FontColor=255,255,255,(([WebView2:CanGoBack()]=1)?255:80)
LeftMouseUpAction=[!CommandMeasure WebView2 "Navigate Back"]
DynamicVariables=1
```

#### Page Icon

The plugin saves the page's icon (favicon) as a PNG file for an Image meter. `Favicon()` and `$Favicon$` give its path, and `OnFaviconChangeAction` runs whenever it changes.

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
URL=https://www.google.com
W=800
H=600
Y=24
OnFaviconChangeAction=[!UpdateMeter PageIcon][!Redraw]
; Optional: shown when the page has no icon
DefaultFavicon=#@#Images\Globe.png

[PageIcon]
Meter=Image
ImageName=[WebView2:Favicon()]
W=16
H=16
PreserveAspectRatio=1
DynamicVariables=1
```

- Icons are only saved for skins that use them: once the skin uses `Favicon()`, or when `OnFaviconChangeAction` is set.
- When the page has no icon or fails to load, `Favicon()` returns `DefaultFavicon`, or nothing when it isn't set. `DefaultFavicon` can be any image an Image meter shows; a square PNG of 16×16 or 32×32 works best.
- The icon is saved in the [user data folder](#user-data-folder)'s `Favicons\` folder, one file per skin and measure (e.g. `WebView2-MiniBrowser-WebView2-5e2a.png`), overwritten by each new icon. It's deleted when the page has no icon and when the WebView stops.

### 🗺️ Defaults Map

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2

; WebView Options
AutoStart=1
URL=""

; Virtual Host Options
HostSecurity=1
HostOrigin=1
HostPath=""

; Window Options
W=0
H=0
X=0
Y=0
Margin=0
ZoomFactor=1.0
MeterName=""
Hidden=0
Clickthrough=2

; Browser Options
UserAgent=""
ZoomControl=1
NewWindow=0
Notifications=0
AssistiveFeatures=1
DefaultFavicon=""

; JavaScript Options
ApiAccess=0
FileAccess=0
CustomEvents=""

; WebView State Actions
OnWebViewLoadAction=[]
OnWebViewFailAction=[]
OnWebViewStopAction=[]

; Navigation State Actions
OnStateChangeAction=[]
OnUrlChangeAction=[]
OnPageLoadStartAction=[]
OnPageLoadingAction=[]
OnPageDOMLoadAction=[]
OnPageFirstLoadAction=[]
OnPageReloadAction=[]
OnPageLoadFinishAction=[]
OnPageLoadFailAction=[]

; Page Actions
OnTitleChangeAction=[]
OnFaviconChangeAction=[]

; Placeholders (in any action)
$URL$ $Title$ $Error$ $Favicon$

---

; WebView Commands
[!CommandMeasure WebView2 "WebView Start"]
[!CommandMeasure WebView2 "WebView Stop"]
[!CommandMeasure WebView2 "WebView Restart"]

; Navigation Commands
[!CommandMeasure WebView2 "Navigate Home"]
[!CommandMeasure WebView2 "Navigate Back"]
[!CommandMeasure WebView2 "Navigate Forward"]
[!CommandMeasure WebView2 "Navigate Reload"]
[!CommandMeasure WebView2 "Navigate Stop"]
[!CommandMeasure WebView2 "Navigate http://www.example.com"]

; Open Commands
[!CommandMeasure WebView2 "Open DevTools"]
[!CommandMeasure WebView2 "Open TaskManager"]

; Execute Commands
[!CommandMeasure WebView2 "Execute alert('Hello Rainmeter!')"]
[!CommandMeasure WebView2 "Execute path\to\file.js"]

; Section Variables
[WebView2:Url()]
[WebView2:Title()]
[WebView2:Error()]
[WebView2:Favicon()]
[WebView2:CanGoBack()]
[WebView2:CanGoForward()]
[WebView2:CallJS('functionName', 'argument')]

; User Data Folder Path
#SETTINGSPATH#Plugins\WebView2\

```

### User Data Folder

```
📁 WebView2\
  ├── 📁 EBWebView\
  │   └── 📁 [WebView2 Data]\
  ├── 📁 Extensions\
  │   └── Extensions.ini
  │   └── 📁 MyExtension\
  │   └── 📁 MyOtherExtension\
  ├── 📁 Favicons\
  │   └── [Page icons, see Page Icon]
  └── UserSettings.ini
```

When the plugin loads for the first time, a user data folder (UDF) is created. This folder contains all the data related to WebView2.

*Path: `#SETTINGSPATH#Plugins\WebView2\`, usually `C:\Users\User\AppData\Roaming\Rainmeter\Plugins\WebView2\` (inside the Rainmeter folder for portable installs).*

> Before 1.1.0 this folder was `%TEMP%\RainmeterWebView2\`. See [Migrating from 1.0.0](#-migrating-from-100) to bring your data along.

If deleted, the folder will be re-created the next time the plugin is loaded.

To delete all your WebView2 data, it is recommended to delete `WebView2\EBWebView\` instead. This way you preserve your [User Settings File](#user-settings-file) and [Extensions](#extensions).

> **💡 IMPORTANT:**
> - Exit Rainmeter before modifying anything in this folder, failing to do so will make WebView2 instances fail to start.
> - Restart Rainmeter if this happens.

### User Settings File

There are certain settings that affect all WebView2 instances, for this reason they can't be exposed through the measure's options.

Such settings can be found in a file called `UserSettings.ini`.

*Path: `#SETTINGSPATH#Plugins\WebView2\UserSettings.ini`*

<table>
<thead>
<tr>
<th>Option</th>
<th>Description</th>
<th>Default</th>
</tr>
</thead>
<tbody>

<!-- Environment -->
<tr>
<th colspan="3" align="center">Environment Options</th>
</tr>

<tr>
<th><code>Extensions</code></th>
<td>Allows to use <a href="#extensions">extensions</a>.</td>
<th><code>false</code></th>
</tr>

<tr>
<th><code>FluentOverlayScrollBars</code></th>
<td>Enable Fluent Overlay scrollbars.</td>
<th><code>true</code></th>
</tr>

<tr>
<th><code>TrackingPrevention</code></th>
<td>Enables Microsoft Edge tracking prevention.</td>
<th><code>true</code></th>
</tr>

<tr>
<th><code>BrowserArguments</code></th>
<td>Additional command-line arguments passed to the WebView2 browser process, exactly as written.<br/>
The default lets local <code>file:///</code> pages read other local files. Separate several flags with spaces.<br/>
List of flags <a href="https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/webview-features-flags">here</a>.</td>
<th><code>--allow-file-access-from-files</code></th>
</tr>

<tr>
<th><code>BrowserLocale</code></th>
<td>Sets the browser UI locale. Use <code>system</code> to follow the OS language.<br/>
Locales need to be in the format of BCP 47 Language Tags. e.g:<br/>
<code>en-US</code> <code>es-MX</code> <code>fr-FR</code><br/>
A list of locales can be found <a href="https://appmakers.substack.com/p/bcp-47-language-codes-list"> here </a> 
</td>
<th><code>system</code></th>
</tr>

<!-- Controller -->
<tr>
<th colspan="3" align="center">Controller Options</th>
</tr>

<tr>
<th><code>PrivateMode</code></th>
<td>Enables private mode, also commonly called incognito mode.</td>
<th><code>false</code></th>
</tr>

<tr>
<th><code>ScriptLocale</code></th>
<td>
Locale used for JavaScript APIs such as date, time, and number formatting.<br/>
Use <code>system</code> to follow the OS language.<br/>
Locales need to be in the format of BCP 47 Language Tags. e.g:<br/>
<code>en-US</code> <code>es-MX</code> <code>fr-FR</code><br/>
A list of locales can be found <a href="https://appmakers.substack.com/p/bcp-47-language-codes-list"> here </a> 
</td>
<th><code>system</code></th>
</tr>

<!-- Core -->
<tr>
<th colspan="3" align="center">Core Options</th>
</tr>

<tr>
<th><code>StatusBar</code></th>
<td>Shows or hides the browser status bar.</td>
<th><code>true</code></th>
</tr>

<tr>
<th><code>PinchZoom</code></th>
<td>Enables pinch-to-zoom gestures.</td>
<th><code>true</code></th>
</tr>

<tr>
<th><code>SwipeNavigation</code></th>
<td>Enables swipe gestures for back and forward navigation.</td>
<th><code>true</code></th>
</tr>

<tr>
<th><code>SmartScreen</code></th>
<td>
Enables SmartScreen protection. <a href="https://learn.microsoft.com/en-us/legal/microsoft-edge/privacy#smartscreen">More info.</a>
</td>
<th><code>true</code></th>
</tr>

<!-- Profile -->
<tr>
<th colspan="3" align="center">Profile Options</th>
</tr>

<tr>
<th><code>DownloadsFolderPath</code></th>
<td>Custom folder path where downloaded files are saved. Empty uses the system default.</td>
<th><code></code></th>
</tr>

<tr>
<th><code>ColorScheme</code></th>
<td>Controls the browser color scheme (<code>light</code>, <code>dark</code>, or <code>system</code>).</td>
<th><code>system</code></th>
</tr>

<tr>
<th><code>PasswordAutoSave</code></th>
<td>Allows automatic saving of passwords.</td>
<th><code>false</code></th>
</tr>

<tr>
<th><code>GeneralAutoFill</code></th>
<td>Enables form autofill for non-password fields.</td>
<th><code>true</code></th>
</tr>

</tbody>
</table>

<details>
<summary>UserSettings.ini</summary>

```ini
[Environment]
Extensions = false
FluentOverlayScrollBars = true
TrackingPrevention = true
BrowserLocale = system
BrowserArguments = --allow-file-access-from-files

[Controller]
ScriptLocale = system
PrivateMode = false

[Core]
StatusBar = true
PinchZoom = true
SwipeNavigation = true
SmartScreen = true

[Profile]
DownloadsFolderPath = 
ColorScheme = system
PasswordAutoSave = false
GeneralAutoFill = true

```

</details>

### Extensions

Using extensions on WebView2 is now possible!

Unfortunately, this feature doesn't come without limitations.

**Limitations**

- Extensions' UI may not show up at all, or they may show up on the DevTools (F12) window.
- Extensions are only loaded when `Extensions=true` in `UserSettings.ini`.

> ⚠️ Important: 
> - Rainmeter must be closed while you change extensions.

*Path: `#SETTINGSPATH#Plugins\WebView2\Extensions\`*

#### Installing Extensions

To install an extension:

1. Exit Rainmeter
2. Go to `UserSettings.ini` and enable extensions -> `Extensions=true`
3. Drop an unpacked extension folder inside the `Extensions\` folder
4. Start Rainmeter 
5. Done

On Rainmeter, `WebView2: "Extension Name" extension installed.` will be logged.

Once an extension is installed, a new ini file will be created at `Extensions\Extensions.ini`, where you can control your extensions.

> ⚠️ Important:
> - Extensions must be **unpacked** folders.

#### Toggling Extensions

To enable or disable an extension:

1. Exit Rainmeter
2. Open `Extensions\Extensions.ini`
3. Find `[YourExtensionFolderName]` section
4. Set `Enabled=true` or `Enabled=false`
5. Save the file.
6. Launch Rainmeter
7. Done 

On Rainmeter, `WebView2: "Extension Name" extension enabled.` (or `disabled.`) will be logged.

#### Uninstalling Extensions

To uninstall an extension:

1. Exit Rainmeter
2. Open `Extensions\Extensions.ini`
3. Find `[YourExtensionFolderName]` section
4. Set `Uninstall=true`
5. Save the file
6. Launch Rainmeter
7. Manually remove the extension's unpacked folder from `Extensions\`
8. Done 

On Rainmeter, `WebView2: "Extension Name" extension removed.` will be logged.

> ⚠️ Important: 
> * Uninstalling an extension will automatically delete its `[section]` from `Extensions.ini`, but will **not** remove its folder from the `Extensions\` folder.
> * If the folder is not manually removed after uninstalling the extension, it will be automatically re-installed the next time you launch Rainmeter.

<details>
<summary><b>Extensions.ini</b></summary>

*Path: `#SETTINGSPATH#Plugins\WebView2\Extensions\Extensions.ini`*

```ini
[TheExtensionFolderName]
ID = theextensionid
Name = The Extension Name
Enabled = true
Uninstall = false
```

> ⚠️ Important: 
> - You can only modify `Enabled` and `Uninstall`, other options are informative only.
> - Modifying or deleting `ID` will cause the extension to be reinstalled.
> - Modifying or deleting `Name` won't do anything, the name will be restored next time the plugin loads. 

</details>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🔥 JavaScript Integration

### Lifecycle Hooks

Your JavaScript can respond to Rainmeter events:

```javascript
// Called after every navigation that loads successfully (first load, reloads and new pages)
window.OnInitialize = function() {
   console.log("🚀 WebView initialized!");
   RainmeterAPI.Bang('[!Log "🚀 WebView initialized!"]'); // needs ApiAccess=1
};

// Called on every Rainmeter update (not while the WebView is hidden)
window.OnUpdate = function() {
    const now = new Date().toLocaleTimeString();
    updateSomething(now);
};
```

> ⚠️ **Note:** The plugin looks for `OnUpdate` once per page load, right after calling `OnInitialize`. Define it while the page loads or inside `OnInitialize`; an `OnUpdate` added later (from a timer or a script loaded afterwards) isn't called until the page loads again. Pages without an `OnUpdate` cost nothing per update.

### Call JavaScript from Rainmeter

Use section variables to call any JavaScript function:

```ini
[MeterTemperature]
Meter=String
Text=Current temp: [WebView2:CallJS('getTemperature')]°C
DynamicVariables=1
```

```javascript
// In your HTML
window.getTemperature = function() {
    return 72;
};
```
Arguments are passed to the function as strings, exactly as written, and the function name can be a dotted path:

```ini
Text=[WebView2:CallJS('weather.format', 'Paris', 'C')]
```

```javascript
// receives ("Paris", "C")
window.weather = { format: (city, unit) => `${city}: 21°${unit}` };
```

> ⚠️ **Note:** JavaScript execution is asynchronous, so there's a 1-update delay between JS return and Rainmeter display. This is normal!
> Until the function answers for the first time, `CallJS` returns `0`. When the arguments change, it keeps returning the function's previous answer until the new one arrives.

### Inject JS to Web Sites

From inline one-liner strings:

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
URL=https://example.com/
W=800
H=600
OnPageLoadFinishAction=[!CommandMeasure WebView2 "Execute alert('script executed'); console.log('hola!');"]
```

From files:

```js
// @Resources\script.js

alert('script executed from file');
console.log('hola!');
```

```ini
; skin.ini

[WebView2]
Measure=Plugin
Plugin=WebView2
URL=https://example.com/
W=800
H=600
OnPageLoadFinishAction=[!CommandMeasure WebView2 "Execute #@#script.js"]
```

`Execute` treats its text as a file when it contains `\` or `/`, or ends in an extension; anything else runs as JavaScript. Only `.js` files run.

#### Execute Errors

A script that fails is never silent: the error goes to the Rainmeter log.

- **The script throws**, a syntax error included: a warning in the log, and the same message in the DevTools console, with the line and column.
  ```
  WebView2: Execute script: ReferenceError: foo is not defined (line 1, column 1)
  WebView2: Execute "C:\...\@Resources\script.js": ReferenceError: foo is not defined (line 3, column 5)
  ```
- **The file can't be run**: an error in the log that names the file.
  ```
  WebView2: Execute "C:\...\script.js": the file can't be opened (it doesn't exist or can't be read).
  WebView2: Execute "C:\...\script": the file has no extension, use a .js file.
  WebView2: Execute "C:\...\script.txt": .txt files are not supported, use a .js file.
  WebView2: Execute "C:\...\script.js": the file is empty.
  ```

On very old WebView2 Runtimes the script still runs, but the errors it throws aren't reported.

> 🔒 `Execute` and `CallJS` don't run on the browser's own pages, such as `edge://history` or `edge://downloads`. Those pages act on your browsing data, so a skin can open them but can't script them. `Execute` logs `WebView2: Execute doesn't run on the browser's own pages (edge://).` and `CallJS` returns `Error: Not available on edge:// pages`.

### Use app-region CSS Style

Dragging elements with `app-region: drag;` set up will move the skin window. Right clicking these elements also opens the Skin Menu.

```css
body {
	app-region: drag;
}

button {
	app-region: no-drag;
}
```

When using `drag` on a div or any other container, you need to manually set `no-drag` on the interactable children of that container, otherwise they won't work properly.


[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🌉 RainmeterAPI Bridge

Access Rainmeter's full power from JavaScript.

### Enable the API

The API is off by default. Turn it on for the measures whose page needs it:

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
URL=index.html
W=400
H=300
; 1 = main page, 2 = main page and every iframe
ApiAccess=1
```

The page then has a global `RainmeterAPI`. Calls are synchronous and return their value directly (`await` also works).

> ⚠️ A page with access to `RainmeterAPI` can run any bang. Don't enable it for websites you don't trust, and prefer `ApiAccess=1` unless iframes really need it.

### Read Skin Options

```javascript
// Read from your measure
const refreshRate = RainmeterAPI.ReadInt('UpdateRate', 1000);
const siteName = RainmeterAPI.ReadString('SiteName', 'Default');

// Read from other sections
const cpuUsage = RainmeterAPI.ReadStringFromSection('MeasureCPU', 'Value', '0');
```

### Execute Bangs

```javascript
// Set variables
RainmeterAPI.Bang('!SetVariable MyVar "Hello World"');

// Control skins
RainmeterAPI.Bang('!ActivateConfig "MySkin" "Variant.ini"');

// Update meters
RainmeterAPI.Bang('!UpdateMeter MeterName');
RainmeterAPI.Bang('!Redraw');
```

### Get Skin Information

```javascript
const skinName = RainmeterAPI.SkinName;
const measureName = RainmeterAPI.MeasureName;
const version = RainmeterAPI.PluginVersion; // e.g. "1.1.0"

// Replace variables
const path = RainmeterAPI.ReplaceVariables('#@#images/logo.png');

// Get variable values
const theme = RainmeterAPI.GetVariable('CurrentTheme');
```

### Window, WebView and Monitors

```javascript
// Move the skin window (screen pixels)
RainmeterAPI.Move(100, 200);

// Resize or move the WebView inside the skin (skin units): x, y, w, h, margin
RainmeterAPI.UpdateWebViewArea(0, 0, 500, 400, 0);

// Methods that return several values return them as a JSON string
const rect = JSON.parse(RainmeterAPI.GetWindowRect());   // {x, y, width, height}
const cursor = JSON.parse(RainmeterAPI.GetCursorPos());  // {x, y}
const monitor = JSON.parse(RainmeterAPI.GetMonitorFromPoint(cursor.x, cursor.y, 'nearest'));
```

### Logging

```javascript
RainmeterAPI.Log('Debug info', 'Debug');
RainmeterAPI.Log('Warning message', 'Warning');
RainmeterAPI.Log('Error occurred', 'Error');
RainmeterAPI.Log('Just a notice'); // Notice is the default
```

Levels are case-insensitive: `Error`, `Warning` (or `Warn`), `Notice`, `Debug`.

### Complete API Reference

*Units: positions on the screen (`Move`, `SetWindowRect` x/y, `GetWindowRect` x/y, `GetCursorPos`, `GetMonitorFromPoint`) are physical screen pixels. WebView sizes (`UpdateWebViewArea`, `SetWindowRect` w/h, `GetWindowRect` width/height) are skin units, like the measure's `X`/`Y`/`W`/`H`.*

**Reading Options**
- `ReadString(option, defaultValue)` → `string`
- `ReadInt(option, defaultValue)` → `number`
- `ReadDouble(option, defaultValue)` → `number`
- `ReadFormula(option, defaultValue)` → `number`
- `ReadPath(option, defaultValue)` → `string`

**Reading from Sections**
- `ReadStringFromSection(section, option, defaultValue)` → `string`
- `ReadIntFromSection(section, option, defaultValue)` → `number`
- `ReadDoubleFromSection(section, option, defaultValue)` → `number`
- `ReadFormulaFromSection(section, option, defaultValue)` → `number`

**Utility Functions**
- `ReplaceVariables(text)` → `string`
- `GetVariable(variableName)` → `string`
- `PathToAbsolute(relativePath)` → `string`
- `Bang(command)`
- `Log(message, level)`
- `GetCursorPos()` → JSON `string`: `{x, y}`
- `GetMonitorFromPoint(x, y, fallback)` → JSON `string` with the [`Display` fields](#-custom-events), or `"null"`. `fallback`: `"null"` (default), `"nearest"` or `"primary"`.

**Window & WebView**
- `Move(x, y)`: moves the skin window.
- `Drag(threshold)` → `boolean`: starts a native skin drag. See [Using Drag()](#using-drag-from-javascript).
- `SetWindowRect(x, y, w, h)`: sets the WebView size to `w`×`h` and moves the skin window to `x`, `y`.
- `GetWindowRect()` → JSON `string`: `{x, y, width, height}`, in the same units as `SetWindowRect`.
- `UpdateWebViewArea(x, y, w, h, margin)`: moves and resizes the WebView inside the skin.
- `Focus()` → `boolean`: gives the WebView keyboard focus.

**Properties**
- `MeasureName` → `string`
- `SkinName` → `string`
- `SkinWindowHandle` → `string`
- `SettingsFile` → `string`
- `PluginVersion` → `string`
- `SkinScale` → `number`: the skin's effective scale (DPI × zoom)
- `SkinDpiFactor` → `number`: the skin window's DPI as a factor, like `[$SkinDpiFactor]` (e.g. `1.25` at 125%)
- `SkinZoomFactor` → `number`: the skin's zoom as a factor, like `[$SkinZoomFactor]` (e.g. `1.5` at 150%)

**Legacy**
- `Initialize()`: does nothing; kept for older skins.
- `Update()` → `number`: `1` while the WebView is running, `0` otherwise.

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 📡 Custom Events

The plugin can tell the page when the monitor, the skin window, the user's input or the skin's settings change. Pick the events with the `CustomEvents` option and listen for a single `CustomEvents` DOM event. Custom events don't need `ApiAccess`.

The `CustomEvents` example skin shows every event as it arrives.

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
URL=index.html
W=400
H=300
CustomEvents=Display, Window, Input, Skin
; or CustomEvents=All
```

```javascript
window.addEventListener('CustomEvents', e => {
    const d = e.detail;

    switch (d.event) {
        case 'Window':
            if (d.changes.includes('size')) relayout(d.window.width, d.window.height);
            break;
        case 'Input':
            if (d.changes[0] === 'dragEnd') savePosition(d.window);
            break;
    }
});
```

**How events are delivered**

- `detail.event` is the category: `Display`, `Window`, `Input` or `Skin`.
- `detail.changes` lists everything that changed at once. One DOM event arrives per batch, never one per change. The first event of each category after a page loads has `changes: ["init"]` (except `Input`).
- Every event carries the full current values of its category. There is no `previous`: keep your own copy if you need to compare.
- Events arrive in the order they happen. While dragging, `dragMove` is limited to one every 16 ms. If `Input` is enabled, `Window` holds back position-only changes until the drag ends (`dragMove` carries the window rectangle meanwhile); otherwise it limits them to one every 16 ms.
- Each page load sends a fresh `init` for every enabled category.

### Display

The monitor the skin is on.

| Field | Description |
|---|---|
| `index` | 1-based monitor number (enumeration order, which may differ from Rainmeter's `@N`) |
| `count` | Number of monitors |
| `device` | Device name, e.g. `\\.\DISPLAY1` |
| `primary` | `true` on the primary monitor |
| `dpi`, `dpiFactor` | Effective DPI, and the same as a factor (`dpi / 96`, like `[$DisplayDpiFactor]`) |
| `refreshRate` | Refresh rate in Hz |
| `bounds`, `workArea` | `{x, y, width, height}` in screen pixels |

`changes`: `init`, `monitor`, `count`, `primary`, `dpi`, `refreshRate`, `bounds`, `workArea`

### Window

The skin window and the WebView area.

| Field | Description |
|---|---|
| `window` | Skin window `{x, y, width, height}`, screen pixels |
| `skinScale`, `skinDpiFactor`, `skinZoomFactor` | The skin's scale (DPI × zoom), DPI and zoom, as in `RainmeterAPI` |
| `visible` | `false` while the measure has `Hidden=1` |
| `area` | WebView area `{x, y, width, height, margin}`, skin units |
| `webView` | WebView rectangle `{x, y, width, height}`, physical pixels relative to the skin window |

`changes`: `init`, `position`, `size`, `scale`, `visibility`, `area`

### Input

Dragging and the Ctrl key.

Drag events (`changes`: `dragStart`, `dragMove` or `dragEnd`):

| Field | Description |
|---|---|
| `source` | `region` (app-region or Ctrl drag), `script` (`Drag()`) or `keyboard` (Move from the window menu) |
| `cursor` | `{x, y}` in screen pixels |
| `delta` | `{x, y}` moved since the drag started |
| `movement` | `{x, y}` moved since the previous drag event |
| `elapsed` | Milliseconds since the drag started |
| `window` | Skin window `{x, y, width, height}` |

A click that never moves doesn't send drag events.

Ctrl events (`changes`: `ctrl`), only while `Clickthrough` is `2` or `3`:

| Field | Description |
|---|---|
| `pressed` | `true` while either Ctrl key is held |

### Skin

Requires Rainmeter 5.0 or later. On older versions the plugin doesn't send this event.

| Field | Description |
|---|---|
| `skinScale`, `skinDpiFactor`, `skinZoomFactor` | The skin's scale (DPI × zoom), DPI and zoom, as in `RainmeterAPI` |
| `transparency` | `0`–`255`, see `!SetTransparency` |
| `clickThrough`, `draggable` | The skin's settings, `true`/`false` |
| `zPosition` | Same values as `!ZPos`: `-2` on desktop, `-1` bottom, `0` normal, `1` topmost, `2` stay topmost |

`changes`: `init`, `scale`, `transparency`, `clickThrough`, `draggable`, `zPosition`

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🖱️ Clickthrough

The WebView is a window on top of the skin. Over its area, the mouse goes either to **the page** or to **the skin** behind it. `Clickthrough` decides which.

| Value | Mouse goes to | Holding `CTRL` |
|---|---|---|
| `0` | The page | Nothing changes |
| `1` | The skin | Nothing changes |
| `2` (default) | The page | Goes to the skin while held |
| `3` | The skin | Goes to the page while held |

**"The skin" means** dragging it, the Skin Menu on right-click, and the mouse actions of meters behind the WebView (for example a `MouseScrollUpAction` on a background meter).

**Good to know**

- It's not Rainmeter's own **Click through** setting (Skin Menu → Settings). That one makes the whole skin ignore the mouse, so clicks reach the desktop. `Clickthrough` only decides between the page and the skin.
- Each measure has its own value, even when several WebViews share a skin. It can be changed at runtime with `!SetOption` and `DynamicVariables=1`.
- With `2`, `CTRL + Scroll` goes to the skin, so it doesn't zoom the page (`ZoomControl`). Use `CTRL + PLUS` / `CTRL + MINUS`, or `Clickthrough=0`.
- To drag the skin without `CTRL` while the page stays interactive, use [`app-region`](#using-app-region) or [`Drag()`](#using-drag-from-javascript).

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 📐 Scaling

Three things change how big a WebView looks. Two come from Rainmeter (5.0+) and apply to the whole skin; one is a measure option and applies to one WebView.

| | Set by | Applies to | Page layout |
|---|---|---|---|
| **DPI** | Windows' display scale (100%, 150%…) of the monitor the skin is on | The whole skin | Same |
| **Zoom** | The skin's zoom in Rainmeter | The whole skin | Same |
| `ZoomFactor` | The measure option | This WebView's page only; the area keeps its size | Changes |

**The rule:** with `ZoomFactor=1`, the page's CSS size is always `W`×`H` (minus `Margin`), whatever the DPI or Zoom. Those two only make everything bigger or smaller, so the page looks the same, just larger. `ZoomFactor` changes how much of the page fits, like `CTRL + PLUS` in a browser.

For example, with `W=300` and `ZoomFactor=2`, the WebView keeps its size, and the page is 150 CSS pixels wide, with everything twice as big.

> **ℹ️ Two "zoom factors":** the `ZoomFactor` option is named after WebView2's [`ZoomFactor`](https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/win32/icorewebview2controller) property (`put_ZoomFactor`), which zooms the page inside the WebView. It's not related to Rainmeter's skin zoom, which Rainmeter calls `[$SkinZoomFactor]` and the page reads as `RainmeterAPI.SkinZoomFactor`. The plugin multiplies the two: the zoom WebView2 gets is `ZoomFactor` × the skin's zoom.

**Which one to use**

- To make the whole skin bigger, use Rainmeter's Zoom.
- To make only the WebView bigger, multiply `W`, `H` and `ZoomFactor` by the same value: the area grows and the page keeps its layout. The Clock, Calendar, IslamicDate and Weather example skins do this with a `Scale` variable (`W=(280*#Scale#)`, `ZoomFactor=#Scale#`). `MeterName` keeps a background meter the size of the area.
- To fit a page designed for another size, such as a website, use `ZoomFactor` alone.
- Don't compensate for DPI by hand: the WebView already follows it.

**From the page**

- `RainmeterAPI.SkinDpiFactor`, `SkinZoomFactor` and `SkinScale` (DPI × Zoom) give the current values. The first two are the same as Rainmeter's `[$SkinDpiFactor]` and `[$SkinZoomFactor]` variables.
- `window.devicePixelRatio` is all three multiplied: DPI × Zoom × `ZoomFactor`.
- The page gets a `resize` event when any of them changes. With [custom events](#-custom-events), the `Window` event also reports `scale` (DPI or Zoom).
- With `ZoomControl=1`, the user can also zoom the page (`CTRL + PLUS`, `CTRL + MINUS`, `CTRL + 0`, or `CTRL + Scroll` when the page gets the mouse). That zoom applies on top of `ZoomFactor`, so `devicePixelRatio` and the page's CSS size change too, and the page gets a `resize`. Set `ZoomControl=0` to keep the page at exactly `W`×`H`.

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## ❓ How to Make a Draggable Skin

There are three ways to make WebView2 skins draggable.

### Using Clickthrough

`Clickthrough` is a powerful option that allows mouse input to pass through the WebView2 window to the skin layer behind it, effectively making the window invisible to mouse interactions.

The values `2` and `3` make `Clickthrough` toggleable by holding the `CTRL` key. See [Clickthrough](#️-clickthrough) for all the values.

**What do you need to do?** Nothing.

By default, `Clickthrough=2`. To drag the skin, simply **hold `CTRL` and drag**. This works because you are interacting directly with the skin, not with the WebView2 window.  
You can also open the Skin Menu with `CTRL + RMB`.
`BangCommand.ini` uses this method.

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
X=0
Y=0
W=500
H=500
Clickthrough=2
```

Alternatively, you can use `Clickthrough=1` if the skin is only displaying information or images. This removes the need to hold CTRL, but disables all interaction with the WebView2 window.
`Clock.ini` uses this method.

```ini
[WebView2]
Measure=Plugin
Plugin=WebView2
X=0
Y=0
W=500
H=500
Clickthrough=1
```

`Clickthrough=3` is the opposite of `2`: the skin is draggable by default, and you hold `CTRL` to interact with the page.

### Using app-region

WebView2 supports the `app-region` CSS property to define draggable and non-draggable areas on a page, allowing to drag the skin without holding `CTRL`.
This is a more advanced way to do it, but it will behave much more skin-like than the `clickthrough` way.

The property has two values:

* `drag`
* `no-drag`

---

*`app-region: drag`*

* Dragging the element moves the window
* Right-click opens the Skin Menu
* All child elements inherit this behavior

Use for non-interactive areas such as backgrounds or title bars.

```css
.titlebar {
  app-region: drag;
}
```

---

*`app-region: no-drag`*

* Disables window dragging
* Enables normal mouse interaction
* Overrides inherited `drag`

Required for buttons, inputs, sliders, and other interactive elements.

```css
.button,
input {
  app-region: no-drag;
}
```

---

*Common Pattern*

```css
.window {
  app-region: drag;
}

.controls {
  app-region: no-drag;
}
```

This keeps the window draggable while preserving UI interactivity.

You can also apply `app-region` directly in HTML using inline styles.

```html
<div class="titlebar" style="app-region: drag;">
  <span>My Skin</span>
  <button style="app-region: no-drag;">Nice Button</button>
</div>
```

In this example, the title bar remains draggable while the button stays fully interactive.

> ⚠️ `app-region` doesn't play well with scrolling content: elements scrolled out of view can keep their region over other parts of the page. For pages with scrolling lists, prefer [`Drag()`](#using-drag-from-javascript).

<details>
<summary><b>Draggable skin example</b></summary>

Load this file using a WebView2 measure with `W` and `H` set:

index.html
```html
<!DOCTYPE html>
<html>
	<style>
	body {
		background: black;
		color: white;
		display: flex;
		flex-direction: column;
		justify-content: center;
		align-items: center;
		height: 100vh;
		margin: 0;
		text-align: center;
		/* dragging magic */
		app-region: drag; 
	}
	button {
		background: green;
		color: white;
		/* no-dragging magic */
		app-region: no-drag; 
	}
	button:hover {
		background: lightgreen;
		color: black;
		cursor: pointer;
	}
	p { color: grey; }
	p:hover { color: white; }
	code { color: silver; }
	</style>
	<body>
		<h2>Draggable Skin Example</h2>
		<p>Drag the skin</p>
		<p>you can drag over everything</p>
		<button>but this button.</button>
		<p>hold <code>CTRL</code> and <code>drag</code> over the button</p>
	</body>
</html>
```

</details>

### Using Drag() from JavaScript

With `ApiAccess=1`, the page can start a native skin drag from a `mousedown` handler. Rainmeter runs the drag itself, so snapping, `KeepOnScreen`, multi-monitor DPI changes and saving the position all work as usual.

```javascript
document.addEventListener('mousedown', e => {
    // Only the primary button, and not on interactive elements
    if (e.button !== 0 || e.target.closest('button, input, select, textarea, a')) return;

    // Start dragging once the cursor moves 4 pixels; shorter presses stay normal clicks
    RainmeterAPI.Drag(4);
});
```

- `Drag(threshold)` must be called while the primary mouse button is held down.
- `threshold` is the distance in pixels (0 to 256) the cursor must move before the drag starts. `0` starts it immediately.
- It returns `true` when the drag started or is waiting for the threshold.
- With `CustomEvents=Input`, the page also gets `dragStart`, `dragMove` and `dragEnd` events, with `source: "script"`.

The `Calendar`, `YoutubePlayer`, `InformationProperty`, `JSInteraction`, `Permissions`, `ReadMeasureOption`, `ReadSectionOption` and `UtilityFunction` example skins use this method (see their `script.js`).

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## ☄️ Setting Up a Virtual Host

Some APIs and features do not function correctly when accessed via the `file:///` protocol.
 Previously, this limitation required installing an external `http-server` to enable proper behavior.
 WebView2 now provides a built-in **Virtual Host** feature, which lets a skin's pages be served from a virtual `http` or `https` URL, effectively replicating the behavior of a local web server.
 In practice, this means you can generate and use a custom virtual URL such as `https://my-skin-config-name.rm/` or `http://my-skin-config-name.rm/`.

 Virtual host names always end in `.rm`. A name without a dot makes WebView2 wait about 2 seconds before loading the page ([details](https://github.com/MicrosoftEdge/WebView2Feedback/issues/2381)).

This feature provides the following configuration options:

---

 **`HostSecurity`** (default: `1`)  
  Specifies which protocol the virtual host will use.  
  `0` - Not secure (`http`)  
  `1` - Secure (`https`)

---

 **`HostOrigin`** (default: `1`)  
  Defines which config is used as the origin for the virtual host.  
  `0` - Current config  
  `1` - Root config  

  This setting also determines how Local Storage is scoped:  
  - Using **Current config** restricts Local Storage access to the active skin (config) only.  
  - Using **Root config** allows Local Storage to be shared across all skins (configs) under the same root, which is useful for suites.

---

 **`HostPath`** (default: `""`)  
  Specifies the path to the folder containing your `file.html`.  
  Example: `HostPath = #@#`  

  When this option is set, the plugin enables the Virtual Host feature and generates a virtual URL mapped to the specified folder. The resulting URL uses a protocol defined by `HostSecurity` and a host name derived from the `HostOrigin` setting.

---

### How it works

The plugin detects that a Virtual Host should be used when the `HostPath` option points to a valid folder. Once detected, it initializes the virtual host and generates a new base `URL` that can be used to access the mapped files.

#### Example 1: Current Config as Origin (Isolated Storage)

Assume the following code belongs to the `Illustro\Clock` skin (config):

```ini
; HostSecurity:
; 0 = http  (insecure context)
; 1 = https (secure context)
; Using HTTPS allows access to APIs that may be blocked by CORS.
HostSecurity=1

; HostOrigin:
; 0 = current config only
; 1 = root config
; Using current config isolates storage to this skin
HostOrigin=0

; Folder containing the HTML and assets
HostPath=#@#

URL=index.html
```

In this case:

* The protocol is set to `https`

* The origin is derived from the current config: `Illustro\Clock`

* The `index.html` file resides in the `@Resources` folder

The generated base URL will be:

```
https://illustro-clock.rm/
```

You can navigate to the page explicitly:
```ini
URL=https://illustro-clock.rm/index.html
```

Or implicitly:
```ini
URL=index.html
```

When using a Virtual Host, the `URL` option automatically resolves relative paths against the generated virtual host URL.

Local Storage will be isolated to the `Illustro\Clock` skin, meaning it is scoped to the following origin:

```
https://illustro-clock.rm/
```

#### Example 2: Root Config as Origin (Shared Storage)

Assume the following code belongs to the Illustro\Clock skin (config):

```ini
HostSecurity=0
HostOrigin=1
HostPath=#@#Clock\

URL=clock.html
```

In this case:

* The protocol is set to `http`

* The origin is derived from the root config: `Illustro`

* The `clock.html` file resides in the `@Resources\Clock` folder

The generated base URL will be:
```
http://illustro.rm/
```

You can navigate to the page explicitly:

```ini
URL=http://illustro.rm/clock.html
```

Or implicitly:

```ini
URL=clock.html
```

Local Storage will be shared across all skins (configs) that belong to the `Illustro` root config. In other words, Local Storage is scoped to:

```
http://illustro.rm/
```

#### Practical Example

Assume the following skin structure:

```
📁 MyRootConfig\
  ├── 📁 @Resources\
  │   └── index.html
  └── MyRootConfigIni.ini
```

<details>
<summary>MyRootConfigIni.ini</summary>

```ini
[Rainmeter]
Update=1000

[WebView2]
Measure=Plugin
Plugin=WebView2
HostPath=#@#
Url=Index.html
W=300
H=300

[WebView2BG]
Meter=Image
W=300
H=300
SolidColor=0,0,0,255
```
</details>

<details>
<summary>Index.html</summary>

```html
<!DOCTYPE html>
<html>
	<style>
	body {
		color: white;
		display: flex;
		flex-direction: column;
		justify-content: center;
		align-items: center;
		height: 100vh;
		margin: 0;
		text-align: center;
	}
	</style>
	<body>
	
		<h1>Hello, Rainmeter!</h1>
		<p>This is a very simple HTML page.</p>
		<p>Hold CTRL to drag the skin</p>
		<p>Press CTRL + RMB to open SkinMenu.</p>
	
	</body>
</html>
```
</details>

After loading the skin, check the `skins` tab on the `About` window. You'll see that the measure is returning a URL as its string value, which is `https://myrootconfig.rm/Index.html`.

By default, `HostSecurity=1`, therefore, as seen on the URL, it's using the `https` protocol.

Also, `HostOrigin=1` by default, but in this example it doesn't matter given our skin's structure. This skin has only a root config, so that's the only host name we can use. Which is the `myrootconfig.rm/` part on the URL. 

If we now open `DevTools` (press F12 inside the WebView window) and go to the `Application` tab, then go to `Storage` -> `Local storage` on the left side panel, we'll see that our `https://myrootconfig.rm` origin is listed.

Clicking on our origin will show all the key-value pairs that are stored. Obviously it is empty if you haven't saved anything yet. Check the storage for `YoutubePlayer` example skin instead. 

---

Now try using this skin's structure and play with both `HostSecurity` and `HostOrigin`. 

```
📁 MyRootConfig\
  ├── 📁 @Resources\
  │   └── index.html
  ├── 📁 MyOtherConfig\
  │    └── MyOtherConfigIni.ini
  └── MyRootConfigIni.ini
```

Try setting `HostOrigin=1` on both configs, you'll see the same `https://myrootconfig.rm` origin on `DevTools` for both configs, which means they share local storage. 

If you then set `HostOrigin=0` on `MyOtherConfig`, you'll see its origin is now `https://myrootconfig-myotherconfig.rm`, which means its local storage is not shared. 

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 💡 Examples

The plugin includes ready-to-use example skins. Each one is also an example of a way to [drag a WebView2 skin](#-how-to-make-a-draggable-skin).

**Widgets**

| Skin | What it shows | Dragging |
|---|---|---|
| 🕐 **Clock** | Animated clock; format and locale toggles in the Skin Menu (`Execute`) | `Clickthrough=1` |
| 📅 **Calendar** | Month view calendar; locale toggle in the Skin Menu | `Drag()` |
| 🌙 **IslamicDate** | Islamic (Hijri) date | `Clickthrough=1` |
| ⛅ **Weather** | Weather widget | `Clickthrough=1` |
| ▶️ **YoutubePlayer** | YouTube player served from a [virtual host](#️-setting-up-a-virtual-host) | `Drag()` |

**API and feature demos**

| Skin | What it shows | Dragging |
|---|---|---|
| 💥 **BangCommand** | Every `!CommandMeasure` command and most measure options, with buttons; the page title and why a page failed to load | `Clickthrough=2` |
| 🌐 **MiniBrowser** | A small browser made of skin meters: back/forward (`CanGoBack()`), reload/stop, an address bar that also searches, the page's icon (`Favicon()`), title and errors | `Clickthrough=2` |
| 📡 **CustomEvents** | The `Display`, `Window`, `Input` and `Skin` [custom events](#-custom-events) as they arrive | `Drag()` |
| ℹ️ **InformationProperty** | `RainmeterAPI` properties such as `SkinName` and `MeasureName` | `Drag()` |
| 🔥 **JSInteraction** | `OnInitialize`, `OnUpdate` and `CallJS` | `Drag()` |
| ⚙️ **ReadMeasureOption** | Reading the measure's own options (`ReadString`, `ReadInt`…) | `Drag()` |
| 🧩 **ReadSectionOption** | Reading other sections (`ReadStringFromSection`…) | `Drag()` |
| 🔧 **UtilityFunction** | `ReplaceVariables`, `GetVariable`, `PathToAbsolute`, `Bang` and `Log` | `Drag()` |
| 🔐 **Permissions** | Browser permission requests (camera, microphone, notifications…) | `Drag()` |

**To explore examples:**
1. Install the `.rmskin` package
2. Check your Rainmeter skins folder
3. Load example skins from Rainmeter manager

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🛠️ Building from Source

### Prerequisites

- Visual Studio 2022 with C++ desktop development
- Windows SDK
- PowerShell 5.1+

### Build Steps

```bash
# Clone repository
git clone https://github.com/NSTechBytes/WebView2.git
cd WebView2

# Open in Visual Studio
start WebView2-Plugin.sln

# Build with PowerShell, giving the version to build
powershell -ExecutionPolicy Bypass -File .\Build-CPP.ps1 1.1.0
```

The version can have three numbers (`1.1.0`) or four, for pre-releases (`1.0.9.7668`). The script writes it to `WebView2\WebView2.rc` (`FILEVERSION` and `STRPRODUCTVER`) and to the `Version` line of every example skin's `[Metadata]` section, keeping each file's encoding, then builds. The version also goes to `Resources\skin_definition.json` and the output file names. Pages can read it as `RainmeterAPI.PluginVersion`.

Without a version, the script builds the version already in `WebView2.rc`, and stops if `FILEVERSION` and `STRPRODUCTVER` don't match.

### Build Output

```
📁 dist/
  ├── 📁 x64/
  │   └── WebView2.dll
  ├── 📁 x32/
  │   └── WebView2.dll
  ├── WebView2_v1.1.0_x64_x86_dll.zip
  └── WebView2_v1.1.0.rmskin
```

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🆘 Troubleshooting

### 📝 WebView Errors

The plugin writes its errors and warnings to the Rainmeter log, and every message starts with `WebView2:`. Open the log from the Rainmeter tray icon: **Debug → Log** on Rainmeter 5.0 or later, **About → Log** on older versions.

**When the WebView fails to start**, the measure's value becomes `-2` and `OnWebViewFailAction` runs. The log says why, with the error code:

```
WebView2: WebView2 Runtime is not installed.
WebView2: Failed to create webview environment. (HRESULT: 0x80070005)
WebView2: Failed to create controller (HRESULT: 0x8007139F)
```

If the runtime is missing, Rainmeter also shows a prompt once per session to download it. Other start-up failures usually go away with **Refresh skin** or a Rainmeter restart.

**Other messages**

| Message | Meaning |
|---|---|
| `Navigation failed (WebErrorStatus: N)` | The page didn't load (no connection, wrong address, certificate error…). `N` is a [WebView2 web error status](https://learn.microsoft.com/en-us/microsoft-edge/webview2/reference/winrt/microsoft_web_webview2_core/corewebview2weberrorstatus?view=webview2-winrt-1.0.4314.35) (the page lists them in hexadecimal: `13` is `0xd`, `HostNameNotResolved`). The skin can react with `OnPageLoadFailAction`; see [Navigation Errors](#navigation-errors). |
| `Failed to execute command "…" - WebView not running` | A command needs a running WebView: start it first (`WebView Start`). |
| `Already started` / `Already stopped` | `WebView Start` or `WebView Stop` was sent twice. |
| `Unknown command - …` | The `!CommandMeasure` text isn't a known [command](#-bang-commands). |
| `The Navigate command needs …` | A [command](#-bang-commands) was sent without what goes after it, e.g. `Navigate` with no URL. The message lists what it accepts. |
| `No command given` | The `!CommandMeasure` text is empty. |
| `Unknown event "…" in CustomEvents` | A misspelled name in `CustomEvents`. |
| `Some features are not available in the WebView2 runtime version currently being used.` | The WebView2 Runtime is old: update it. |

For errors in scripts run with `Execute`, see [Execute Errors](#execute-errors).

### ❌ "WebView2 Runtime is not installed"

**Solution:** Install [WebView2 Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/)

Windows 11 has it pre-installed. For Windows 10, download and run the installer.

### ❌ "Failed to create WebView2 controller"

**Try these steps:**

1. ✅ Right-click skin → **Refresh skin**
2. ✅ Restart Rainmeter completely
3. ✅ Verify WebView2 Runtime is installed
4. ✅ Check Windows Event Viewer for detailed errors

### ❌ "RainmeterAPI is not defined" in JavaScript

**Solution:**

1. Make sure the measure has `ApiAccess=1` (or `2` for iframes). The API is off by default since 1.1.0.
2. If the page is in an iframe, use `ApiAccess=2`: with `1`, only the main page gets the API.
3. Check in DevTools: `typeof RainmeterAPI` gives `"function"` when the page has the API, and `"undefined"` when it doesn't. The API is there as soon as the page's scripts run, so there's no need to wait for the page to load.

### ❌ WebView not visible

**Checklist:**

- ✅ Ensure `W` and `H` are set (they default to `0`)
- ✅ Ensure `Hidden=0` in your measure (default is 0)
- ✅ Check URL path is correct
- ✅ Verify HTML file exists
- ✅ Look for errors in Rainmeter log
- ✅ Try: `[!CommandMeasure MeasureName "Open DevTools"]` to debug

**Transparency tip:** The WebView has transparent background by default. Use `background: transparent;` in your CSS.

### ❌ A virtual host page stopped loading after updating to 1.1.0

Virtual host names now end in `.rm`. Change hard-coded URLs such as `https://myskin/index.html` to `https://myskin.rm/index.html`, or use a relative `URL` together with `HostPath`. See [Migrating from 1.0.0](#-migrating-from-100).

### ❌ Settings, extensions or logins are gone after updating to 1.1.0

The user data folder moved to `#SETTINGSPATH#Plugins\WebView2\`. Copy your old data from `%TEMP%\RainmeterWebView2\` as described in [Migrating from 1.0.0](#-migrating-from-100).

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 📄 License

<div align="center">

**MIT License** - Free to use, modify, and distribute

See [LICENSE](LICENSE) file for full details

</div>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🤝 Contributing

We welcome contributions! Here's how:

<table>
<tr>
<td align="center" width="20%">
<b>1. Fork</b><br/>
🍴<br/>
<sub>Fork this repo</sub>
</td>
<td align="center" width="20%">
<b>2. Branch</b><br/>
🌿<br/>
<sub>Create feature branch</sub>
</td>
<td align="center" width="20%">
<b>3. Code</b><br/>
💻<br/>
<sub>Make your changes</sub>
</td>
<td align="center" width="20%">
<b>4. Commit</b><br/>
📝<br/>
<sub>Commit with clear message</sub>
</td>
<td align="center" width="20%">
<b>5. PR</b><br/>
🚀<br/>
<sub>Open Pull Request</sub>
</td>
</tr>
</table>

```bash
git checkout -b feature/AmazingFeature
git commit -m 'Add some AmazingFeature'
git push origin feature/AmazingFeature
```

[⬆ Back to Quick Navigation](#-quick-navigation)

---

## 🙏 Acknowledgments

<div align="center">

Built with powerful tools and inspired by the community

**[Microsoft Edge WebView2](https://developer.microsoft.com/en-us/microsoft-edge/webview2/)** • **[Rainmeter API](https://docs.rainmeter.net/developers/plugin/plugin-anatomy/)** • **Rainmeter Community**

</div>

[⬆ Back to Quick Navigation](#-quick-navigation)

---

<div align="center">

### 💖 Made with love for the Rainmeter community

**[⬆ Back to Top](#webview2-plugin-for-rainmeter)**

![Made with Love](https://img.shields.io/badge/Made%20with-❤️-red?style=for-the-badge)

</div>