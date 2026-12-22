#pragma once
#include "config.h"

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Film Camera Tester - Dashboard</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        :root {
            --bg-deep: #0f172a;
            --bg-card: #1e293b;
            --accent-primary: #14b8a6;
            --accent-secondary: #0d9488;
            --text-primary: #f8fafc;
            --text-secondary: #94a3b8;
            --danger: #ef4444;
            --glass: rgba(30, 41, 59, 0.7);
            color-scheme: dark;
        }

        * { box-sizing: border-box; margin: 0; padding: 0; }

        body {
            font-family: system-ui, -apple-system, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
            background-color: var(--bg-deep);
            color: var(--text-primary);
            line-height: 1.6;
            overflow-x: hidden;
        }

        .container { max-width: 1200px; margin: 0 auto; padding: 1.5rem; }

        header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 2rem;
            padding-bottom: 1rem;
            border-bottom: 1px solid rgba(255,255,255,0.1);
        }

        h1 {
            font-weight: 700;
            font-size: 1.5rem;
            background: linear-gradient(to right, var(--accent-primary), var(--accent-secondary));
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
        }

        .status-badge {
            padding: 0.4rem 1rem;
            border-radius: 9999px;
            font-size: 0.8rem;
            font-weight: 700;
            background-color: rgba(20, 184, 166, 0.1);
            color: var(--accent-primary);
            border: 1px solid var(--accent-primary);
        }

        .status-badge.offline {
            color: var(--danger);
            border-color: var(--danger);
            background-color: rgba(239, 68, 68, 0.1);
        }

        .dashboard-grid {
            display: grid;
            grid-template-columns: 320px 1fr;
            gap: 1.5rem;
        }

        @media (max-width: 900px) {
            .dashboard-grid { grid-template-columns: 1fr; }
        }

        .card {
            background: var(--bg-card);
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 1rem;
            padding: 1.25rem;
            box-shadow: 0 10px 15px -3px rgba(0, 0, 0, 0.3);
            margin-bottom: 1rem;
        }

        h2 {
            font-size: 0.9rem;
            margin-bottom: 1rem;
            color: var(--text-secondary);
            text-transform: uppercase;
            letter-spacing: 0.1em;
            font-weight: 700;
        }

        .form-group { margin-bottom: 1rem; }
        label {
            display: block;
            font-size: 0.75rem;
            color: var(--text-secondary);
            margin-bottom: 0.4rem;
            font-weight: 600;
            text-transform: uppercase;
        }

        select, input:not([type="checkbox"]):not([type="radio"]) {
            width: 100%;
            background-color: #0f172a;
            border: 1px solid rgba(255, 255, 255, 0.1);
            color: var(--text-primary);
            padding: 0.6rem 0.8rem;
            border-radius: 0.5rem;
            outline: none;
            transition: all 0.2s;
            font-family: inherit;
            font-size: 0.9rem;
            color-scheme: dark;
        }

        input[type="checkbox"], input[type="radio"] {
            width: auto;
            height: auto;
            padding: 0;
            margin: 0;
            flex-shrink: 0;
            accent-color: var(--accent-primary);
            cursor: pointer;
        }

        select:focus, input:not([type="checkbox"]):not([type="radio"]):focus { border-color: var(--accent-primary); background-color: rgba(15, 23, 42, 0.6); }

        .export-section-list {
            display: flex;
            flex-direction: column;
            gap: 0.5rem;
            background: rgba(15, 23, 42, 0.6);
            padding: 0.75rem 1rem;
            border-radius: 8px;
            border: 1px solid rgba(255,255,255,0.08);
        }
        .export-section-row {
            display: flex;
            justify-content: space-between;
            align-items: center;
            gap: 0.75rem;
            font-size: 0.85rem;
            margin: 0;
            cursor: pointer;
        }
        .export-section-row.divider {
            border-top: 1px solid rgba(255,255,255,0.06);
            padding-top: 0.5rem;
        }
        .export-section-label {
            display: inline-flex;
            align-items: center;
            gap: 0.6rem;
            text-align: left;
            flex: 1;
            min-width: 0;
        }
        .export-section-badge {
            font-size: 0.75rem;
            color: var(--text-secondary);
            flex-shrink: 0;
            white-space: nowrap;
        }

        .btn-large {
            display: block;
            width: 100%;
            padding: 1.2rem;
            font-size: 1.2rem;
            border-radius: 0.75rem;
            cursor: pointer;
            text-align: center;
        }
        .btn-large:hover {
            opacity: 0.9;
        }
        option {
            background-color: #0f172a !important;
            color: var(--text-primary) !important;
        }


        .btn-settings {
            display: block;
            width: 100%;
            padding: 0.75rem;
            margin-top: 1rem;
            background: none;
            border: 1px solid var(--accent-primary);
            color: var(--accent-primary);
            border-radius: 0.5rem;
            font-weight: 700;
            font-size: 0.8rem;
            cursor: pointer;
            transition: all 0.2s;
            text-transform: uppercase;
            letter-spacing: 0.05em;
        }

        .btn-settings:hover { background-color: var(--accent-primary); color: white; }

        .summary-item {
            text-align: center;
            padding: 1.25rem;
            background: rgba(255, 255, 255, 0.02);
            border-radius: 0.75rem;
            border: 1px solid rgba(255, 255, 255, 0.05);
        }
        .summary-value { font-size: 1.5rem; font-weight: 700; color: var(--accent-primary); }
        .summary-label { font-size: 0.65rem; text-transform: uppercase; letter-spacing: 0.1em; color: var(--text-secondary); margin-bottom: 0.25rem; }

        .chart-container { position: relative; height: 320px; width: 100%; margin-top: 1rem; }

        table { width: 100%; border-collapse: separate; border-spacing: 0 0.4rem; }
        th, td { text-align: left; padding: 0.75rem 1rem; font-size: 0.85rem; }
        td { background: rgba(255, 255, 255, 0.02); }
        th { color: var(--text-secondary); font-size: 0.7rem; text-transform: uppercase; letter-spacing: 0.05em; border: none; }
        tr td:first-child { border-radius: 8px 0 0 8px; }
        tr td:last-child { border-radius: 0 8px 8px 0; }

        .modal {
            display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%;
            background-color: rgba(0, 0, 0, 0.85); z-index: 2000; justify-content: center; align-items: center;
            backdrop-filter: blur(8px);
        }
        .modal-content {
            background: var(--bg-card); padding: 2rem; border-radius: 1.25rem; width: 90%; max-width: 700px;
            box-shadow: 0 25px 50px -12px rgba(0, 0, 0, 0.6); max-height: 90vh; overflow-y: auto;
            border: 1px solid rgba(255,255,255,0.1);
        }

        .tab-bar { display: flex; gap: 0.5rem; margin-bottom: 1.5rem; border-bottom: 1px solid rgba(255,255,255,0.1); padding-bottom: 0.5rem; }
        .tab-btn {
            background: none; border: none; color: var(--text-secondary); padding: 0.5rem 1rem;
            cursor: pointer; font-weight: 700; font-size: 0.8rem; transition: all 0.2s; border-radius: 6px;
        }
        .tab-btn.active { color: var(--accent-primary); background: rgba(20, 184, 166, 0.1); }
        .tab-panel { display: none; }
        .tab-panel.active { display: block; }

        .sub-tab-bar { display: flex; gap: 0.5rem; margin-bottom: 1rem; background: rgba(0,0,0,0.2); padding: 0.3rem; border-radius: 8px; width: fit-content; }
        .sub-tab-btn {
            background: none; border: none; color: var(--text-secondary); padding: 0.4rem 1rem;
            cursor: pointer; font-weight: 600; font-size: 0.75rem; border-radius: 6px;
        }
        .sub-tab-btn.active { background: var(--accent-primary); color: white; }
        .sub-tab-panel { display: none; }
        .sub-tab-panel.active { display: block; }

        .btn-fixed-width { min-width: 100px; padding: 0.4rem; font-size: 0.75rem; font-weight: 700; }

        .focal-compact-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(260px, 1fr));
            align-items: stretch;
            gap: 0.75rem;
            margin-bottom: 0.75rem;
        }
        .focal-compact-card {
            display: flex;
            flex-direction: column;
            height: 100%;
            background: rgba(15, 23, 42, 0.45);
            border: 1px solid rgba(255,255,255,0.07);
            border-radius: 8px;
            padding: 0.6rem 0.75rem;
        }
        .focal-compact-card h4 {
            display: flex;
            justify-content: space-between;
            align-items: center;
            gap: 0.5rem;
            min-height: 1.7rem;
            font-size: 0.7rem;
            text-transform: uppercase;
            letter-spacing: 0.06em;
            color: var(--text-secondary);
            margin: 0 0 0.35rem 0;
            border-bottom: 1px solid rgba(255,255,255,0.08);
            padding-bottom: 0.2rem;
        }
        .focal-compact-table {
            width: 100%;
            border-collapse: separate;
            border-spacing: 0 0.2rem;
        }
        .focal-compact-table th, .focal-compact-table td {
            padding: 0.3rem 0.5rem;
            font-size: 0.8rem;
            white-space: nowrap;
        }
        .focal-row-highlight td {
            background: rgba(20, 184, 166, 0.12);
        }
    </style>
</head>
<body>
    <div class="container">
        <header>
            <div style="display: flex; align-items: center; gap: 0.75rem;">
                <h1>Film Camera Tester <span id="ip-address" style="font-size: 0.8rem; color: var(--text-secondary); font-weight: normal; margin-left:10px;"></span></h1>
            </div>
            <div style="display: flex; align-items: center; gap: 0.75rem;">
                <a href="https://github.com/srozum/film_camera_tester" target="_blank" rel="noopener noreferrer" class="btn-settings" style="width: auto; padding: 0.4rem 0.8rem; font-size: 0.8rem; display: flex; align-items: center; gap: 0.4rem; margin: 0; text-decoration: none; color: var(--text-primary);" title="GitHub Repository">
                    <svg width="15" height="15" viewBox="0 0 16 16" fill="currentColor" style="display: inline-block; vertical-align: middle;"><path d="M8 0C3.58 0 0 3.58 0 8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82.64-.18 1.32-.27 2-.27.68 0 1.36.09 2 .27 1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55.38A8.013 8.013 0 0016 8c0-4.42-3.58-8-8-8z"/></svg>
                    <span>GitHub</span>
                </a>
                <button class="btn-settings" id="btn-wifi-config" onclick="openWifiModal()" style="width: auto; padding: 0.4rem 0.7rem; font-size: 0.85rem; display: flex; align-items: center; justify-content: center; margin: 0;" title="Wi-Fi Settings">
                    <span>📶</span>
                </button>
                <div id="status-indicator" class="status-badge">ONLINE</div>
            </div>
        </header>

        <div id="ap-mode-banner" style="display: none; background: rgba(20, 184, 166, 0.12); border: 1px solid var(--accent-primary); border-radius: 0.5rem; padding: 0.75rem 1rem; margin-bottom: 1.5rem; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 0.5rem;">
            <div style="display: flex; align-items: center; gap: 0.6rem;">
                <span style="font-size: 1.2rem;">⚡</span>
                <div>
                    <strong style="color: var(--accent-primary); font-size: 0.9rem;">Standalone AP (Workshop Mode) Active</strong>
                    <div style="font-size: 0.75rem; color: var(--text-secondary);">Direct connection. Testing controls & measurements are fully operational.</div>
                </div>
            </div>
            <button class="btn-settings" onclick="openWifiModal()" style="width: auto; padding: 0.35rem 0.9rem; font-size: 0.75rem; margin: 0;">Connect to Home Wi-Fi</button>
        </div>

        <div class="dashboard-grid">
            <div class="left-col" id="left-col">
                <div class="card">
                    <h2>Configuration</h2>
                    <div class="form-group">
                        <label>Active Mode</label>
                        <select id="mode-select" onchange="updateSetting('mode', this.value)">
                            <option value="0">Simple</option>
                            <option value="1">Focal Vertical</option>
                            <option value="2">Focal Horizontal</option>
                            <option value="3">Light Source</option>
                            <option value="4">Exposure</option>
                            <option value="5">Series Simple</option>
                            <option value="6">Flash Simple</option>
                            <option value="7">Flash Focal</option>
                            <option value="8">Leaf Efficiency</option>
                        </select>
                    </div>
                    


                    <button class="btn-settings" id="btn-system-settings" onclick="toggleSettings(true)">System Settings</button>
                </div>

                <div class="card" id="focal-pwm-card" style="display: none; margin-top: 1rem;">
                    <h2>Focal PWM Settings</h2>
                    <div class="form-group">
                        <label for="focal-pwm-select">Light Mode</label>
                        <select id="focal-pwm-select" onchange="updateFocalPwmMode(this.value)">
                            <option value="0">Full On (No PWM)</option>
                            <option value="1">Custom PWM</option>
                        </select>
                    </div>
                    <div id="focal-pwm-custom-fields" style="display: none; flex-direction: column; gap: 1rem; border-top: 1px solid rgba(255,255,255,0.1); padding-top: 1rem;">
                        <div class="form-group">
                            <label for="focal-pwm-bits">Resolution (Bits)</label>
                            <input type="number" id="focal-pwm-bits" min="1" max="20" value="13" onchange="updateFocalPwmParams()">
                        </div>
                        <div class="form-group">
                            <label for="focal-pwm-freq">Frequency (Hz)</label>
                            <input type="number" id="focal-pwm-freq" min="1" max="1000000" value="5000" onchange="updateFocalPwmParams()">
                        </div>
                        <div class="form-group">
                            <label for="focal-pwm-duty">Duty Cycle</label>
                            <input type="number" id="focal-pwm-duty" min="0" value="8191" onchange="updateFocalPwmParams()">
                        </div>
                    </div>
                </div>

                <div id="light-source-card" class="card" style="display: none;">
                    <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.5rem;">
                        <h2 style="margin: 0; font-size: 1rem; color: var(--text-primary); letter-spacing: 0.05em;">LIGHT SOURCE CONTROLS</h2>
                    </div>

                    <div style="display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 0.4rem 1rem; margin-bottom: 2rem;">
                        <label style="font-size: 0.65rem; margin: 0; display: flex; align-items: flex-end; min-height: 1.8rem; padding-left: 0.2rem;">Light Output (EV)</label>
                        <label style="font-size: 0.65rem; margin: 0; display: flex; align-items: flex-end; min-height: 1.8rem; padding-left: 0.2rem;">EV Shift</label>
                        <label style="font-size: 0.65rem; margin: 0; display: flex; align-items: flex-end; min-height: 1.8rem; padding-left: 0.2rem;">K Value</label>

                        <select id="ls-ev-select" onchange="updateSetting('evOutput', this.value)">
                            <option value="0">EV 5</option> <option value="1">EV 6</option> <option value="2">EV 7</option>
                            <option value="3">EV 8</option> <option value="4">EV 9</option> <option value="5">EV 10</option>
                            <option value="6">EV 11</option> <option value="7">EV 12</option> <option value="8">EV 13</option>
                            <option value="9">EV 14</option> <option value="10">EV 15</option> <option value="11">EV 16</option>
                        </select>
                        <select id="ls-shift-select" onchange="updateSetting('evShift', this.value)">
                            <option value="0">0 EV</option>
                            <option value="1">+1 EV</option>
                        </select>
                        <select id="ls-k-select" onchange="updateSetting('kValue', this.value)">
                            <option value="0">12.50</option>
                            <option value="1">14.03</option>
                        </select>
                    </div>

                    <div style="border: 1px solid var(--accent-primary); background: rgba(20, 184, 166, 0.05); border-radius: 0.75rem; padding: 1.5rem 0.5rem; display: grid; grid-template-columns: 58% 42%; align-items: center; margin-bottom: 1.5rem;">
                        <div style="text-align: center; white-space: nowrap;">
                            <div class="summary-label" style="letter-spacing: 0.15em; margin-bottom: 0.5rem;">SETTINGS</div>
                            <div id="ls-ref-display" style="font-size: 0.9rem; font-weight: 600; color: var(--text-secondary); margin-bottom: 0.3rem; white-space: nowrap;">ISO: 100 | f/8</div>
                            <div id="ls-k-display" style="font-size: 0.9rem; font-weight: 700; color: var(--accent-secondary); white-space: nowrap;">K: 14.03</div>
                        </div>
                        <div style="text-align: center; white-space: nowrap;">
                            <div class="summary-label" style="letter-spacing: 0.15em; margin-bottom: 0.5rem;">NOMINAL SPEED</div>
                            <div id="ls-nominal-display" style="font-size: 2.3rem; font-weight: 700; color: var(--accent-primary); line-height: 1; white-space: nowrap;">--</div>
                        </div>
                    </div>

                    <button id="ls-main-action" class="btn btn-large" onclick="toggleMainAction()" style="margin: 0; background-color: var(--accent-primary); color: var(--bg-deep); border: none; font-weight: 800; letter-spacing: 0.1em; transition: all 0.2s;">START</button>
                </div>
            </div>

            <div class="right-col" id="right-col">
                <div class="card" id="stats-card" style="display: none;">
                    <h2>Series Summary</h2>
                    <div style="display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 1rem;">
                        <div class="summary-item" style="grid-column: span 2; border-color: var(--accent-primary); background: rgba(20, 184, 166, 0.05);">
                            <div class="summary-label">Average Speed</div>
                            <div style="display: flex; justify-content: center; align-items: baseline; gap: 1.5rem;">
                                <div id="sum-avg-speed" class="summary-value" style="font-size: 2.2rem;">--</div>
                                <div id="sum-avg-time" class="summary-value" style="font-size: 1.8rem; opacity: 0.8;">-- ms</div>
                            </div>
                        </div>
                        <div class="summary-item"><div class="summary-label">Stability (Delta)</div><div id="sum-delta" class="summary-value" style="font-size: 1.1rem; color: var(--text-primary);">-- ms</div></div>
                        <div class="summary-item"><div class="summary-label">Fastest</div><div id="sum-min" class="summary-value" style="font-size: 1.1rem; color: var(--text-primary);">--</div></div>
                        <div class="summary-item"><div class="summary-label">Slowest</div><div id="sum-max" class="summary-value" style="font-size: 1.1rem; color: var(--text-primary);">--</div></div>
                    </div>
                </div>


                <div class="card" id="results-card">
                    <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1rem;">
                        <h2>Results</h2>
                        <div style="display: flex; align-items: center; gap: 0.5rem;">
                            <input type="text" id="camera-id" placeholder="Camera ID" style="padding: 0.3rem 0.6rem; font-size: 0.8rem; width: 120px;" onchange="localStorage.setItem('fct_camera_id', this.value);">
                            <div style="display: flex; align-items: center; gap: 0.4rem; font-size: 0.75rem; color: var(--text-secondary); margin-left: 0.25rem; margin-right: 0.25rem;">
                                <label style="display: inline-flex; align-items: center; gap: 0.25rem; margin: 0; cursor: pointer; text-transform: none; font-weight: 600;">
                                    <input type="checkbox" id="phase-before" style="width: auto; height: auto; display: inline-block; margin: 0; padding: 0; background: none; border: none; cursor: pointer;" onchange="handlePhaseChange('before')"> Before Adjustment
                                </label>
                                <label style="display: inline-flex; align-items: center; gap: 0.25rem; margin: 0; cursor: pointer; text-transform: none; font-weight: 600;">
                                    <input type="checkbox" id="phase-after" style="width: auto; height: auto; display: inline-block; margin: 0; padding: 0; background: none; border: none; cursor: pointer;" onchange="handlePhaseChange('after')"> After Adjustment
                                </label>
                            </div>
                            <button id="export-csv-btn" onclick="openCsvExportModal()" class="btn-settings" style="width: auto; margin: 0; padding: 0.4rem 0.8rem; display: none;">CSV</button>
                            <button id="export-pdf-btn" onclick="openPdfExportModal()" class="btn-settings" style="width: auto; margin: 0; padding: 0.4rem 0.8rem; display: none; background: rgba(20, 184, 166, 0.15); border-color: var(--accent-primary);">📄 PDF</button>
                            <button id="clear-results-btn" onclick="clearResults()" class="btn-settings" style="width: auto; margin: 0; padding: 0.4rem 0.8rem; display: none; border-color: var(--danger); color: var(--danger);">CLEAR</button>
                        </div>
                    </div>

                    <div id="simple-plot-container" class="card" style="display: none; background: rgba(0,0,0,0.2);">
                        <div style="display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 0.5rem;">
                            <h2 style="margin:0;">Shutter Accuracy</h2>
                            <div style="display: flex; align-items: center; gap: 0.75rem;">
                                <label style="display: inline-flex; align-items: center; gap: 0.35rem; font-size: 0.75rem; color: var(--text-secondary); cursor: pointer; margin: 0; white-space: nowrap; text-transform: none;">
                                    <input type="checkbox" id="chk-simple-errbars" onchange="toggleChartErrorBars(this.checked)"> &plusmn;1&sigma; Error Bars
                                </label>
                                <div class="tab-bar" style="margin:0; border:none; padding:0;">
                                    <button id="btn-plot-chart" class="tab-btn active" onclick="switchPlotTab('chart')">Plot</button>
                                    <button id="btn-plot-table" class="tab-btn" onclick="switchPlotTab('table')">Table</button>
                                </div>
                            </div>
                        </div>
                        <div id="panel-plot-chart" class="tab-panel active"><div class="chart-container"><canvas id="simpleChart"></canvas></div></div>
                        <div id="panel-plot-table" class="tab-panel" style="overflow-x: auto;">
                            <table id="simple-summary-table">
                                <thead><tr><th>Nominal</th><th>Avg Speed</th><th>Avg Time</th><th>EV Error</th><th>Range</th><th>Std Dev</th><th>Tests</th></tr></thead>
                                <tbody></tbody>
                            </table>
                        </div>
                    </div>

                    <div id="exposure-plot-container" class="card" style="display: none; background: rgba(0,0,0,0.2);">
                        <div style="display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 0.5rem;">
                            <h2 style="margin:0;">Exposure Accuracy</h2>
                            <div style="display: flex; align-items: center; gap: 0.75rem;">
                                <label style="display: inline-flex; align-items: center; gap: 0.35rem; font-size: 0.75rem; color: var(--text-secondary); cursor: pointer; margin: 0; white-space: nowrap; text-transform: none;">
                                    <input type="checkbox" id="chk-exposure-errbars" onchange="toggleChartErrorBars(this.checked)"> &plusmn;1&sigma; Error Bars
                                </label>
                                <div class="tab-bar" style="margin:0; border:none; padding:0;">
                                    <button id="btn-plot-exposure-chart" class="tab-btn active" onclick="switchExposurePlotTab('chart')">Plot</button>
                                    <button id="btn-plot-exposure-table" class="tab-btn" onclick="switchExposurePlotTab('table')">Table</button>
                                </div>
                            </div>
                        </div>
                        <div id="panel-plot-exposure-chart" class="tab-panel active"><div class="chart-container"><canvas id="exposureChart"></canvas></div></div>
                        <div id="panel-plot-exposure-table" class="tab-panel" style="overflow-x: auto;">
                            <table id="exposure-summary-table">
                                <thead><tr><th>EV Level</th><th>EV Error</th><th>Tests</th></tr></thead>
                                <tbody></tbody>
                            </table>
                        </div>
                    </div>

                    <div id="test-count" style="margin: 1rem 0; color: var(--accent-primary); font-weight: 700; font-size: 1rem; border-left: 4px solid var(--accent-primary); padding-left: 0.75rem; display: none;">-- of -- tests</div>
                    <table id="measurements-table">
                        <thead><tr><th>#</th><th>Time</th><th>Speed</th><th>Nominal</th><th>Error</th><th>X</th></tr></thead>
                        <tbody><tr><td colspan="10" style="text-align: center; padding: 2rem; color: var(--text-secondary);">No data yet</td></tr></tbody>
                    </table>
                </div>
            </div>
        </div>
    </div>

    <div id="settings-modal" class="modal">
        <div class="modal-content">
            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.5rem;">
                <div style="display: flex; align-items: center; gap: 0.6rem;">
                    <h2 style="margin:0;">System Settings</h2>
                    <span style="font-size: 0.75rem; font-weight: 600; color: var(--text-secondary); background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.1); padding: 0.15rem 0.45rem; border-radius: 4px;">)rawliteral" SRT_VERSION_SHORT R"rawliteral(</span>
                </div>
                <button onclick="toggleSettings(false)" style="background:none; border:none; color:var(--text-secondary); cursor:pointer; font-size:1.5rem;">&times;</button>
            </div>
            <div class="tab-bar">
                <button id="btn-tab-general" class="tab-btn active" onclick="switchTab('general')">General</button>
                <button id="btn-tab-calibration" class="tab-btn" onclick="switchTab('calibration')">LED Calibration</button>
                <button id="btn-tab-diagnostics" class="tab-btn" onclick="switchTab('diagnostics')">ADC Diagnostics</button>
                <button id="btn-tab-fp-diag" class="tab-btn" onclick="switchTab('fp-diag')">FP Sensor Diagnostics</button>
                <button id="btn-tab-system" class="tab-btn" onclick="switchTab('system')">System &amp; Updates</button>
            </div>
            <div id="panel-general" class="tab-panel active"><div id="settings-list" style="display: grid; grid-template-columns: 1fr 1fr; gap: 1.5rem;"></div></div>
            <div id="panel-calibration" class="tab-panel"><div id="ledc-settings"></div></div>
            <div id="panel-diagnostics" class="tab-panel">
                <div style="display: grid; grid-template-columns: 1fr; gap: 1rem; margin-top: 1rem;">
                    <div style="background: rgba(15, 23, 42, 0.6); padding: 1.25rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.1);">
                        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom: 0.5rem;">
                            <span style="font-size: 0.85rem; color: var(--text-secondary); text-transform: uppercase; font-weight:600;">Socket A (Focal / Dot / Laser)</span>
                            <span id="diag-status-a" style="font-size: 0.8rem; padding: 0.2rem 0.6rem; border-radius: 4px; background: rgba(255,255,255,0.05); color:#94a3b8;">--</span>
                        </div>
                        <div style="display: flex; justify-content: space-between; align-items: baseline;">
                            <div>
                                <span id="diag-adc-a" style="font-size: 2.2rem; font-weight: 700; color: var(--accent-primary); font-family: monospace;">----</span>
                                <span style="color: var(--text-secondary); font-size: 0.85rem; margin-left: 0.4rem;">Raw ADC</span>
                            </div>
                            <div style="text-align: right;">
                                <span id="diag-res-a" style="font-size: 1.4rem; font-weight: 700; color: #38bdf8; font-family: monospace;">--</span>
                                <div style="color: var(--text-secondary); font-size: 0.75rem;">Calculated ID</div>
                            </div>
                        </div>
                    </div>
                    <div style="background: rgba(15, 23, 42, 0.6); padding: 1.25rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.1);">
                        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom: 0.5rem;">
                            <span style="font-size: 0.85rem; color: var(--text-secondary); text-transform: uppercase; font-weight:600;">Socket B (Exposure / Flash)</span>
                            <span id="diag-status-b" style="font-size: 0.8rem; padding: 0.2rem 0.6rem; border-radius: 4px; background: rgba(255,255,255,0.05); color:#94a3b8;">--</span>
                        </div>
                        <div style="display: flex; justify-content: space-between; align-items: baseline;">
                            <div>
                                <span id="diag-adc-b" style="font-size: 2.2rem; font-weight: 700; color: var(--accent-primary); font-family: monospace;">----</span>
                                <span style="color: var(--text-secondary); font-size: 0.85rem; margin-left: 0.4rem;">Raw ADC</span>
                            </div>
                            <div style="text-align: right;">
                                <span id="diag-res-b" style="font-size: 1.4rem; font-weight: 700; color: #38bdf8; font-family: monospace;">--</span>
                                <div style="color: var(--text-secondary); font-size: 0.75rem;">Calculated ID</div>
                            </div>
                        </div>
                    </div>
                    <div style="background: rgba(15, 23, 42, 0.6); padding: 1.25rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.1);">
                        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom: 0.5rem;">
                            <span style="font-size: 0.85rem; color: var(--text-secondary); text-transform: uppercase; font-weight:600;">Light Unit Socket</span>
                            <span id="diag-status-lu" style="font-size: 0.8rem; padding: 0.2rem 0.6rem; border-radius: 4px; background: rgba(255,255,255,0.05); color:#94a3b8;">--</span>
                        </div>
                        <div style="display: flex; justify-content: space-between; align-items: baseline;">
                            <div>
                                <span id="diag-adc-lu" style="font-size: 2.2rem; font-weight: 700; color: var(--accent-primary); font-family: monospace;">----</span>
                                <span style="color: var(--text-secondary); font-size: 0.85rem; margin-left: 0.4rem;">Raw ADC</span>
                            </div>
                            <div style="text-align: right;">
                                <span id="diag-res-lu" style="font-size: 1.4rem; font-weight: 700; color: #38bdf8; font-family: monospace;">--</span>
                                <div style="color: var(--text-secondary); font-size: 0.75rem;">Calculated ID</div>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
            <div id="panel-fp-diag" class="tab-panel">
                <div style="margin-top: 1rem; background: rgba(15, 23, 42, 0.6); padding: 1.5rem; border-radius: 12px; border: 1px solid rgba(255,255,255,0.1);">
                    <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom: 1.5rem; border-bottom: 1px solid rgba(255,255,255,0.08); padding-bottom: 0.75rem;">
                        <div>
                            <h3 style="margin:0; font-size:1.1rem; color:var(--text-primary);">Focal Plane 3-Sensor State</h3>
                            <span style="font-size:0.8rem; color:var(--text-secondary);">Real-time photodiode exposure detection (Socket A)</span>
                        </div>
                        <div style="display:flex; align-items:center; gap: 0.75rem;">
                            <button id="fp-light-toggle-btn" onclick="toggleFpLight()" style="padding: 0.35rem 0.85rem; border-radius: 6px; font-size: 0.8rem; font-weight: 600; cursor: pointer; background: rgba(255,255,255,0.05); color: var(--text-secondary); border: 1px solid rgba(255,255,255,0.15); transition: all 0.2s ease;">&#128161; Light Source: OFF</button>
                            <div id="fp-sensor-type-badge" style="font-size:0.8rem; padding: 0.35rem 0.75rem; border-radius: 6px; background: rgba(148, 163, 184, 0.1); color: #94a3b8; border: 1px solid rgba(148, 163, 184, 0.2); font-weight:600;">Checking Sensor...</div>
                        </div>
                    </div>

                    <div style="display: grid; grid-template-columns: repeat(3, 1fr); gap: 1.5rem; text-align: center;">
                        <!-- Left (A/A) -->
                        <div style="background: rgba(30, 41, 59, 0.5); padding: 1.5rem 1rem; border-radius: 10px; border: 1px solid rgba(255,255,255,0.06);">
                            <div style="min-height: 2.2rem; display: flex; align-items: center; justify-content: center; font-size: 0.85rem; font-weight: 700; color: var(--text-secondary); text-transform: uppercase; margin-bottom: 0.75rem;">LEFT (A/A)</div>
                            <div style="display: flex; justify-content: center; margin-bottom: 1.25rem;">
                                <div id="fp-circle-1" style="width: 80px; height: 80px; border-radius: 50%; background: #090d16; border: 3px solid #334155; box-shadow: inset 0 4px 10px rgba(0,0,0,0.9); transition: all 0.15s ease-out;"></div>
                            </div>
                            <div id="fp-badge-1" style="display: inline-block; font-size: 0.8rem; font-weight: 700; padding: 0.3rem 0.8rem; border-radius: 20px; background: rgba(148, 163, 184, 0.1); color: #94a3b8; margin-bottom: 0.5rem;">COVERED</div>
                            <div style="font-size: 0.75rem; color: var(--text-secondary); font-family: monospace;">GPIO 18 &bull; <span id="fp-raw-1">--</span></div>
                        </div>

                        <!-- Center (A/B) -->
                        <div style="background: rgba(30, 41, 59, 0.5); padding: 1.5rem 1rem; border-radius: 10px; border: 1px solid rgba(255,255,255,0.06);">
                            <div style="min-height: 2.2rem; display: flex; align-items: center; justify-content: center; font-size: 0.85rem; font-weight: 700; color: var(--text-secondary); text-transform: uppercase; margin-bottom: 0.75rem;">CENTER (A/B)</div>
                            <div style="display: flex; justify-content: center; margin-bottom: 1.25rem;">
                                <div id="fp-circle-2" style="width: 80px; height: 80px; border-radius: 50%; background: #090d16; border: 3px solid #334155; box-shadow: inset 0 4px 10px rgba(0,0,0,0.9); transition: all 0.15s ease-out;"></div>
                            </div>
                            <div id="fp-badge-2" style="display: inline-block; font-size: 0.8rem; font-weight: 700; padding: 0.3rem 0.8rem; border-radius: 20px; background: rgba(148, 163, 184, 0.1); color: #94a3b8; margin-bottom: 0.5rem;">COVERED</div>
                            <div style="font-size: 0.75rem; color: var(--text-secondary); font-family: monospace;">GPIO 19 &bull; <span id="fp-raw-2">--</span></div>
                        </div>

                        <!-- Right (A/C) -->
                        <div style="background: rgba(30, 41, 59, 0.5); padding: 1.5rem 1rem; border-radius: 10px; border: 1px solid rgba(255,255,255,0.06);">
                            <div style="min-height: 2.2rem; display: flex; align-items: center; justify-content: center; font-size: 0.85rem; font-weight: 700; color: var(--text-secondary); text-transform: uppercase; margin-bottom: 0.75rem;">RIGHT (A/C)</div>
                            <div style="display: flex; justify-content: center; margin-bottom: 1.25rem;">
                                <div id="fp-circle-3" style="width: 80px; height: 80px; border-radius: 50%; background: #090d16; border: 3px solid #334155; box-shadow: inset 0 4px 10px rgba(0,0,0,0.9); transition: all 0.15s ease-out;"></div>
                            </div>
                            <div id="fp-badge-3" style="display: inline-block; font-size: 0.8rem; font-weight: 700; padding: 0.3rem 0.8rem; border-radius: 20px; background: rgba(148, 163, 184, 0.1); color: #94a3b8; margin-bottom: 0.5rem;">COVERED</div>
                            <div style="font-size: 0.75rem; color: var(--text-secondary); font-family: monospace;">GPIO 21 &bull; <span id="fp-raw-3">--</span></div>
                        </div>
                    </div>

                    <div style="display: flex; justify-content: center; gap: 2rem; margin-top: 1.5rem; font-size: 0.8rem; color: var(--text-secondary);">
                        <div style="display: flex; align-items: center; gap: 0.5rem;">
                            <span style="display:inline-block; width: 14px; height: 14px; border-radius: 50%; background: #ffffff; box-shadow: 0 0 8px rgba(255,255,255,0.8);"></span>
                            <span>White = Light Exposed</span>
                        </div>
                        <div style="display: flex; align-items: center; gap: 0.5rem;">
                            <span style="display:inline-block; width: 14px; height: 14px; border-radius: 50%; background: #090d16; border: 1px solid #475569;"></span>
                            <span>Black = Dark / Covered</span>
                        </div>
                    </div>
                </div>
            </div>
            <div id="panel-system" class="tab-panel">
                <div style="display: grid; grid-template-columns: 1fr; gap: 1.25rem; margin-top: 1rem;">
                    <!-- Settings & Calibration Backup -->
                    <div style="background: rgba(15, 23, 42, 0.6); padding: 1.25rem; border-radius: 10px; border: 1px solid rgba(255,255,255,0.1);">
                        <div style="margin-bottom: 0.9rem; border-bottom: 1px solid rgba(255,255,255,0.08); padding-bottom: 0.6rem;">
                            <h3 style="margin: 0; font-size: 1rem; color: var(--text-primary);">Settings &amp; Calibration Backup</h3>
                            <span style="font-size: 0.8rem; color: var(--text-secondary);">Export or restore all tester preferences, curtain balances, and K12/K14 LED calibration tables (Wi-Fi credentials are excluded).</span>
                        </div>
                        <div style="display: flex; flex-wrap: wrap; gap: 0.75rem; align-items: center; margin-bottom: 0.75rem;">
                            <button id="btn-export-settings" onclick="exportSettingsBackup()" class="btn-settings" style="margin: 0; width: auto; padding: 0.5rem 1.1rem; background: rgba(20, 184, 166, 0.15); border-color: var(--accent-primary);">⬇ Export Settings (.json)</button>
                            <div style="display: flex; flex: 1; min-width: 240px; gap: 0.5rem; align-items: center;">
                                <input type="file" id="import-settings-file" accept=".json,application/json" style="flex: 1; font-size: 0.8rem; padding: 0.35rem; background: rgba(30, 41, 59, 0.7); border: 1px solid rgba(255,255,255,0.12); border-radius: 6px; color: var(--text-primary);">
                                <button id="btn-import-settings" onclick="importSettingsBackup()" class="btn-settings" style="margin: 0; width: auto; padding: 0.5rem 1.1rem;">⬆ Import</button>
                            </div>
                        </div>
                        <div id="settings-backup-status" style="font-size: 0.8rem; color: var(--text-secondary); min-height: 1.2rem;"></div>
                    </div>

                    <!-- Browser Firmware Update (Web OTA) -->
                    <div style="background: rgba(15, 23, 42, 0.6); padding: 1.25rem; border-radius: 10px; border: 1px solid rgba(255,255,255,0.1);">
                        <div style="display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 0.5rem; margin-bottom: 0.9rem; border-bottom: 1px solid rgba(255,255,255,0.08); padding-bottom: 0.6rem;">
                            <div>
                                <h3 style="margin: 0; font-size: 1rem; color: var(--text-primary);">Firmware Update (Browser OTA)</h3>
                                <span style="font-size: 0.8rem; color: var(--text-secondary);">Upload a compiled ESP32 <code>firmware.bin</code> file. Your NVS settings and calibration tables are preserved across updates.</span>
                            </div>
                            <span style="font-size: 0.75rem; font-weight: 600; color: var(--accent-primary); background: rgba(20, 184, 166, 0.12); border: 1px solid rgba(20, 184, 166, 0.25); padding: 0.2rem 0.55rem; border-radius: 4px;">Current: )rawliteral" SRT_FIRMWARE_VERSION R"rawliteral(</span>
                        </div>
                        <div style="display: flex; flex-wrap: wrap; gap: 0.5rem; align-items: center; margin-bottom: 0.85rem;">
                            <input type="file" id="ota-firmware-file" accept=".bin,application/octet-stream" style="flex: 1; min-width: 220px; font-size: 0.8rem; padding: 0.35rem; background: rgba(30, 41, 59, 0.7); border: 1px solid rgba(255,255,255,0.12); border-radius: 6px; color: var(--text-primary);">
                            <button id="btn-ota-upload" onclick="uploadFirmwareOta()" class="btn-settings" style="margin: 0; width: auto; padding: 0.5rem 1.25rem; background: var(--accent-primary); color: var(--bg-deep); border: none; font-weight: 700;">🚀 Upload &amp; Flash</button>
                        </div>
                        <div id="ota-progress-wrap" style="display: none; width: 100%; height: 10px; background: rgba(255,255,255,0.08); border-radius: 999px; overflow: hidden; margin-bottom: 0.5rem;">
                            <div id="ota-progress-bar" style="width: 0%; height: 100%; background: var(--accent-primary); transition: width 0.15s ease;"></div>
                        </div>
                        <div id="ota-status-msg" style="font-size: 0.8rem; color: var(--text-secondary); min-height: 1.2rem;"></div>
                    </div>
                </div>
            </div>
            <div style="margin-top: 2rem; text-align: right;">
                <button id="save-ledc-btn" onclick="saveLedcSettings()" class="btn-settings" style="display:none; width:auto; padding: 0.6rem 2rem;">Save Calibration</button>
            </div>
        </div>
    </div>

    <div id="wifi-modal" class="modal">
        <div class="modal-content" style="max-width: 480px;">
            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.5rem;">
                <div style="display: flex; align-items: center; gap: 0.5rem;">
                    <span style="font-size: 1.2rem;">📶</span>
                    <h2 style="margin: 0; font-size: 1.2rem;">Wi-Fi Configuration</h2>
                </div>
                <button onclick="closeWifiModal()" style="background: none; border: none; color: var(--text-secondary); cursor: pointer; font-size: 1.5rem;">&times;</button>
            </div>

            <div style="background: rgba(15, 23, 42, 0.6); padding: 1rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.08); margin-bottom: 1.25rem;">
                <div style="font-size: 0.75rem; color: var(--text-secondary); text-transform: uppercase; font-weight: 600; margin-bottom: 0.25rem;">Current Network</div>
                <div id="wifi-modal-current" style="font-size: 1rem; font-weight: 700; color: var(--accent-primary);">--</div>
                <div id="wifi-modal-ip" style="font-size: 0.8rem; color: var(--text-secondary); margin-top: 0.2rem;">IP: --</div>
            </div>

            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;">
                <label style="font-size: 0.85rem; font-weight: 600; margin: 0;">Nearby Wi-Fi Networks</label>
                <button id="wifi-scan-btn" onclick="scanWifiNetworks()" style="background: none; border: 1px solid rgba(255,255,255,0.2); color: var(--text-secondary); padding: 0.25rem 0.6rem; border-radius: 4px; font-size: 0.75rem; cursor: pointer;">🔄 Scan</button>
            </div>

            <div class="form-group" style="margin-bottom: 1rem;">
                <select id="wifi-ssid-select" onchange="handleSsidSelect(this.value)" style="width: 100%;">
                    <option value="">-- Click Scan to discover --</option>
                </select>
            </div>

            <div id="wifi-manual-ssid-group" class="form-group" style="display: none; margin-bottom: 1rem;">
                <label style="font-size: 0.8rem;">Manual / Hidden Network Name</label>
                <input type="text" id="wifi-manual-ssid-input" placeholder="Enter SSID" style="width: 100%;">
            </div>

            <div class="form-group" style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600;">Wi-Fi Password</label>
                <div style="position: relative;">
                    <input type="password" id="wifi-password-input" placeholder="Enter password (if secured)" style="width: 100%; padding-right: 2.5rem;">
                    <button type="button" onclick="togglePasswordVisibility()" style="position: absolute; right: 8px; top: 50%; transform: translateY(-50%); background: none; border: none; cursor: pointer; color: var(--text-secondary); font-size: 1rem;">👁️</button>
                </div>
            </div>

            <div id="wifi-status-msg" style="font-size: 0.8rem; color: var(--text-secondary); min-height: 1.4rem; margin-bottom: 1rem;"></div>

            <div style="display: flex; gap: 0.75rem;">
                <button id="wifi-connect-btn" onclick="submitWifiConnect()" class="btn-settings" style="margin: 0; flex: 1;">Save & Connect</button>
                <button onclick="closeWifiModal()" class="btn-settings" style="margin: 0; width: auto; border-color: rgba(255,255,255,0.2); color: var(--text-secondary);">Cancel</button>
            </div>
        </div>
    </div>

    <div id="pdf-export-modal" class="modal">
        <div class="modal-content" style="max-width: 500px;">
            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.25rem;">
                <div style="display: flex; align-items: center; gap: 0.5rem;">
                    <span style="font-size: 1.25rem;">📄</span>
                    <h2 style="margin: 0; font-size: 1.2rem;">Export Test Results (PDF)</h2>
                </div>
                <button onclick="closePdfExportModal()" style="background: none; border: none; color: var(--text-secondary); cursor: pointer; font-size: 1.5rem;">&times;</button>
            </div>

            <div id="pdf-validation-alert" style="display: none; background: rgba(239, 68, 68, 0.15); border: 1px solid var(--danger); border-radius: 8px; padding: 0.6rem 0.8rem; margin-bottom: 1rem; color: #fca5a5; font-size: 0.8rem; font-weight: 600;"></div>

            <div class="form-group" style="margin-bottom: 1rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: flex; justify-content: space-between;">
                    <span>Camera ID / Serial</span>
                    <span id="pdf-cam-err" style="color: var(--danger); font-size: 0.75rem; display: none;">Camera ID required</span>
                </label>
                <input type="text" id="pdf-camera-id-input" placeholder="e.g. Nikon FM2 #7219401" style="width: 100%;" oninput="syncModalCameraId(this.value)">
            </div>

            <div class="form-group" style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: flex; justify-content: space-between; margin-bottom: 0.4rem;">
                    <span>Service Phase</span>
                    <span id="pdf-phase-err" style="color: var(--danger); font-size: 0.75rem; display: none;">Please select phase</span>
                </label>
                <div style="display: flex; gap: 1.25rem; flex-wrap: wrap; background: rgba(0,0,0,0.2); padding: 0.65rem 0.85rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.08);">
                    <label style="display: inline-flex; align-items: center; gap: 0.45rem; margin: 0; font-size: 0.8rem; cursor: pointer; white-space: nowrap;">
                        <input type="radio" name="pdf-phase-radio" id="pdf-radio-before" value="before" onchange="syncModalPhase('before')"> Before Adjustment
                    </label>
                    <label style="display: inline-flex; align-items: center; gap: 0.45rem; margin: 0; font-size: 0.8rem; cursor: pointer; white-space: nowrap;">
                        <input type="radio" name="pdf-phase-radio" id="pdf-radio-after" value="after" onchange="syncModalPhase('after')"> After Adjustment
                    </label>
                </div>
            </div>

            <div class="form-group" style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: block; margin-bottom: 0.35rem;">Comments</label>
                <input type="text" id="pdf-comments-input" placeholder="Optional notes (defaults to n/a)" style="width: 100%;" oninput="syncModalComments(this.value)">
            </div>

            <div style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; margin-bottom: 0.5rem; display: block;">Sections to Include</label>
                <div class="export-section-list">
                    <label id="lbl-sec-simple" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="pdf-sec-simple" checked> Shutter Speed Accuracy
                        </span>
                        <span id="pdf-badge-simple" class="export-section-badge">--</span>
                    </label>
                    <label id="lbl-sec-focal" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="pdf-sec-focal" checked> Focal Plane Shutter & Curtains
                        </span>
                        <span id="pdf-badge-focal" class="export-section-badge">--</span>
                    </label>
                    <label id="lbl-sec-exposure" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="pdf-sec-exposure" checked> Exposure Accuracy
                        </span>
                        <span id="pdf-badge-exposure" class="export-section-badge">--</span>
                    </label>
                    <label class="export-section-row divider">
                        <span class="export-section-label">
                            <input type="checkbox" id="pdf-sec-shots" checked> Individual Shot Log
                        </span>
                        <span class="export-section-badge">Detailed tables</span>
                    </label>
                    <label class="export-section-row">
                        <span class="export-section-label" style="text-transform: none;">
                            <input type="checkbox" id="pdf-sec-errbars" onchange="toggleChartErrorBars(this.checked)"> &plusmn;1&sigma; Error Bars on Charts
                        </span>
                        <span class="export-section-badge">Optional</span>
                    </label>
                </div>
            </div>

            <div style="display: flex; gap: 0.75rem;">
                <button id="btn-generate-pdf" onclick="generatePdfReport()" class="btn-settings" style="margin: 0; flex: 1; background: var(--accent-primary); color: white;">Generate PDF</button>
                <button onclick="closePdfExportModal()" class="btn-settings" style="margin: 0; width: auto; border-color: rgba(255,255,255,0.2); color: var(--text-secondary);">Cancel</button>
            </div>
        </div>
    </div>

    <div id="csv-export-modal" class="modal">
        <div class="modal-content" style="max-width: 500px;">
            <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.25rem;">
                <div style="display: flex; align-items: center; gap: 0.5rem;">
                    <span style="font-size: 1.25rem;">📊</span>
                    <h2 style="margin: 0; font-size: 1.2rem;">Export Test Results (CSV)</h2>
                </div>
                <button onclick="closeCsvExportModal()" style="background: none; border: none; color: var(--text-secondary); cursor: pointer; font-size: 1.5rem;">&times;</button>
            </div>

            <div id="csv-validation-alert" style="display: none; background: rgba(239, 68, 68, 0.15); border: 1px solid var(--danger); border-radius: 8px; padding: 0.6rem 0.8rem; margin-bottom: 1rem; color: #fca5a5; font-size: 0.8rem; font-weight: 600;"></div>

            <div class="form-group" style="margin-bottom: 1rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: flex; justify-content: space-between;">
                    <span>Camera ID / Serial</span>
                    <span id="csv-cam-err" style="color: var(--danger); font-size: 0.75rem; display: none;">Camera ID required</span>
                </label>
                <input type="text" id="csv-camera-id-input" placeholder="e.g. Nikon FM2 #7219401" style="width: 100%;" oninput="syncModalCameraId(this.value)">
            </div>

            <div class="form-group" style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: flex; justify-content: space-between; margin-bottom: 0.4rem;">
                    <span>Service Phase</span>
                    <span id="csv-phase-err" style="color: var(--danger); font-size: 0.75rem; display: none;">Please select phase</span>
                </label>
                <div style="display: flex; gap: 1.25rem; flex-wrap: wrap; background: rgba(0,0,0,0.2); padding: 0.65rem 0.85rem; border-radius: 8px; border: 1px solid rgba(255,255,255,0.08);">
                    <label style="display: inline-flex; align-items: center; gap: 0.45rem; margin: 0; font-size: 0.8rem; cursor: pointer; white-space: nowrap;">
                        <input type="radio" name="csv-phase-radio" id="csv-radio-before" value="before" onchange="syncModalPhase('before')"> Before Adjustment
                    </label>
                    <label style="display: inline-flex; align-items: center; gap: 0.45rem; margin: 0; font-size: 0.8rem; cursor: pointer; white-space: nowrap;">
                        <input type="radio" name="csv-phase-radio" id="csv-radio-after" value="after" onchange="syncModalPhase('after')"> After Adjustment
                    </label>
                </div>
            </div>

            <div class="form-group" style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; display: block; margin-bottom: 0.35rem;">Comments</label>
                <input type="text" id="csv-comments-input" placeholder="Optional notes (defaults to n/a)" style="width: 100%;" oninput="syncModalComments(this.value)">
            </div>

            <div style="margin-bottom: 1.25rem;">
                <label style="font-size: 0.85rem; font-weight: 600; margin-bottom: 0.5rem; display: block;">Sections to Include</label>
                <div class="export-section-list">
                    <label id="csv-lbl-sec-simple" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="csv-sec-simple" checked> Shutter Speed Accuracy
                        </span>
                        <span id="csv-badge-simple" class="export-section-badge">--</span>
                    </label>
                    <label id="csv-lbl-sec-focal" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="csv-sec-focal" checked> Focal Plane Shutter & Curtains
                        </span>
                        <span id="csv-badge-focal" class="export-section-badge">--</span>
                    </label>
                    <label id="csv-lbl-sec-exposure" class="export-section-row">
                        <span class="export-section-label">
                            <input type="checkbox" id="csv-sec-exposure" checked> Exposure Accuracy
                        </span>
                        <span id="csv-badge-exposure" class="export-section-badge">--</span>
                    </label>
                    <label class="export-section-row divider">
                        <span class="export-section-label">
                            <input type="checkbox" id="csv-sec-shots" checked> Individual Shot Log
                        </span>
                        <span class="export-section-badge">Detailed tables</span>
                    </label>
                </div>
            </div>

            <div style="display: flex; gap: 0.75rem;">
                <button id="btn-generate-csv" onclick="generateCsvExport()" class="btn-settings" style="margin: 0; flex: 1; background: var(--accent-primary); color: white;">Export CSV</button>
                <button onclick="closeCsvExportModal()" class="btn-settings" style="margin: 0; width: auto; border-color: rgba(255,255,255,0.2); color: var(--text-secondary);">Cancel</button>
            </div>
        </div>
    </div>

    <script>
        const FIELD_DEFINITIONS = {
            sound: { label: "Sound", options: [ {v: 0, l: "Off"}, {v: 1, l: "On"} ] },
            speeds: { label: "Speeds Range", options: [ {v: 0, l: "Old"}, {v: 1, l: "New"}, {v: 2, l: "Log"} ] },
            series: { label: "Test Series", options: [ {v: 3, l: "3"}, {v: 5, l: "5"}, {v: 10, l: "10"}, {v: 20, l: "20"} ] },
            scroll: { label: "Scroll", options: [ {v: 0, l: "Natural"}, {v: 1, l: "Classic"} ] },
            frameWidth: { label: "Frame Width", options: [ {v: 30, l: "30mm"}, {v: 32, l: "32mm"}, {v: 34, l: "34mm"}, {v: 36, l: "36mm"} ] },
            frameHeight: { label: "Frame Height", options: [ {v: 20, l: "20mm"}, {v: 22, l: "22mm"}, {v: 24, l: "24mm"} ] },
            kValue: { label: "K Value", options: [ {v: 0, l: "12.50"}, {v: 1, l: "14.03"} ] },
            evShift: { label: "EV Shift", options: [ {v: 0, l: "0EV"}, {v: 1, l: "+1EV"} ] },
            openingBalance: { label: "Op. Balance", type: "number" },
            closingBalance: { label: "Cl. Balance", type: "number" },
            sensorType: { label: "Sensor Type", options: [ {v: 0, l: "PIC0103SL"}, {v: 1, l: "PIC0903SL"} ] },
            simpleType: { label: "Simple Mode", options: [ {v: 0, l: "Focal"}, {v: 1, l: "Leaf"} ] },
            focalMath: { label: "Focal Math", options: [ {v: 0, l: "Pure"}, {v: 1, l: "Legacy"} ] }
        };

        const TESTER_FIRMWARE_VERSION = ")rawliteral" SRT_FIRMWARE_VERSION R"rawliteral(";
        let socket, currentSettings = {}, sessionHistory = [], currentMode = -1, k12Data = [], k14Data = [], simpleChart, exposureChart, activePreview = null, lastFocalResult = null;
        try { const h = localStorage.getItem('fct_history'); if (h) sessionHistory = JSON.parse(h); } catch(e){}

        let wsWatchdog = null;
        let isTesterRunning = false;
        function resetWsWatchdog() {
            if (wsWatchdog) clearTimeout(wsWatchdog);
            const timeoutMs = isTesterRunning ? 75000 : 25000;
            wsWatchdog = setTimeout(() => {
                if (socket && socket.readyState === 1) {
                    try { socket.close(); } catch (e) {}
                }
            }, timeoutMs);
        }

        function connectWS() {
            socket = new WebSocket(`ws://${window.location.host}/ws`);
            socket.onopen = () => {
                document.getElementById('status-indicator').innerText = 'ONLINE';
                document.getElementById('status-indicator').classList.remove('offline');
                resetWsWatchdog();
            };
            socket.onclose = () => {
                isTesterRunning = false;
                if (wsWatchdog) { clearTimeout(wsWatchdog); wsWatchdog = null; }
                document.getElementById('status-indicator').innerText = 'OFFLINE';
                document.getElementById('status-indicator').classList.add('offline');
                setTimeout(connectWS, 3000);
            };
            socket.onmessage = (e) => {
                resetWsWatchdog();
                const d = JSON.parse(e.data);
                if (d.type === 'ping') return;
                if (d.type === 'status') handleStatus(d);
                else if (d.type === 'settings') { currentSettings = d; handleSettings(d); }
                else if (d.type === 'fp_diag') handleFpDiag(d);
            };
        }

        function sendCommand(cmd) {
            if (socket && socket.readyState === 1) socket.send(JSON.stringify({command: cmd}));
        }

        function toggleMainAction() {
            if (document.getElementById('ls-main-action').innerText.includes('START')) sendCommand('start');
            else sendCommand('stop');
        }

        function updateSetting(n, v, f) {
            let val = f ? Math.min(200, Math.max(0, Math.round(parseFloat(v)*100)+100)) : parseInt(v);
            if (socket && socket.readyState === 1) socket.send(JSON.stringify({setting: n, value: val}));
        }

        function updateFocalPwmMode(val) {
            const mode = parseInt(val);
            if (socket && socket.readyState === 1) {
                socket.send(JSON.stringify({setting: 'focalPwmMode', value: mode}));
            }
            document.getElementById('focal-pwm-custom-fields').style.display = (mode === 1) ? 'flex' : 'none';
        }

        function updateFocalPwmParams() {
            const bits = parseInt(document.getElementById('focal-pwm-bits').value) || 13;
            const freq = parseInt(document.getElementById('focal-pwm-freq').value) || 5000;
            let duty = parseInt(document.getElementById('focal-pwm-duty').value) || 0;
            
            const maxDuty = (1 << bits) - 1;
            if (duty > maxDuty) {
                duty = maxDuty;
                document.getElementById('focal-pwm-duty').value = duty;
            }
            document.getElementById('focal-pwm-duty').max = maxDuty;

            if (socket && socket.readyState === 1) {
                socket.send(JSON.stringify({setting: 'focalPwmBits', value: bits}));
                socket.send(JSON.stringify({setting: 'focalPwmFreq', value: freq}));
                socket.send(JSON.stringify({setting: 'focalPwmDuty', value: duty}));
            }
        }

        function handleStatus(data) {
            console.log("WebSocket Status Update:", data);
            if (data.running !== undefined) {
                isTesterRunning = !!data.running;
                resetWsWatchdog();
            }
            if (data.mode != currentMode) {
                currentMode = data.mode;
                if (currentMode == 1 || currentMode == 2) {
                    const fh = sessionHistory.filter(m => m._mode == currentMode);
                    lastFocalResult = fh.length > 0 ? fh[0] : null;
                } else {
                    lastFocalResult = null;
                }
            }
            document.getElementById('ip-address').innerText = data.ip || '';
            const banner = document.getElementById('ap-mode-banner');
            const wifiModalCurrent = document.getElementById('wifi-modal-current');
            const wifiModalIp = document.getElementById('wifi-modal-ip');
            if (data.ap_mode) {
                if (banner) banner.style.display = 'flex';
                if (wifiModalCurrent) wifiModalCurrent.innerText = 'Standalone AP (FilmCameraTester-AP)';
                if (wifiModalIp) wifiModalIp.innerText = 'IP: 192.168.4.1 (Workshop Mode)';
            } else {
                if (banner) banner.style.display = 'none';
                if (wifiModalCurrent) wifiModalCurrent.innerText = data.wifi_ssid ? `Connected to "${data.wifi_ssid}"` : 'Connected';
                if (wifiModalIp) wifiModalIp.innerText = `IP: ${data.ip || '--'}`;
            }
            const ms = document.getElementById('mode-select'); if (ms && ms.value != data.mode) ms.value = data.mode;
            
            const focalCard = document.getElementById('focal-pwm-card');
            if (focalCard) {
                if (data.mode == 1 || data.mode == 2) {
                    focalCard.style.display = 'block';
                } else {
                    focalCard.style.display = 'none';
                }
                const inputs = focalCard.querySelectorAll('select, input');
                inputs.forEach(input => {
                    input.disabled = data.running || false;
                    input.style.opacity = data.running ? "0.5" : "1";
                });
            }

            // Light Source Card
            const lsCard = document.getElementById('light-source-card');
            const resCard = document.getElementById('results-card');
            const leftCol = document.getElementById('left-col');
            const rightCol = document.getElementById('right-col');
            
            if (data.mode == 3 || data.mode == 4) {
                lsCard.style.display = 'block';
                if (data.mode == 3) {
                    resCard.style.display = 'none';
                    if (rightCol && lsCard.parentNode !== rightCol) {
                        rightCol.insertBefore(lsCard, rightCol.firstChild);
                    }
                } else {
                    resCard.style.display = 'block';
                    if (leftCol && lsCard.parentNode !== leftCol) {
                        const focalCard = document.getElementById('focal-pwm-card');
                        leftCol.insertBefore(lsCard, focalCard);
                    }
                }
                

                
                document.getElementById('ls-ref-display').innerText = `ISO: 100 | f/${data.mode == 3 ? '8' : '5.6'}`;
                document.getElementById('ls-k-display').innerText = `K: ${currentSettings.kValue ? '14.03' : '12.50'}`;
                
                const evBase = (data.result && data.result.ev_setting !== undefined) ? data.result.ev_setting : 5;
                if (document.getElementById('ls-ev-select').value != (evBase - 5)) document.getElementById('ls-ev-select').value = (evBase - 5);
                
                if (document.getElementById('ls-shift-select').value != (currentSettings.evShift || 0)) document.getElementById('ls-shift-select').value = currentSettings.evShift || 0;
                if (document.getElementById('ls-k-select').value != (currentSettings.kValue || 0)) document.getElementById('ls-k-select').value = currentSettings.kValue || 0;
                
                if (data.result && data.result.nominal) {
                    document.getElementById('ls-nominal-display').innerText = data.result.nominal;
                }
                
                const btn = document.getElementById('ls-main-action');
                if (data.running) {
                    btn.innerText = 'STOP'; btn.style.backgroundColor = 'rgba(239, 68, 68, 0.1)'; btn.style.color = 'var(--danger)'; btn.style.border = '1px solid var(--danger)';
                } else {
                    btn.innerText = 'START'; btn.style.backgroundColor = 'var(--accent-primary)'; btn.style.color = 'var(--bg-deep)'; btn.style.border = 'none';
                }
            } else {
                lsCard.style.display = 'none';
                resCard.style.display = 'block';
            }

            if (data.new_measurement && data.result && [0,1,2,4,5].includes(data.mode)) {
                try {
                    const r = data.result; r._mode = data.mode; r._id = Date.now();
                    sessionHistory.unshift(r); if (sessionHistory.length > 500) sessionHistory.pop();
                    localStorage.setItem('fct_history', JSON.stringify(sessionHistory));
                    if (data.mode == 1 || data.mode == 2) {
                        lastFocalResult = r;
                    }
                } catch(e) { console.error("Error saving history:", e); }
            }

            try { renderTable(data); } catch(e) { console.error("Error renderTable:", e); }
            try { updatePlots(); } catch(e) { console.error("Error updatePlots:", e); }
            if (data.mode == 5) {
                try { updateSeriesSummary(); } catch(e) { console.error("Error updateSeriesSummary:", e); }
            }


            // Disable configuration during test
            const modeSelect = document.getElementById('mode-select');
            const sysBtn = document.getElementById('btn-system-settings');
            if (modeSelect) modeSelect.disabled = data.running || false;
            if (sysBtn) {
                sysBtn.disabled = data.running || false;
                sysBtn.style.opacity = data.running ? "0.4" : "1";
                sysBtn.style.pointerEvents = data.running ? "none" : "auto";
                sysBtn.style.cursor = data.running ? "not-allowed" : "pointer";
            }

            if (data.mode != 5) {
                document.getElementById('stats-card').style.display = 'none';
            }
            
            const tc = document.getElementById('test-count');
            if (data.mode == 5) { tc.style.display = 'block'; tc.innerText = `${data.tests_taken || 0} of ${data.total_tests || 0} tests`; }
            else tc.style.display = 'none';

            // Live ADC Diagnostics update
            if (data.adc_socket_a !== undefined) {
                const elA = document.getElementById('diag-adc-a');
                if (elA) elA.innerText = data.adc_socket_a;
                const elResA = document.getElementById('diag-res-a');
                if (elResA) elResA.innerText = adcToResistance(data.adc_socket_a);
                const elStatA = document.getElementById('diag-status-a');
                if (elStatA) {
                    elStatA.innerText = data.socket_a_name || (data.socket_a_connected ? "CONNECTED" : "OPEN / EMPTY");
                    elStatA.style.color = data.socket_a_connected ? "#22c55e" : "#94a3b8";
                }
            }
            if (data.adc_socket_b !== undefined) {
                const elB = document.getElementById('diag-adc-b');
                if (elB) elB.innerText = data.adc_socket_b;
                const elResB = document.getElementById('diag-res-b');
                if (elResB) elResB.innerText = adcToResistance(data.adc_socket_b);
                const elStatB = document.getElementById('diag-status-b');
                if (elStatB) {
                    elStatB.innerText = data.socket_b_name || (data.socket_b_connected ? "CONNECTED" : "OPEN / EMPTY");
                    elStatB.style.color = data.socket_b_connected ? "#22c55e" : "#94a3b8";
                }
            }
            if (data.adc_light_unit !== undefined) {
                const elLu = document.getElementById('diag-adc-lu');
                if (elLu) elLu.innerText = data.adc_light_unit;
                const elResLu = document.getElementById('diag-res-lu');
                if (elResLu) elResLu.innerText = adcToResistance(data.adc_light_unit);
                const elStatLu = document.getElementById('diag-status-lu');
                if (elStatLu) {
                    elStatLu.innerText = data.light_unit_connected ? "LIGHT UNIT #2" : "OPEN / EMPTY";
                    elStatLu.style.color = data.light_unit_connected ? "#22c55e" : "#94a3b8";
                }
            }

            // Update FP sensor detection badge in FP Diagnostics
            const fpBadge = document.getElementById('fp-sensor-type-badge');
            if (fpBadge) {
                if (data.socket_a_connected) {
                    fpBadge.innerText = (data.socket_a_name || "Sensor Detected") + " Connected";
                    fpBadge.style.color = "#22c55e";
                    fpBadge.style.background = "rgba(34, 197, 94, 0.1)";
                    fpBadge.style.borderColor = "rgba(34, 197, 94, 0.2)";
                } else {
                    fpBadge.innerText = "No Sensor Connected";
                    fpBadge.style.color = "#ef4444";
                    fpBadge.style.background = "rgba(239, 68, 68, 0.1)";
                    fpBadge.style.borderColor = "rgba(239, 68, 68, 0.2)";
                }
            }

            const hasAnyResults = sessionHistory.length > 0 || (lastFocalResult !== null);
            document.getElementById('export-csv-btn').style.display = hasAnyResults ? 'inline-block' : 'none';
            const pdfBtn = document.getElementById('export-pdf-btn');
            if (pdfBtn) pdfBtn.style.display = hasAnyResults ? 'inline-block' : 'none';
            document.getElementById('clear-results-btn').style.display = hasAnyResults ? 'inline-block' : 'none';
        }

        function adcToResistance(raw) {
            if (raw === undefined || raw === null || isNaN(raw)) return "--";
            if (raw >= 3950) return "Open / None";
            if (raw < 100) return "0 \u03A9 (Short)";

            const curve = [
                [0, 0],
                [1670, 1000],
                [1884, 1200],
                [2511, 2000],
                [2890, 2700],
                [3403, 4700],
                [3650, 6800],
                [4000, 10000]
            ];

            let ohms = 0;
            if (raw <= curve[0][0]) {
                ohms = 0;
            } else if (raw >= curve[curve.length - 1][0]) {
                return "> 10 k\u03A9";
            } else {
                for (let i = 0; i < curve.length - 1; i++) {
                    if (raw >= curve[i][0] && raw <= curve[i + 1][0]) {
                        const fraction = (raw - curve[i][0]) / (curve[i + 1][0] - curve[i][0]);
                        ohms = curve[i][1] + fraction * (curve[i + 1][1] - curve[i][1]);
                        break;
                    }
                }
            }

            if (ohms >= 1000) {
                return (ohms / 1000).toFixed(2) + " k\u03A9";
            }
            return Math.round(ohms) + " \u03A9";
        }

        function formatTime(us) {
            if (us === undefined || isNaN(us) || us === null) return '--';
            let ms = us / 1000.0;
            if (ms < 1) return us.toFixed(1) + ' \u00B5s';
            if (ms < 100) return ms.toFixed(2) + ' ms';
            if (ms < 1000) return ms.toFixed(1) + ' ms';
            return (ms / 1000.0).toFixed(3) + ' s';
        }

        function formatSpeed(us) {
            if (us === undefined || isNaN(us) || us === null || us <= 0) return '--';
            let ms = us / 1000.0;
            if (ms > 700) return (ms/1000).toFixed(2) + 's';
            return '1/' + (1000.0/ms).toFixed(ms > 100 ? 1 : 0);
        }

        function getAccuracyColor(err) {
            if (err === undefined || isNaN(err) || err === null) return 'var(--text-secondary)';
            const v = Math.abs(err);
            if (v <= 0.11) return '#22c55e';
            if (v <= 0.31) return '#f59e0b';
            return '#ef4444';
        }

        function copyTextToClipboard(text, onSuccess, onError) {
            if (navigator.clipboard && window.isSecureContext) {
                navigator.clipboard.writeText(text).then(onSuccess).catch(() => {
                    fallbackCopyText(text, onSuccess, onError);
                });
            } else {
                fallbackCopyText(text, onSuccess, onError);
            }
        }

        function fallbackCopyText(text, onSuccess, onError) {
            try {
                const textArea = document.createElement("textarea");
                textArea.value = text;
                textArea.style.position = "fixed";
                textArea.style.top = "0";
                textArea.style.left = "0";
                textArea.style.width = "2em";
                textArea.style.height = "2em";
                textArea.style.padding = "0";
                textArea.style.border = "none";
                textArea.style.outline = "none";
                textArea.style.boxShadow = "none";
                textArea.style.background = "transparent";
                document.body.appendChild(textArea);
                textArea.focus();
                textArea.select();
                const successful = document.execCommand('copy');
                document.body.removeChild(textArea);
                if (successful) {
                    if (onSuccess) onSuccess();
                } else {
                    if (onError) onError(new Error("execCommand copy failed"));
                }
            } catch (err) {
                if (onError) onError(err);
            }
        }

        function copyFocalJson() {
            if (!lastFocalResult) return;
            const jsonStr = JSON.stringify(lastFocalResult, null, 2);
            copyTextToClipboard(jsonStr, () => {
                const btn = document.getElementById('btn-copy-focal-json');
                if (btn) {
                    const orig = btn.innerText;
                    btn.innerText = '✓ Copied!';
                    btn.style.background = 'rgba(34, 197, 94, 0.2)';
                    btn.style.borderColor = '#22c55e';
                    btn.style.color = '#22c55e';
                    setTimeout(() => {
                        btn.innerText = orig;
                        btn.style.background = 'rgba(20, 184, 166, 0.15)';
                        btn.style.borderColor = 'var(--accent-primary)';
                        btn.style.color = 'var(--accent-primary)';
                    }, 1500);
                }
            }, (e) => {
                alert('Copy failed: ' + e);
            });
        }

        function copyFocalMarkdown() {
            if (!lastFocalResult) return;
            const fr = lastFocalResult;
            const raw = fr.raw || {};
            const nv = fr.nvram_balance || {};
            const off = fr.offsets || {};
            const errA = (fr.ev_error_a > 0 ? '+' : '') + (fr.ev_error_a !== undefined ? fr.ev_error_a.toFixed(2) : '0.00') + ' EV';
            const errB = (fr.ev_error_b > 0 ? '+' : '') + (fr.ev_error_b !== undefined ? fr.ev_error_b.toFixed(2) : '0.00') + ' EV';
            const errC = (fr.ev_error_c > 0 ? '+' : '') + (fr.ev_error_c !== undefined ? fr.ev_error_c.toFixed(2) : '0.00') + ' EV';

            let md = `### Focal Plane Shutter Test: ${fr.nominal || 'Unknown'}\n\n`;
            md += `| Pos | Raw HW | NVRAM Bal | Balanced | Empirical Offset | Reported | EV Error |\n`;
            md += `| :---: | :---: | :---: | :---: | :---: | :---: | :---: |\n`;
            md += `| **A** | ${(raw.hw_ta||0).toFixed(1)} µs | 0.0 µs | ${(raw.bal_ta||0).toFixed(1)} µs | +${(off.total_edge_offset||0).toFixed(1)} µs | ${formatTime(fr.ta)} | ${errA} |\n`;
            md += `| **B** | ${(raw.hw_tb||0).toFixed(1)} µs | 0.0 µs | ${(raw.bal_tb||0).toFixed(1)} µs | 0.0 µs | ${formatTime(fr.tb)} | ${errB} |\n`;
            const cBal = nv.cl_us !== undefined ? (nv.cl_us - nv.op_us) : 0;
            md += `| **C** | ${(raw.hw_tc||0).toFixed(1)} µs | ${(cBal > 0 ? '+' : '') + cBal.toFixed(1)} µs | ${(raw.bal_tc||0).toFixed(1)} µs | +${(off.total_edge_offset||0).toFixed(1)} µs | ${formatTime(fr.tc)} | ${errC} |\n\n`;
            md += `* **Focal Math Mode:** ${fr.focal_math === 1 ? 'Legacy' : 'Pure'}\n`;
            md += `* **Curtain Travel (Raw):** To = ${(raw.toc||0).toFixed(1)} µs (A-B: ${(raw.toa||0).toFixed(1)} µs, B-C: ${(raw.tob||0).toFixed(1)} µs) | Tc = ${(raw.tcc||0).toFixed(1)} µs (A-B: ${(raw.tca||0).toFixed(1)} µs, B-C: ${(raw.tcb||0).toFixed(1)} µs)\n`;
            md += `* **NVRAM Balance:** Opening = ${(nv.op_us||0).toFixed(1)} µs, Closing = ${(nv.cl_us||0).toFixed(1)} µs\n`;
            md += `* **Slit Overlap (Ts):** +${(off.ts||0).toFixed(1)} µs | **Edge Constant:** +${(off.edge_corr||0).toFixed(1)} µs\n`;

            copyTextToClipboard(md, () => {
                const btn = document.getElementById('btn-copy-focal-md');
                if (btn) {
                    const orig = btn.innerText;
                    btn.innerText = '✓ Copied!';
                    btn.style.background = 'rgba(34, 197, 94, 0.2)';
                    btn.style.borderColor = '#22c55e';
                    btn.style.color = '#22c55e';
                    setTimeout(() => {
                        btn.innerText = orig;
                        btn.style.background = 'rgba(255, 255, 255, 0.05)';
                        btn.style.borderColor = 'rgba(255,255,255,0.2)';
                        btn.style.color = 'var(--text-primary)';
                    }, 1500);
                }
            }, (e) => {
                alert('Copy failed: ' + e);
            });
        }

        function selectFocalResult(id) {
            const item = sessionHistory.find(m => m._id == id);
            if (item) {
                lastFocalResult = item;
                renderTable({mode: currentMode});
            }
        }

        function renderTable(data) {
            const table = document.getElementById('measurements-table');
            const thead = table.querySelector('thead tr');
            const tbody = table.querySelector('tbody');
            const r = data.result || {};
            
            if (data.mode == 0 || data.mode == 5) thead.innerHTML = '<th>#</th><th>Nominal</th><th>Speed</th><th>Time</th><th>Error</th><th>X</th>';
            else if (data.mode == 4) { thead.innerHTML = '<th>#</th><th>EV</th><th>Error</th><th>Speed</th><th>K</th><th>Pulses</th><th>X</th>'; }
            else if (data.mode == 1 || data.mode == 2) {
                const edgeEvCol = (data.mode == 1) ? 'EV (Top vs Bottom)' : 'EV (Left vs Right)';
                thead.innerHTML = `<th>#</th><th>Nominal</th><th>Speed</th><th>Center (Tb)</th><th>Edges (Ta / Tc)</th><th>Curtains (To / Tc)</th><th>EV Error (Ctr)</th><th>${edgeEvCol}</th><th>X</th>`;
            }
            else if (data.mode == 6 || data.mode == 7) thead.innerHTML = '<th>Shutter</th><th>Speed</th><th>Flash Delay</th><th>Value</th>';
            else if (data.mode == 8) thead.innerHTML = '<th>Tt</th><th>To</th><th>Te (Eff%)</th><th>EV Error</th><th>Nominal</th>';
            else thead.innerHTML = '<th>#</th><th>Time</th><th>Info</th><th>X</th>';

            table.style.display = 'table';

            if (data.mode == 1 || data.mode == 2) {
                if (r.ta !== undefined && (!lastFocalResult || data.new_measurement)) {
                    lastFocalResult = r;
                }
                const filteredFocal = sessionHistory.filter(m => m._mode == data.mode);
                if (!lastFocalResult && filteredFocal.length > 0) {
                    lastFocalResult = filteredFocal[0];
                }
                const fr = lastFocalResult;
                let focalMulti = document.getElementById('focal-multi-tables');
                if (fr) {
                    if (!focalMulti) {
                        focalMulti = document.createElement('div');
                        focalMulti.id = 'focal-multi-tables';
                        focalMulti.style.cssText = 'margin-bottom: 1.25rem; padding-bottom: 0.9rem; border-bottom: 1px solid rgba(255,255,255,0.1);';
                        table.before(focalMulti);
                    } else if (focalMulti.nextSibling !== table) {
                        table.before(focalMulti);
                    }
                    const prevDetails = document.getElementById('focal-raw-details');
                    const wasDetailsOpen = prevDetails ? prevDetails.open : false;

                    let errA = (fr.ev_error_a > 0 ? '+' : '') + (fr.ev_error_a !== undefined ? fr.ev_error_a.toFixed(2) : '0.00');
                    let errB = (fr.ev_error_b > 0 ? '+' : '') + (fr.ev_error_b !== undefined ? fr.ev_error_b.toFixed(2) : '0.00');
                    let errC = (fr.ev_error_c > 0 ? '+' : '') + (fr.ev_error_c !== undefined ? fr.ev_error_c.toFixed(2) : '0.00');

                    const raw = fr.raw || {};
                    const nv = fr.nvram_balance || {};
                    const off = fr.offsets || {};
                    const cBal = nv.cl_us !== undefined ? (nv.cl_us - nv.op_us) : 0;

                    const shotIdx = filteredFocal.findIndex(m => m._id == fr._id);
                    const shotNumLabel = shotIdx !== -1 ? `Shot #${filteredFocal.length - shotIdx}` : 'Latest Shot';
                    const edgeEvVal = getFocalEdgeEvError(fr);
                    const edgeEvLbl = (data.mode == 1) ? 'Top vs Bottom' : 'Left vs Right';
                    const centerSpd = fr.speed || formatSpeed(fr.tb || fr.time);

                    focalMulti.innerHTML = `
                        <div style="display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:0.5rem; margin-bottom:0.65rem;">
                            <h3 style="font-size:0.95rem; font-weight:700; color:var(--text-primary); margin:0;">Detailed Telemetry: ${shotNumLabel}</h3>
                            <div style="font-size:0.7rem; color:var(--accent-primary); font-weight:600; background:rgba(20,184,166,0.12); padding:0.2rem 0.55rem; border-radius:4px; border:1px solid rgba(20,184,166,0.25);">Selected Actuation</div>
                        </div>
                        <div class="focal-compact-grid">
                            <div class="focal-compact-card">
                                <h4>Time &amp; Exposure</h4>
                                <table class="focal-compact-table">
                                    <thead><tr><th style="width:19%">Pos</th><th style="width:20%">Nominal</th><th style="width:20%">Speed</th><th style="width:20%">Time</th><th>EV Error</th></tr></thead>
                                    <tbody>
                                        <tr><td>A</td><td style="color:var(--text-secondary);">${fr.nominal || '--'}</td><td style="color:var(--text-secondary);">${formatSpeed(fr.ta)}</td><td style="color:var(--accent-primary); font-weight:600;">${formatTime(fr.ta)}</td><td style="color:${getAccuracyColor(fr.ev_error_a)}; font-weight:600;">${errA}</td></tr>
                                        <tr class="focal-row-highlight"><td><strong>B (Ctr)</strong></td><td style="color:var(--text-primary); font-weight:600;">${fr.nominal || '--'}</td><td style="color:var(--text-primary); font-weight:700;">${centerSpd}</td><td style="color:var(--accent-primary); font-weight:600;">${formatTime(fr.tb)}</td><td style="color:${getAccuracyColor(fr.ev_error_b)}; font-weight:600;">${errB}</td></tr>
                                        <tr><td>C</td><td style="color:var(--text-secondary);">${fr.nominal || '--'}</td><td style="color:var(--text-secondary);">${formatSpeed(fr.tc)}</td><td style="color:var(--accent-primary); font-weight:600;">${formatTime(fr.tc)}</td><td style="color:${getAccuracyColor(fr.ev_error_c)}; font-weight:600;">${errC}</td></tr>
                                    </tbody>
                                </table>
                            </div>
                            <div class="focal-compact-card">
                                <h4 style="display:flex; justify-content:space-between; align-items:baseline; gap:0.5rem;">
                                    <span>Curtain Travel</span>
                                    <span style="letter-spacing:0.03em;">${edgeEvLbl}: <strong style="font-size:0.85rem; color:${getAccuracyColor(edgeEvVal)};">${formatEvStr(edgeEvVal, ' EV')}</strong></span>
                                </h4>
                                <table class="focal-compact-table">
                                    <thead><tr><th style="width:28%">Path</th><th style="width:36%">Opening (To)</th><th>Closing (Tc)</th></tr></thead>
                                    <tbody>
                                        <tr><td>A &rarr; B</td><td style="color:var(--accent-primary);">${formatTime(fr.toa)}</td><td style="color:var(--accent-primary);">${formatTime(fr.tca)}</td></tr>
                                        <tr><td>B &rarr; C</td><td style="color:var(--accent-primary);">${formatTime(fr.tob)}</td><td style="color:var(--accent-primary);">${formatTime(fr.tcb)}</td></tr>
                                        <tr><td><strong>Total</strong></td><td style="font-weight:700;">${formatTime(fr.toc)}</td><td style="font-weight:700;">${formatTime(fr.tcc)}</td></tr>
                                    </tbody>
                                </table>
                            </div>
                        </div>
                        <details id="focal-raw-details" ${wasDetailsOpen ? 'open' : ''} style="margin-top: 0.5rem; background: rgba(15, 23, 42, 0.6); border: 1px solid rgba(255,255,255,0.1); border-radius: 8px; padding: 0.55rem 0.85rem;">
                            <summary style="cursor: pointer; font-size: 0.85rem; font-weight: 600; color: var(--accent-primary); outline: none; display: flex; align-items: center; justify-content: space-between; user-select: none;">
                                <span>🔍 Raw Optical Telemetry & Offsets (${shotNumLabel})</span>
                                <span style="font-size: 0.75rem; color: var(--text-secondary);">(Click to expand)</span>
                            </summary>
                            <div style="margin-top: 1rem;">
                                <div style="display: flex; gap: 0.5rem; justify-content: flex-end; margin-bottom: 0.75rem;">
                                    <button id="btn-copy-focal-json" onclick="copyFocalJson()" style="padding: 0.35rem 0.8rem; font-size: 0.75rem; font-weight: 600; background: rgba(20, 184, 166, 0.15); color: var(--accent-primary); border: 1px solid var(--accent-primary); border-radius: 6px; cursor: pointer; transition: all 0.2s;">📋 Copy JSON</button>
                                    <button id="btn-copy-focal-md" onclick="copyFocalMarkdown()" style="padding: 0.35rem 0.8rem; font-size: 0.75rem; font-weight: 600; background: rgba(255, 255, 255, 0.05); color: var(--text-primary); border: 1px solid rgba(255,255,255,0.2); border-radius: 6px; cursor: pointer; transition: all 0.2s;">📝 Copy Markdown</button>
                                </div>
                                <h4 style="font-size: 0.75rem; text-transform: uppercase; color: var(--text-secondary); margin-bottom: 0.4rem;">Optical Sensor Stage Breakdown</h4>
                                <table>
                                    <thead>
                                        <tr>
                                            <th style="width:10%">Pos</th>
                                            <th style="width:20%">1. Raw HW</th>
                                            <th style="width:18%">2. NVRAM Bal</th>
                                            <th style="width:20%">3. Balanced</th>
                                            <th style="width:16%">4. Offset</th>
                                            <th style="width:16%">5. Reported</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <tr>
                                            <td><strong>A</strong></td>
                                            <td style="color:var(--text-primary); font-weight:600;">${formatTime(raw.hw_ta)}</td>
                                            <td style="color:var(--text-secondary);">0.0 µs</td>
                                            <td style="color:var(--accent-primary);">${formatTime(raw.bal_ta)}</td>
                                            <td style="color:var(--text-secondary);">+${(off.total_edge_offset||0).toFixed(1)} µs</td>
                                            <td style="font-weight:600;">${formatTime(fr.ta)}</td>
                                        </tr>
                                        <tr>
                                            <td><strong>B</strong></td>
                                            <td style="color:var(--text-primary); font-weight:600;">${formatTime(raw.hw_tb)}</td>
                                            <td style="color:var(--text-secondary);">0.0 µs</td>
                                            <td style="color:var(--accent-primary);">${formatTime(raw.bal_tb)}</td>
                                            <td style="color:var(--text-secondary);">0.0 µs</td>
                                            <td style="font-weight:600;">${formatTime(fr.tb)}</td>
                                        </tr>
                                        <tr>
                                            <td><strong>C</strong></td>
                                            <td style="color:var(--text-primary); font-weight:600;">${formatTime(raw.hw_tc)}</td>
                                            <td style="color:var(--accent-secondary);">${(cBal > 0 ? '+' : '') + cBal.toFixed(1)} µs</td>
                                            <td style="color:var(--accent-primary);">${formatTime(raw.bal_tc)}</td>
                                            <td style="color:var(--text-secondary);">+${(off.total_edge_offset||0).toFixed(1)} µs</td>
                                            <td style="font-weight:600;">${formatTime(fr.tc)}</td>
                                        </tr>
                                    </tbody>
                                </table>
                                <h4 style="font-size: 0.75rem; text-transform: uppercase; color: var(--text-secondary); margin-top: 1rem; margin-bottom: 0.4rem;">Curtain Travel Kinematics (Raw vs Corrected)</h4>
                                <table>
                                    <thead>
                                        <tr>
                                            <th style="width:20%">Curtain</th>
                                            <th style="width:40%">Opening: Raw (Rep)</th>
                                            <th style="width:40%">Closing: Raw (Rep)</th>
                                        </tr>
                                    </thead>
                                    <tbody>
                                        <tr>
                                            <td>A-B</td>
                                            <td><span style="color:var(--accent-primary);">${formatTime(raw.toa)}</span> <span style="color:var(--text-secondary); font-size:0.8rem;">(${formatTime(fr.toa)})</span></td>
                                            <td><span style="color:var(--accent-primary);">${formatTime(raw.tca)}</span> <span style="color:var(--text-secondary); font-size:0.8rem;">(${formatTime(fr.tca)})</span></td>
                                        </tr>
                                        <tr>
                                            <td>B-C</td>
                                            <td><span style="color:var(--accent-primary);">${formatTime(raw.tob)}</span> <span style="color:var(--text-secondary); font-size:0.8rem;">(${formatTime(fr.tob)})</span></td>
                                            <td><span style="color:var(--accent-primary);">${formatTime(raw.tcb)}</span> <span style="color:var(--text-secondary); font-size:0.8rem;">(${formatTime(fr.tcb)})</span></td>
                                        </tr>
                                        <tr>
                                            <td>Total</td>
                                            <td><span style="font-weight:700;">${formatTime(raw.toc)}</span></td>
                                            <td><span style="font-weight:700;">${formatTime(raw.tcc)}</span></td>
                                        </tr>
                                    </tbody>
                                </table>
                                <div style="margin-top: 0.75rem; padding: 0.6rem; background: rgba(0,0,0,0.2); border-radius: 6px; font-size: 0.75rem; color: var(--text-secondary); line-height: 1.5;">
                                    <div>• <strong>Travel Direction:</strong> ${raw.reversed ? 'Bottom-to-Top / Right-to-Left (C → A)' : 'Top-to-Bottom / Left-to-Right (A → C)'}</div>
                                    <div>• <strong>Slit Overlap (Ts):</strong> +${(off.ts||0).toFixed(1)} µs | <strong>Edge Constant:</strong> +${(off.edge_corr||0).toFixed(1)} µs | <strong>Total Added to Edges:</strong> +${(off.total_edge_offset||0).toFixed(1)} µs</div>
                                    <div>• <strong>NVRAM Balance Offsets:</strong> Opening = ${(nv.op_us||0).toFixed(1)} µs, Closing = ${(nv.cl_us||0).toFixed(1)} µs</div>
                                </div>
                            </div>
                        </details>`;
                } else {
                    if (focalMulti) focalMulti.remove();
                }
            } else {
                let focalMulti = document.getElementById('focal-multi-tables');
                if (focalMulti) focalMulti.remove();
            }

            if (data.mode == 6 || data.mode == 7) {
                tbody.innerHTML = '';
                if (r.time !== undefined) {
                    let dS = '--', dV = '--';
                    if (r.fp_us !== undefined) { dS = 'FP'; dV = formatTime(r.fp_us); }
                    else if (r.x_us !== undefined) { dS = '+X / XD'; dV = formatTime(r.x_us) + ' / ' + formatTime(r.xd_us || 0); }
                    else if (r.delay_type !== undefined) { dS = r.delay_type; dV = formatTime(r.delay_us || 0); }
                    tbody.innerHTML = `<td>${formatTime(r.time)}</td><td>${formatSpeed(r.time)}</td><td>${dS}</td><td style="color:var(--accent-primary); font-weight:600;">${dV}</td>`;
                } else {
                    tbody.innerHTML = '<tr><td colspan="4" style="text-align:center; padding:2rem;">No data</td></tr>';
                }
                return;
            }

            if (data.mode == 8) {
                tbody.innerHTML = '';
                if (r.tt !== undefined) {
                    let effS = (r.efficiency !== undefined) ? r.efficiency.toFixed(1) + '%' : '--';
                    let errS = (r.ev_error !== undefined) ? ((r.ev_error > 0 ? '+' : '') + r.ev_error.toFixed(2) + ' EV') : '--';
                    tbody.innerHTML = `<td>${formatTime(r.tt)}</td><td style="color:var(--accent-primary); font-weight:600;">${formatTime(r.to)}</td><td>${formatTime(r.te)} (${effS})</td><td>${errS}</td><td>${r.nominal || '--'}</td>`;
                } else {
                    tbody.innerHTML = '<tr><td colspan="5" style="text-align:center; padding:2rem;">No data</td></tr>';
                }
                return;
            }

            const filtered = sessionHistory.filter(m => m._mode == data.mode);
            if (filtered.length === 0) { tbody.innerHTML = '<tr><td colspan="10" style="text-align:center; padding:2rem;">No data yet</td></tr>'; return; }
            
            tbody.innerHTML = '';
            filtered.forEach((m, i) => {
                const row = tbody.insertRow();
                const del = `<button onclick="deleteResult('${m._id}')" style="background:none; border:none; color:var(--danger); cursor:pointer; font-weight:bold; font-size:1.5rem; line-height:1; padding:0 0.5rem; vertical-align:middle;">&times;</button>`;
                if (m._mode == 0 || m._mode == 5) {
                    row.innerHTML = `<td>${filtered.length-i}</td><td>${m.nominal}</td><td>${formatSpeed(m.time)}</td><td>${formatTime(m.time)}</td><td style="color:${getAccuracyColor(m.ev_error)}">${(m.ev_error||0).toFixed(2)}</td><td>${del}</td>`;
                } else if (m._mode == 4) {
                    row.innerHTML = `<td>${filtered.length-i}</td><td>EV ${parseInt(m.ev_setting || 0)}</td><td style="color:${getAccuracyColor(m.ev_error)}">${(m.ev_error||0).toFixed(2)}</td><td>${m.speed || '--'}</td><td>${m.k_value || '--'}</td><td>${m.pulses !== undefined ? m.pulses : '--'}</td><td>${del}</td>`;
                } else if (m._mode == 1 || m._mode == 2) {
                    const isSelected = lastFocalResult && (lastFocalResult._id == m._id);
                    if (isSelected) {
                        row.style.background = 'rgba(20, 184, 166, 0.15)';
                        row.style.borderLeft = '3px solid var(--accent-primary)';
                    }
                    row.style.cursor = 'pointer';
                    row.title = "Click to inspect detailed 3-sensor telemetry";
                    row.onclick = (e) => {
                        if (e.target.tagName !== 'BUTTON') {
                            selectFocalResult(m._id);
                        }
                    };
                    const edgesStr = `${formatTime(m.ta)} / ${formatTime(m.tc)}`;
                    const curtStr = `To: ${formatTime(m.toc)} | Tc: ${formatTime(m.tcc)}`;
                    const errVal = m.ev_error !== undefined ? m.ev_error : (m.ev_error_b !== undefined ? m.ev_error_b : 0);
                    const edgeEvVal = getFocalEdgeEvError(m);
                    const spdStr = m.speed || formatSpeed(m.tb || m.time);
                    row.innerHTML = `<td style="font-weight:600;">${filtered.length-i}</td><td style="font-weight:600; color:var(--accent-primary);">${m.nominal || '--'}</td><td style="font-weight:600;">${spdStr}</td><td>${formatTime(m.tb || m.time)}</td><td style="color:var(--text-secondary); font-size:0.85rem;">${edgesStr}</td><td style="color:var(--text-secondary); font-size:0.85rem;">${curtStr}</td><td style="color:${getAccuracyColor(errVal)}; font-weight:600;">${(errVal > 0 ? '+' : '') + errVal.toFixed(2)}</td><td style="color:${getAccuracyColor(edgeEvVal)}; font-weight:600;">${formatEvStr(edgeEvVal)}</td><td>${del}</td>`;
                } else {
                    row.innerHTML = `<td>${filtered.length-i}</td><td>${formatTime(m.time)}</td><td>Mode ${m._mode}</td><td>${del}</td>`;
                }
            });
        }

        function deleteResult(id) {
            sessionHistory = sessionHistory.filter(m => m._id != id);
            localStorage.setItem('fct_history', JSON.stringify(sessionHistory));
            if (lastFocalResult && lastFocalResult._id == id) {
                const fh = sessionHistory.filter(m => m._mode == currentMode);
                lastFocalResult = fh.length > 0 ? fh[0] : null;
            }
            handleStatus({mode: currentMode});
        }

        function clearResults() {
            if (confirm("Clear results for this mode?")) {
                sessionHistory = sessionHistory.filter(m => m._mode != currentMode);
                localStorage.setItem('fct_history', JSON.stringify(sessionHistory));
                if (currentMode == 1 || currentMode == 2) lastFocalResult = null;
                handleStatus({mode: currentMode});
            }
        }

        let activePreviewK = null, activePreviewIdx = null;

        function handleSettings(s) {
            k12Data = s.k12_ledc ? JSON.parse(JSON.stringify(s.k12_ledc)) : []; 
            k14Data = s.k14_ledc ? JSON.parse(JSON.stringify(s.k14_ledc)) : [];
            const list = document.getElementById('settings-list'); list.innerHTML = '';
            Object.entries(FIELD_DEFINITIONS).forEach(([k, def]) => {
                const g = document.createElement('div'); g.className = 'form-group';
                let input = def.options ? `<select onchange="updateSetting('${k}', this.value)">${def.options.map(o => `<option value="${o.v}" ${s[k]==o.v?'selected':''}>${o.l}</option>`).join('')}</select>` : `<input type="number" step="0.01" value="${k.includes('Balance') ? ((s[k]-100)*0.01).toFixed(2) : s[k]}" onchange="updateSetting('${k}', this.value, ${k.includes('Balance')})">`;
                g.innerHTML = `<label>${def.label}</label>${input}`; list.appendChild(g);
            });
            renderLedcTables();

            if (s.focalPwmMode !== undefined) {
                const fSelect = document.getElementById('focal-pwm-select');
                if (fSelect) {
                    fSelect.value = s.focalPwmMode;
                    document.getElementById('focal-pwm-custom-fields').style.display = (s.focalPwmMode == 1) ? 'flex' : 'none';
                }
            }
            if (s.focalPwmBits !== undefined) {
                const fBits = document.getElementById('focal-pwm-bits');
                if (fBits) fBits.value = s.focalPwmBits;
            }
            if (s.focalPwmFreq !== undefined) {
                const fFreq = document.getElementById('focal-pwm-freq');
                if (fFreq) fFreq.value = s.focalPwmFreq;
            }
            if (s.focalPwmDuty !== undefined) {
                const fDuty = document.getElementById('focal-pwm-duty');
                if (fDuty) {
                    fDuty.value = s.focalPwmDuty;
                    if (s.focalPwmBits !== undefined) {
                        fDuty.max = (1 << s.focalPwmBits) - 1;
                    }
                }
            }
        }

        function renderLedcTables() {
            const container = document.getElementById('ledc-settings'); if (!container) return;
            if (!k12Data || !k12Data.length) return;
            const renderTable = (k, data) => {
                let html = `<div style="overflow-x:auto;"><table><thead><tr><th>EV</th><th>Bits</th><th>Freq</th><th>Duty</th><th>Action</th></tr></thead><tbody>`;
                data.forEach((row, idx) => {
                    let safeK = k.replace('.', '');
                    html += `<tr><td>EV ${idx+4}</td><td><input type="number" value="${row.bits}" oninput="updateLedcLocal('${safeK}',${idx},'bits',this.value)"></td><td><input type="number" value="${row.freq}" oninput="updateLedcLocal('${safeK}',${idx},'freq',this.value)"></td><td><input type="number" value="${row.duty}" oninput="updateLedcLocal('${safeK}',${idx},'duty',this.value)"></td><td><button onclick="togglePreviewLedc('${safeK}',${idx})" class="btn-settings btn-fixed-width" id="btn_preview_${safeK}_${idx}">Preview</button></td></tr>`;
                });
                return html + '</tbody></table></div>';
            };
            container.innerHTML = `<div class="sub-tab-bar"><button id="btn-subtab-125" class="sub-tab-btn active" onclick="switchSubTab('125')">K=12.50</button><button id="btn-subtab-1403" class="sub-tab-btn" onclick="switchSubTab('1403')">K=14.03</button></div><div id="panel-subtab-125" class="sub-tab-panel active">${renderTable('12.5', k12Data)}</div><div id="panel-subtab-1403" class="sub-tab-panel">${renderTable('14.03', k14Data)}</div>`;
        }

        function updateLedcLocal(k, idx, f, v) { 
            let n = parseInt(v); if (isNaN(n)) return; 
            if (k==='125') k12Data[idx][f] = n; else k14Data[idx][f] = n;
            if (activePreviewK===k && activePreviewIdx===idx) previewLedc(k, idx);
        }

        function togglePreviewLedc(k, idx) {
            if (activePreviewK===k && activePreviewIdx===idx) stopPreviewLedc();
            else { stopPreviewLedc(); previewLedc(k, idx); let btn = document.getElementById(`btn_preview_${k}_${idx}`); if (btn) { btn.innerText = "STOP"; btn.style.borderColor = "var(--danger)"; btn.style.color = "var(--danger)"; } activePreviewK = k; activePreviewIdx = idx; }
        }

        function previewLedc(k, idx) { 
            let r = k==='125' ? k12Data[idx] : k14Data[idx]; 
            if (socket && socket.readyState === 1) socket.send(JSON.stringify({ command: "preview_ledc", freq: r.freq, duty: r.duty, bits: r.bits }));
        }

        function stopPreviewLedc() {
            if (activePreviewK) {
                let btn = document.getElementById(`btn_preview_${activePreviewK}_${activePreviewIdx}`);
                if (btn) { btn.innerText = "Preview"; btn.style.borderColor = "var(--accent-primary)"; btn.style.color = "var(--accent-primary)"; }
                if (socket && socket.readyState === 1) socket.send(JSON.stringify({ command: "stop_preview" }));
                activePreviewK = null; activePreviewIdx = null;
            }
        }

        function saveLedcSettings() { socket.send(JSON.stringify({command: "save_ledc", k12_ledc: k12Data, k14_ledc: k14Data})); alert("Saved!"); }

        function toggleSettings(s) { 
            const modal = document.getElementById('settings-modal');
            if (s) {
                if (currentSettings && currentSettings.k12_ledc) k12Data = JSON.parse(JSON.stringify(currentSettings.k12_ledc));
                if (currentSettings && currentSettings.k14_ledc) k14Data = JSON.parse(JSON.stringify(currentSettings.k14_ledc));
                renderLedcTables();
                modal.style.display = 'flex';
                const diagPanel = document.getElementById('panel-diagnostics');
                if (diagPanel && diagPanel.classList.contains('active') && socket && socket.readyState === 1) {
                    socket.send(JSON.stringify({ command: "start_diagnostics" }));
                }
                const fpPanel = document.getElementById('panel-fp-diag');
                if (fpPanel && fpPanel.classList.contains('active') && socket && socket.readyState === 1) {
                    socket.send(JSON.stringify({ command: "start_fp_diag" }));
                }
            } else {
                modal.style.display = 'none';
                stopPreviewLedc();
                resetFpLight();
                if (socket && socket.readyState === 1) {
                    socket.send(JSON.stringify({ command: "stop_diagnostics" }));
                    socket.send(JSON.stringify({ command: "stop_fp_diag" }));
                }
            }
        }

        function switchTab(n) { 
            document.querySelectorAll('#settings-modal .tab-btn, #settings-modal .tab-panel').forEach(el => el.classList.remove('active')); 
            document.getElementById('btn-tab-'+n).classList.add('active'); 
            document.getElementById('panel-'+n).classList.add('active'); 
            document.getElementById('save-ledc-btn').style.display = n === 'calibration' ? 'inline-block' : 'none'; 
            if (n !== 'fp-diag') {
                resetFpLight();
            }
            if (socket && socket.readyState === 1) {
                if (n === 'diagnostics') {
                    socket.send(JSON.stringify({ command: "start_diagnostics" }));
                    socket.send(JSON.stringify({ command: "stop_fp_diag" }));
                } else if (n === 'fp-diag') {
                    socket.send(JSON.stringify({ command: "start_fp_diag" }));
                    socket.send(JSON.stringify({ command: "stop_diagnostics" }));
                } else {
                    socket.send(JSON.stringify({ command: "stop_diagnostics" }));
                    socket.send(JSON.stringify({ command: "stop_fp_diag" }));
                }
            }
        }

        let fpLightOn = false;
        function toggleFpLight() {
            fpLightOn = !fpLightOn;
            const btn = document.getElementById('fp-light-toggle-btn');
            if (btn) {
                if (fpLightOn) {
                    btn.innerHTML = '&#128161; Light Source: ON';
                    btn.style.color = '#f59e0b';
                    btn.style.background = 'rgba(245, 158, 11, 0.15)';
                    btn.style.borderColor = '#f59e0b';
                    btn.style.boxShadow = '0 0 10px rgba(245, 158, 11, 0.3)';
                } else {
                    btn.innerHTML = '&#128161; Light Source: OFF';
                    btn.style.color = 'var(--text-secondary)';
                    btn.style.background = 'rgba(255, 255, 255, 0.05)';
                    btn.style.borderColor = 'rgba(255, 255, 255, 0.15)';
                    btn.style.boxShadow = 'none';
                }
            }
            if (socket && socket.readyState === 1) {
                socket.send(JSON.stringify({ command: fpLightOn ? "fp_light_on" : "fp_light_off" }));
            }
        }

        function resetFpLight() {
            if (fpLightOn) {
                fpLightOn = false;
                const btn = document.getElementById('fp-light-toggle-btn');
                if (btn) {
                    btn.innerHTML = '&#128161; Light Source: OFF';
                    btn.style.color = 'var(--text-secondary)';
                    btn.style.background = 'rgba(255, 255, 255, 0.05)';
                    btn.style.borderColor = 'rgba(255, 255, 255, 0.15)';
                    btn.style.boxShadow = 'none';
                }
                if (socket && socket.readyState === 1) {
                    socket.send(JSON.stringify({ command: "fp_light_off" }));
                }
            }
        }

        function handleFpDiag(d) {
            const updateSensor = (idx, isLight, rawVal) => {
                const circle = document.getElementById('fp-circle-' + idx);
                const badge = document.getElementById('fp-badge-' + idx);
                const raw = document.getElementById('fp-raw-' + idx);
                if (!circle || !badge) return;

                if (isLight) {
                    circle.style.background = 'radial-gradient(circle, #ffffff 40%, #f1f5f9 80%, #cbd5e1 100%)';
                    circle.style.borderColor = '#ffffff';
                    circle.style.boxShadow = '0 0 25px rgba(255,255,255,0.95), 0 0 45px rgba(56, 189, 248, 0.5)';
                    badge.innerText = 'EXPOSED';
                    badge.style.background = 'rgba(255, 255, 255, 0.2)';
                    badge.style.color = '#ffffff';
                } else {
                    circle.style.background = '#090d16';
                    circle.style.borderColor = '#334155';
                    circle.style.boxShadow = 'inset 0 4px 10px rgba(0,0,0,0.9)';
                    badge.innerText = 'COVERED';
                    badge.style.background = 'rgba(148, 163, 184, 0.1)';
                    badge.style.color = '#94a3b8';
                }
                if (raw) {
                    raw.innerText = (rawVal === 1) ? 'HIGH' : 'LOW';
                }
            };

            updateSensor(1, d.s1, d.r1);
            updateSensor(2, d.s2, d.r2);
            updateSensor(3, d.s3, d.r3);
        }

        function exportSettingsBackup() {
            const status = document.getElementById('settings-backup-status');
            if (status) {
                status.style.color = 'var(--accent-primary)';
                status.innerText = 'Downloading settings backup...';
            }
            window.location.href = '/api/settings/export';
        }

        async function importSettingsBackup() {
            const fileInput = document.getElementById('import-settings-file');
            const status = document.getElementById('settings-backup-status');
            const btn = document.getElementById('btn-import-settings');
            if (!fileInput || !fileInput.files || fileInput.files.length === 0) {
                if (status) { status.style.color = 'var(--warning)'; status.innerText = 'Please select a .json backup file first.'; }
                return;
            }
            if (isTesterRunning) {
                if (status) { status.style.color = 'var(--warning)'; status.innerText = 'Stop the active test mode before importing settings.'; }
                return;
            }
            const file = fileInput.files[0];
            if (!confirm(`Restore settings and LED calibration tables from "${file.name}"? This will overwrite your current calibration.`)) {
                return;
            }
            try {
                if (btn) btn.disabled = true;
                if (status) { status.style.color = 'var(--text-secondary)'; status.innerText = 'Uploading and applying backup...'; }
                const text = await file.text();
                JSON.parse(text);
                const resp = await fetch('/api/settings/import', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: text
                });
                const body = await resp.json().catch(() => ({}));
                if (!resp.ok) {
                    throw new Error(body.error || `Import failed (HTTP ${resp.status})`);
                }
                if (status) { status.style.color = 'var(--success)'; status.innerText = 'Settings & calibration restored successfully!'; }
                fileInput.value = '';
            } catch (err) {
                if (status) { status.style.color = 'var(--danger)'; status.innerText = 'Error: ' + err.message; }
            } finally {
                if (btn) btn.disabled = false;
            }
        }

        function uploadFirmwareOta() {
            const fileInput = document.getElementById('ota-firmware-file');
            const status = document.getElementById('ota-status-msg');
            const btn = document.getElementById('btn-ota-upload');
            const wrap = document.getElementById('ota-progress-wrap');
            const bar = document.getElementById('ota-progress-bar');

            if (!fileInput || !fileInput.files || fileInput.files.length === 0) {
                if (status) { status.style.color = 'var(--warning)'; status.innerText = 'Please select a firmware .bin file first.'; }
                return;
            }
            if (isTesterRunning) {
                if (status) { status.style.color = 'var(--warning)'; status.innerText = 'Stop the active test mode before uploading firmware.'; }
                return;
            }
            const file = fileInput.files[0];
            if (!file.name.toLowerCase().endsWith('.bin')) {
                if (status) { status.style.color = 'var(--danger)'; status.innerText = 'Selected file must be a .bin firmware image.'; }
                return;
            }
            if (!confirm(`Flash "${file.name}" (${(file.size / 1024).toFixed(1)} KB) to the tester? Do not unplug power during the update.`)) {
                return;
            }

            if (btn) btn.disabled = true;
            if (wrap) wrap.style.display = 'block';
            if (bar) { bar.style.width = '0%'; bar.style.background = 'var(--accent-primary)'; }
            if (status) { status.style.color = 'var(--text-secondary)'; status.innerText = 'Uploading firmware... 0%'; }

            const formData = new FormData();
            formData.append('firmware', file, file.name);

            const xhr = new XMLHttpRequest();
            xhr.open('POST', '/api/ota/upload', true);
            xhr.upload.onprogress = (e) => {
                if (e.lengthComputable && bar && status) {
                    const pct = Math.min(100, Math.round((e.loaded / e.total) * 100));
                    bar.style.width = pct + '%';
                    status.innerText = pct < 100 ? `Uploading firmware... ${pct}%` : 'Verifying and finalizing flash...';
                }
            };
            xhr.onload = () => {
                let body = {};
                try { body = JSON.parse(xhr.responseText || '{}'); } catch (e) {}
                if (xhr.status === 200) {
                    if (bar) { bar.style.width = '100%'; bar.style.background = 'var(--success)'; }
                    if (status) { status.style.color = 'var(--success)'; status.innerText = 'Firmware flashed! Rebooting tester — reloading page in 6 seconds...'; }
                    setTimeout(() => { window.location.reload(); }, 6000);
                } else {
                    if (bar) bar.style.background = 'var(--danger)';
                    if (status) { status.style.color = 'var(--danger)'; status.innerText = 'Update failed: ' + (body.error || `HTTP ${xhr.status}`); }
                    if (btn) btn.disabled = false;
                }
            };
            xhr.onerror = () => {
                if (bar) bar.style.background = 'var(--danger)';
                if (status) { status.style.color = 'var(--danger)'; status.innerText = 'Network error during firmware upload.'; }
                if (btn) btn.disabled = false;
            };
            xhr.send(formData);
        }
        function switchSubTab(k) { document.querySelectorAll('.sub-tab-btn, .sub-tab-panel').forEach(el => el.classList.remove('active')); document.getElementById('btn-subtab-'+k).classList.add('active'); document.getElementById('panel-subtab-'+k).classList.add('active'); }
        function switchPlotTab(t) { document.querySelectorAll('#simple-plot-container .tab-btn, #simple-plot-container .tab-panel').forEach(el => el.classList.remove('active')); document.getElementById('btn-plot-'+t).classList.add('active'); document.getElementById('panel-plot-'+t).classList.add('active'); }
        function switchExposurePlotTab(t) { document.querySelectorAll('#exposure-plot-container .tab-btn, #exposure-plot-container .tab-panel').forEach(el => el.classList.remove('active')); document.getElementById('btn-plot-exposure-'+t).classList.add('active'); document.getElementById('panel-plot-exposure-'+t).classList.add('active'); }

        let showChartErrorBars = false;
        function toggleChartErrorBars(enabled) {
            showChartErrorBars = !!enabled;
            const c1 = document.getElementById('chk-simple-errbars');
            if (c1 && c1.checked !== showChartErrorBars) c1.checked = showChartErrorBars;
            const c2 = document.getElementById('chk-exposure-errbars');
            if (c2 && c2.checked !== showChartErrorBars) c2.checked = showChartErrorBars;
            const c3 = document.getElementById('pdf-sec-errbars');
            if (c3 && c3.checked !== showChartErrorBars) c3.checked = showChartErrorBars;
            updatePlots();
        }

        function createErrorBarPlugin(strokeColor) {
            return {
                id: 'evErrorBars',
                afterDatasetsDraw(chart) {
                    const { ctx, scales } = chart;
                    const yScale = scales.y;
                    if (!yScale) return;
                    const ds = chart.data.datasets[0];
                    const bars = ds && ds.errorBars;
                    if (!bars || bars.length === 0) return;
                    const meta = chart.getDatasetMeta(0);
                    if (!meta || !meta.data) return;

                    ctx.save();
                    ctx.strokeStyle = strokeColor;
                    ctx.lineWidth = 1.75;
                    ctx.lineCap = 'round';
                    const capHalf = 5;

                    meta.data.forEach((el, i) => {
                        const eb = bars[i];
                        const val = ds.data[i];
                        if (!eb || eb.count < 2 || !Number.isFinite(eb.sd) || eb.sd <= 0.005 || !Number.isFinite(val)) return;
                        const x = el.x;
                        const yTop = yScale.getPixelForValue(val + eb.sd);
                        const yBot = yScale.getPixelForValue(val - eb.sd);
                        ctx.beginPath();
                        ctx.moveTo(x, yTop);
                        ctx.lineTo(x, yBot);
                        ctx.moveTo(x - capHalf, yTop);
                        ctx.lineTo(x + capHalf, yTop);
                        ctx.moveTo(x - capHalf, yBot);
                        ctx.lineTo(x + capHalf, yBot);
                        ctx.stroke();
                    });
                    ctx.restore();
                }
            };
        }

        function computeErrorBarBounds(values, errorBars) {
            if (!values || values.length === 0) return { min: undefined, max: undefined };
            let minVal = 0, maxVal = 0;
            values.forEach((v, i) => {
                if (!Number.isFinite(v)) return;
                const eb = errorBars && errorBars[i];
                const sd = (eb && eb.count >= 2 && Number.isFinite(eb.sd)) ? eb.sd : 0;
                if (v - sd < minVal) minVal = v - sd;
                if (v + sd > maxVal) maxVal = v + sd;
            });
            const pad = Math.max(0.05, (maxVal - minVal) * 0.08);
            return {
                min: minVal < 0 ? Number((minVal - pad).toFixed(3)) : 0,
                max: maxVal > 0 ? Number((maxVal + pad).toFixed(3)) : 0
            };
        }

        function formatEvTooltip(ctx) {
            const val = ctx.raw;
            if (typeof val !== 'number' || !Number.isFinite(val)) return 'EV Error: --';
            const sign = val > 0 ? '+' : '';
            const eb = ctx.dataset && ctx.dataset.errorBars && ctx.dataset.errorBars[ctx.dataIndex];
            if (eb && eb.count >= 2 && Number.isFinite(eb.sd)) {
                return `EV Error: ${sign}${val.toFixed(2)} ± ${eb.sd.toFixed(2)} EV (n=${eb.count})`;
            }
            return `EV Error: ${sign}${val.toFixed(2)} EV`;
        }

        function initCharts() {
            if (typeof Chart === 'undefined') return;
            const darkErrorBarPlugin = createErrorBarPlugin('rgba(226, 232, 240, 0.85)');
            const cfg = (l, xLabel) => ({
                type: 'line',
                data: { labels: [], datasets: [{ label: l, data: [], errorBars: [], borderColor: '#14b8a6', pointBackgroundColor: (c) => getAccuracyColor(c.raw), pointRadius: 6, pointHoverRadius: 8, tension: 0, borderWidth: 3, fill: false }] },
                options: { 
                    responsive: true, maintainAspectRatio: false, 
                    scales: { 
                        y: { 
                            beginAtZero: true, 
                            grid: { color: (c) => c.tick.value === 0 ? 'rgba(255,255,255,0.4)' : 'rgba(255,255,255,0.05)', lineWidth: (c) => c.tick.value === 0 ? 2 : 1 },
                            title: {
                                display: true,
                                text: 'EV Error',
                                color: '#94a3b8',
                                font: { family: 'sans-serif', size: 12, weight: 'bold' }
                            }
                        },
                        x: {
                            grid: { color: 'rgba(255,255,255,0.05)' },
                            title: {
                                display: true,
                                text: xLabel,
                                color: '#94a3b8',
                                font: { family: 'sans-serif', size: 12, weight: 'bold' }
                            }
                        }
                    }, 
                    plugins: { legend: { display: false }, tooltip: { callbacks: { label: formatEvTooltip } } } 
                },
                plugins: [darkErrorBarPlugin]
            });
            if (!simpleChart) simpleChart = new Chart(document.getElementById('simpleChart'), cfg('EV Error', 'Shutter Speed'));
            if (!exposureChart) {
                exposureChart = new Chart(document.getElementById('exposureChart'), {
                    type: 'bar',
                    data: { 
                        labels: [], 
                        datasets: [{ 
                            label: 'EV Error', 
                            data: [], 
                            errorBars: [],
                            backgroundColor: (c) => getAccuracyColor(c.raw),
                            borderColor: (c) => getAccuracyColor(c.raw),
                            borderWidth: 1,
                            maxBarThickness: 50
                        }] 
                    },
                    options: { 
                        responsive: true, maintainAspectRatio: false, 
                        scales: { 
                            y: { 
                                beginAtZero: true, 
                                grid: { color: (c) => c.tick.value === 0 ? 'rgba(255,255,255,0.4)' : 'rgba(255,255,255,0.05)', lineWidth: (c) => c.tick.value === 0 ? 2 : 1 },
                                title: {
                                    display: true,
                                    text: 'EV Error',
                                    color: '#94a3b8',
                                    font: { family: 'sans-serif', size: 12, weight: 'bold' }
                                }
                            },
                            x: {
                                grid: { color: 'rgba(255,255,255,0.05)' },
                                title: {
                                    display: true,
                                    text: 'EV Level',
                                    color: '#94a3b8',
                                    font: { family: 'sans-serif', size: 12, weight: 'bold' }
                                }
                            }
                        }, 
                        plugins: { legend: { display: false }, tooltip: { callbacks: { label: formatEvTooltip } } } 
                    },
                    plugins: [darkErrorBarPlugin]
                });
            }
        }

        function updatePlots() {
            initCharts();
            const simpleCont = document.getElementById('simple-plot-container');
            const exposureCont = document.getElementById('exposure-plot-container');
            
            if (currentMode == 0) {
                simpleCont.style.display = 'block'; exposureCont.style.display = 'none';
                const aggs = {};
                sessionHistory.filter(m => m._mode == currentMode).forEach(m => {
                    const nom = m.nominal || 'Unknown';
                    if(!aggs[nom]) aggs[nom] = {e:0, t:0, c:0, times:[], errs:[]};
                    const err = m.ev_error !== undefined ? m.ev_error : (m.ev_error_b !== undefined ? m.ev_error_b : 0);
                    const safeErr = Number.isFinite(err) ? err : 0;
                    const tVal = (m.tb !== undefined && m.tb > 0) ? m.tb : (m.time || 0);
                    aggs[nom].e += safeErr;
                    aggs[nom].errs.push(safeErr);
                    aggs[nom].t += tVal;
                    aggs[nom].c++;
                    aggs[nom].times.push(tVal);
                });
                const labels = Object.keys(aggs).sort((a,b) => parseNom(b) - parseNom(a));
                if (simpleChart) {
                    const vals = labels.map(l => aggs[l].e / aggs[l].c);
                    const bars = showChartErrorBars ? labels.map((l, idx) => {
                        const errs = aggs[l].errs;
                        const mean = vals[idx];
                        const sd = errs.length >= 2 ? Math.sqrt(errs.reduce((s, v) => s + Math.pow(v - mean, 2), 0) / errs.length) : 0;
                        return { sd, count: errs.length };
                    }) : [];
                    const bounds = showChartErrorBars ? computeErrorBarBounds(vals, bars) : { min: undefined, max: undefined };
                    simpleChart.data.labels = labels;
                    simpleChart.data.datasets[0].data = vals;
                    simpleChart.data.datasets[0].errorBars = bars;
                    if (simpleChart.options && simpleChart.options.scales && simpleChart.options.scales.y) {
                        simpleChart.options.scales.y.suggestedMin = bounds.min;
                        simpleChart.options.scales.y.suggestedMax = bounds.max;
                    }
                    simpleChart.update();
                }
                const tbody = document.querySelector('#simple-summary-table tbody');
                if (labels.length === 0) {
                    tbody.innerHTML = '<tr><td colspan="7" style="text-align:center; padding:1.5rem; color:var(--text-secondary);">No data yet</td></tr>';
                } else {
                    tbody.innerHTML = labels.map(l => {
                        const a = aggs[l];
                        const times = a.times;
                        const min = Math.min(...times);
                        const max = Math.max(...times);
                        const range = max - min;
                        const avg = a.t / a.c;
                        const variance = times.reduce((sum, val) => sum + Math.pow(val - avg, 2), 0) / times.length;
                        const sd = Math.sqrt(variance);
                        return `<tr><td>${l}</td><td>${formatSpeed(avg)}</td><td>${formatTime(avg)}</td><td style="color:${getAccuracyColor(a.e/a.c)}">${(a.e/a.c).toFixed(2)}</td><td>${formatTime(range)}</td><td>${formatTime(sd)}</td><td>${a.c}</td></tr>`;
                    }).join('');
                }
            } else if (currentMode == 4) {
                simpleCont.style.display = 'none'; exposureCont.style.display = 'block';
                const aggs = {};
                sessionHistory.filter(m => m._mode == 4).forEach(m => {
                    const v = parseInt(m.ev_setting || 0);
                    const l = `EV ${v}`;
                    if(!aggs[l]) aggs[l] = {e:0, c:0, v, errs:[]};
                    const safeErr = Number.isFinite(m.ev_error) ? m.ev_error : 0;
                    aggs[l].e += safeErr;
                    aggs[l].errs.push(safeErr);
                    aggs[l].c++;
                });
                const labels = Object.keys(aggs).sort((a,b) => aggs[a].v - aggs[b].v);
                if (exposureChart) {
                    const vals = labels.map(l => aggs[l].e / aggs[l].c);
                    const bars = showChartErrorBars ? labels.map((l, idx) => {
                        const errs = aggs[l].errs;
                        const mean = vals[idx];
                        const sd = errs.length >= 2 ? Math.sqrt(errs.reduce((s, v) => s + Math.pow(v - mean, 2), 0) / errs.length) : 0;
                        return { sd, count: errs.length };
                    }) : [];
                    const bounds = showChartErrorBars ? computeErrorBarBounds(vals, bars) : { min: undefined, max: undefined };
                    exposureChart.data.labels = labels;
                    exposureChart.data.datasets[0].data = vals;
                    exposureChart.data.datasets[0].errorBars = bars;
                    if (exposureChart.options && exposureChart.options.scales && exposureChart.options.scales.y) {
                        exposureChart.options.scales.y.suggestedMin = bounds.min;
                        exposureChart.options.scales.y.suggestedMax = bounds.max;
                    }
                    exposureChart.update();
                }
                const tbody = document.querySelector('#exposure-summary-table tbody');
                tbody.innerHTML = labels.length === 0
                    ? '<tr><td colspan="3" style="text-align:center; padding:1.5rem; color:var(--text-secondary);">No data yet</td></tr>'
                    : labels.map(l => { const a = aggs[l]; return `<tr><td>${l}</td><td style="color:${getAccuracyColor(a.e/a.c)}">${(a.e/a.c).toFixed(2)}</td><td>${a.c}</td></tr>`; }).join('');
            } else { simpleCont.style.display = 'none'; exposureCont.style.display = 'none'; }
        }

        function parseNom(s) {
            if (!s) return 0;
            if (s.startsWith('1/')) return 1.0 / parseFloat(s.substring(2));
            if (s.endsWith('s')) return parseFloat(s);
            return 0;
        }

        function updateSeriesSummary() {
            const card = document.getElementById('stats-card'); const data = sessionHistory.filter(m => m._mode == 5);
            if (data.length === 0) { card.style.display = 'none'; return; }
            card.style.display = 'block';
            const times = data.map(m => m.time), min = Math.min(...times), max = Math.max(...times), avg = times.reduce((a,b)=>a+b,0)/times.length;
            document.getElementById('sum-avg-speed').innerText = formatSpeed(avg);
            document.getElementById('sum-avg-time').innerText = (avg/1000).toFixed(3);
            document.getElementById('sum-delta').innerText = ((max-min)/1000).toFixed(3);
            document.getElementById('sum-min').innerText = formatTime(min);
            document.getElementById('sum-max').innerText = formatTime(max);
        }

        function getModeFilename(mode) {
            if (mode === 0) return "Shutter_Speed";
            if (mode === 4) return "Exposure";
            if (mode === 5) return "Series_Simple";
            if (mode === 1) return "Focal_Vertical";
            if (mode === 2) return "Focal_Horizontal";
            if (mode === 6) return "Flash_Simple";
            if (mode === 7) return "Flash_Focal";
            if (mode === 8) return "Leaf_Efficiency";
            return "Mode_" + mode;
        }

        function getModeHeaderName(mode) {
            if (mode === 0) return "Shutter Speed";
            if (mode === 4) return "Exposure";
            if (mode === 5) return "Series Simple";
            if (mode === 1) return "Focal Vertical";
            if (mode === 2) return "Focal Horizontal";
            if (mode === 6) return "Flash Simple";
            if (mode === 7) return "Flash Focal";
            if (mode === 8) return "Leaf Efficiency";
            return "Mode " + mode;
        }

        function handlePhaseChange(phase) {
            const isBefore = phase === 'before';
            const checked = document.getElementById(`phase-${phase}`).checked;
            
            const beforeVal = isBefore ? checked : false;
            const afterVal = !isBefore ? checked : false;
            
            const elBefore = document.getElementById('phase-before');
            if (elBefore) elBefore.checked = beforeVal;
            const elAfter = document.getElementById('phase-after');
            if (elAfter) elAfter.checked = afterVal;
        }

        function isValidTime(us) {
            return typeof us === 'number' && Number.isFinite(us) && us > 0;
        }

        function formatCsvMs(us, allowZero = false) {
            if (typeof us !== 'number' || !Number.isFinite(us)) return '--';
            if (allowZero ? us < 0 : us <= 0) return '--';
            const ms = us / 1000.0;
            return (ms > 0 && ms < 1) ? ms.toFixed(4) : ms.toFixed(3);
        }

        function formatCsvSpeedDenom(denom) {
            if (!Number.isFinite(denom) || denom <= 0) return '--';
            if (denom >= 10) return String(Math.round(denom));
            if (denom >= 1) return String(Number(denom.toFixed(1)));
            return String(Number(denom.toFixed(3)));
        }

        function formatCsvSpeed(s) {
            if (!s || s === '--') return '--';
            const sec = parseNom(String(s).trim());
            return sec > 0 ? formatCsvSpeedDenom(1.0 / sec) : '--';
        }

        function formatCsvSpeedFromUs(us) {
            return isValidTime(us) ? formatCsvSpeedDenom(1000000.0 / us) : '--';
        }

        function getSpeedsScaleLabel() {
            const v = currentSettings ? currentSettings.speeds : undefined;
            if (v == 0) return 'Old';
            if (v == 1) return 'New';
            if (v == 2) return 'Log';
            return '--';
        }

        function getFocalOrientationLabel(focalRecords) {
            const hasVert = focalRecords.some(m => m._mode == 1);
            const hasHoriz = focalRecords.some(m => m._mode == 2);
            if (hasVert && !hasHoriz) return 'Vertical';
            if (hasHoriz && !hasVert) return 'Horizontal';
            if (hasVert && hasHoriz) return 'Vertical & Horizontal';
            return '';
        }

        function formatCsvSignedMs(us) {
            if (typeof us !== 'number' || !Number.isFinite(us)) return '--';
            const ms = us / 1000.0;
            return (ms > 0 ? '+' : '') + ms.toFixed(3);
        }

        function formatEvStr(val, suffix = '') {
            if (typeof val !== 'number' || !Number.isFinite(val)) return '--';
            return (val > 0 ? '+' : '') + val.toFixed(2) + suffix;
        }

        function csvCell(val) {
            const s = (val === undefined || val === null) ? '' : String(val);
            return /[",\r\n]/.test(s) ? '"' + s.replace(/"/g, '""') + '"' : s;
        }

        function escapeHtml(val) {
            return String(val ?? '').replace(/[&<>"']/g, ch => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]));
        }

        function setExportSectionState(chkId, badgeId, lblId, count) {
            const chk = document.getElementById(chkId);
            const badge = document.getElementById(badgeId);
            const lbl = document.getElementById(lblId);
            const hasData = count > 0;
            if (chk) {
                chk.disabled = !hasData;
                chk.checked = hasData;
            }
            if (badge) badge.innerText = hasData ? `${count} tests` : 'No data';
            if (lbl) {
                lbl.style.opacity = hasData ? '1' : '0.5';
                lbl.style.cursor = hasData ? 'pointer' : 'not-allowed';
            }
        }

        function aggregateSpeedStats(records, isFocal = false) {
            const aggs = {};
            records.forEach(m => {
                const nom = m.nominal || 'Unknown';
                if (!aggs[nom]) aggs[nom] = { eSum: 0, eCount: 0, errs: [], times: [], count: 0 };
                const rawErr = isFocal
                    ? (m.ev_error !== undefined ? m.ev_error : m.ev_error_b)
                    : m.ev_error;
                if (typeof rawErr === 'number' && Number.isFinite(rawErr)) {
                    aggs[nom].eSum += rawErr;
                    aggs[nom].eCount++;
                    aggs[nom].errs.push(rawErr);
                }
                const tVal = isFocal ? (isValidTime(m.tb) ? m.tb : m.time) : m.time;
                if (isValidTime(tVal)) {
                    aggs[nom].times.push(tVal);
                }
                aggs[nom].count++;
            });
            const labels = Object.keys(aggs).sort((a, b) => parseNom(b) - parseNom(a));
            const rows = labels.map(l => {
                const a = aggs[l];
                const hasTime = a.times.length > 0;
                const avgTime = hasTime ? a.times.reduce((s, v) => s + v, 0) / a.times.length : null;
                const range = hasTime ? Math.max(...a.times) - Math.min(...a.times) : null;
                const variance = hasTime ? a.times.reduce((s, v) => s + Math.pow(v - avgTime, 2), 0) / a.times.length : null;
                const sd = hasTime ? Math.sqrt(variance) : null;
                const avgEv = a.eCount > 0 ? a.eSum / a.eCount : null;
                const sdEv = a.errs.length >= 2
                    ? Math.sqrt(a.errs.reduce((s, v) => s + Math.pow(v - avgEv, 2), 0) / a.errs.length)
                    : 0;
                return { nominal: l, count: a.count, avgEv, sdEv, avgTime, range, sd, hasTime };
            });
            return { labels, rows };
        }

        function aggregateExposureStats(records) {
            const aggs = {};
            records.forEach(m => {
                const v = parseInt(m.ev_setting || 0);
                const l = `EV ${v}`;
                if (!aggs[l]) aggs[l] = { evVal: v, nom: '--', eSum: 0, eCount: 0, errs: [], times: [], count: 0 };
                if (aggs[l].nom === '--' && m.nominal && m.nominal !== '--') {
                    aggs[l].nom = m.nominal;
                }
                if (typeof m.ev_error === 'number' && Number.isFinite(m.ev_error)) {
                    aggs[l].eSum += m.ev_error;
                    aggs[l].eCount++;
                    aggs[l].errs.push(m.ev_error);
                }
                if (isValidTime(m.time)) {
                    aggs[l].times.push(m.time);
                }
                aggs[l].count++;
            });
            const labels = Object.keys(aggs).sort((a, b) => aggs[a].evVal - aggs[b].evVal);
            const rows = labels.map(l => {
                const a = aggs[l];
                const hasTime = a.times.length > 0;
                const avgTime = hasTime ? a.times.reduce((s, v) => s + v, 0) / a.times.length : null;
                const avgEv = a.eCount > 0 ? a.eSum / a.eCount : null;
                const sdEv = a.errs.length >= 2
                    ? Math.sqrt(a.errs.reduce((s, v) => s + Math.pow(v - avgEv, 2), 0) / a.errs.length)
                    : 0;
                return { label: l, evVal: a.evVal, nominal: a.nom, count: a.count, avgEv, sdEv, avgTime, hasTime };
            });
            return { labels, rows };
        }

        function aggregateFocalStats(records) {
            const aggs = {};
            records.forEach(m => {
                const nom = m.nominal || 'Unknown';
                if (!aggs[nom]) aggs[nom] = { tb: [], to: [], tc: [], cErrSum: 0, cErrCount: 0, eErrSum: 0, eErrCount: 0, count: 0 };
                const centerUs = isValidTime(m.tb) ? m.tb : m.time;
                if (isValidTime(centerUs)) aggs[nom].tb.push(centerUs);
                if (isValidTime(m.toc)) aggs[nom].to.push(m.toc);
                if (isValidTime(m.tcc)) aggs[nom].tc.push(m.tcc);
                const cErr = m.ev_error !== undefined ? m.ev_error : m.ev_error_b;
                if (typeof cErr === 'number' && Number.isFinite(cErr)) {
                    aggs[nom].cErrSum += cErr;
                    aggs[nom].cErrCount++;
                }
                const eErr = getFocalEdgeEvError(m);
                if (typeof eErr === 'number' && Number.isFinite(eErr)) {
                    aggs[nom].eErrSum += eErr;
                    aggs[nom].eErrCount++;
                }
                aggs[nom].count++;
            });
            const avg = arr => arr.length > 0 ? arr.reduce((s, v) => s + v, 0) / arr.length : null;
            const labels = Object.keys(aggs).sort((a, b) => parseNom(b) - parseNom(a));
            const rows = labels.map(l => {
                const a = aggs[l];
                const avgTb = avg(a.tb);
                const avgTo = avg(a.to);
                const avgTc = avg(a.tc);
                const avgCenterEv = a.cErrCount > 0 ? a.cErrSum / a.cErrCount : null;
                const avgEdgeEv = a.eErrCount > 0 ? a.eErrSum / a.eErrCount : null;
                return { nominal: l, count: a.count, avgTb, hasTb: avgTb !== null, avgTo, avgTc, avgCenterEv, avgEdgeEv };
            });
            return { labels, rows };
        }

        function getFocalEdgeEvError(m) {
            if (typeof m.ev_error_ac === 'number' && Number.isFinite(m.ev_error_ac)) return m.ev_error_ac;
            if (typeof m.ev_error_a === 'number' && Number.isFinite(m.ev_error_a) && typeof m.ev_error_c === 'number' && Number.isFinite(m.ev_error_c)) {
                return m.ev_error_a - m.ev_error_c;
            }
            if (isValidTime(m.ta) && isValidTime(m.tc)) return Math.log2(m.ta / m.tc);
            return null;
        }

        function getFocalEdgeEvLabel(focalRecords, forCsv = false) {
            const hasVert = focalRecords.some(m => m._mode == 1);
            const hasHoriz = focalRecords.some(m => m._mode == 2);
            if (hasVert && !hasHoriz) return forCsv ? 'Top vs Bottom Error (EV)' : 'Top vs Bottom Error';
            if (hasHoriz && !hasVert) return forCsv ? 'Left vs Right Error (EV)' : 'Left vs Right Error';
            return forCsv ? 'Top vs Bottom / Left vs Right Error (EV)' : 'Edge-to-Edge Error';
        }

        function openCsvExportModal() {
            const modal = document.getElementById('csv-export-modal');
            if (!modal) return;

            const currentCamId = (document.getElementById('camera-id')?.value || '').trim();
            const modalCamInput = document.getElementById('csv-camera-id-input');
            if (modalCamInput) modalCamInput.value = currentCamId;

            const isBefore = document.getElementById('phase-before')?.checked || false;
            const isAfter = document.getElementById('phase-after')?.checked || false;
            const rBefore = document.getElementById('csv-radio-before');
            if (rBefore) rBefore.checked = isBefore;
            const rAfter = document.getElementById('csv-radio-after');
            if (rAfter) rAfter.checked = isAfter;

            const camErr = document.getElementById('csv-cam-err');
            if (camErr) camErr.style.display = 'none';
            const phaseErr = document.getElementById('csv-phase-err');
            if (phaseErr) phaseErr.style.display = 'none';
            const valAlert = document.getElementById('csv-validation-alert');
            if (valAlert) valAlert.style.display = 'none';
            if (modalCamInput) modalCamInput.style.borderColor = '';

            const simpleCount = sessionHistory.filter(m => m._mode == 0 || m._mode == 5).length;
            const focalCount = sessionHistory.filter(m => m._mode == 1 || m._mode == 2).length;
            const exposureCount = sessionHistory.filter(m => m._mode == 4).length;

            setExportSectionState('csv-sec-simple', 'csv-badge-simple', 'csv-lbl-sec-simple', simpleCount);
            setExportSectionState('csv-sec-focal', 'csv-badge-focal', 'csv-lbl-sec-focal', focalCount);
            setExportSectionState('csv-sec-exposure', 'csv-badge-exposure', 'csv-lbl-sec-exposure', exposureCount);

            modal.style.display = 'flex';
        }

        function closeCsvExportModal() {
            const modal = document.getElementById('csv-export-modal');
            if (modal) modal.style.display = 'none';
        }

        function exportCSV() {
            openCsvExportModal();
        }

        function generateCsvExport() {
            const camId = (document.getElementById('csv-camera-id-input')?.value || '').trim();
            const isBefore = document.getElementById('csv-radio-before')?.checked || false;
            const isAfter = document.getElementById('csv-radio-after')?.checked || false;

            const camErr = document.getElementById('csv-cam-err');
            const phaseErr = document.getElementById('csv-phase-err');
            const alertBox = document.getElementById('csv-validation-alert');
            const camInput = document.getElementById('csv-camera-id-input');

            let hasError = false;
            let errorMsg = [];

            if (!camId) {
                if (camErr) camErr.style.display = 'inline';
                if (camInput) camInput.style.borderColor = 'var(--danger)';
                errorMsg.push("Camera ID / Serial Number is required.");
                hasError = true;
            } else {
                if (camErr) camErr.style.display = 'none';
                if (camInput) camInput.style.borderColor = '';
            }

            if (!isBefore && !isAfter) {
                if (phaseErr) phaseErr.style.display = 'inline';
                errorMsg.push("Please select whether this test is Before or After Adjustment.");
                hasError = true;
            } else {
                if (phaseErr) phaseErr.style.display = 'none';
            }

            const incSimple = document.getElementById('csv-sec-simple')?.checked && !document.getElementById('csv-sec-simple')?.disabled;
            const incFocal = document.getElementById('csv-sec-focal')?.checked && !document.getElementById('csv-sec-focal')?.disabled;
            const incExposure = document.getElementById('csv-sec-exposure')?.checked && !document.getElementById('csv-sec-exposure')?.disabled;
            const incShots = document.getElementById('csv-sec-shots')?.checked;

            if (!incSimple && !incFocal && !incExposure) {
                errorMsg.push("Please select at least one test section to include in the CSV.");
                hasError = true;
            }

            if (hasError) {
                if (alertBox) {
                    alertBox.innerHTML = errorMsg.join("<br>");
                    alertBox.style.display = 'block';
                }
                return;
            }

            if (alertBox) alertBox.style.display = 'none';

            // Sync with main UI
            syncModalCameraId(camId);
            syncModalPhase(isBefore ? 'before' : 'after');

            const now = new Date();
            const dateStr = now.getFullYear() + "-" + String(now.getMonth()+1).padStart(2, '0') + "-" + String(now.getDate()).padStart(2, '0');
            const timeStr = String(now.getHours()).padStart(2, '0') + String(now.getMinutes()).padStart(2, '0');
            const timeFormatted = String(now.getHours()).padStart(2, '0') + ":" + String(now.getMinutes()).padStart(2, '0');
            const phaseStr = isBefore ? "_Before" : "_After";
            const phaseLabel = isBefore ? "Before Adjustment" : "After Adjustment";

            const coveredTests = [];
            if (incSimple) coveredTests.push("ShutterSpeed");
            if (incFocal) coveredTests.push("FocalPlane");
            if (incExposure) coveredTests.push("Exposure");

            const speedsScale = getSpeedsScaleLabel();
            const expRecordsForMeta = incExposure ? sessionHistory.filter(m => m._mode == 4) : [];
            const kFactorLabel = (expRecordsForMeta.length > 0 && expRecordsForMeta[0].k_value)
                ? expRecordsForMeta[0].k_value
                : ((currentSettings && currentSettings.kValue) ? '14.03' : '12.50');

            const comments = (document.getElementById('csv-comments-input')?.value || '').trim() || 'n/a';
            let csvContent = `Camera ID,${csvCell(camId)}\r\n`;
            csvContent += `Tester Platform,${csvCell(TESTER_FIRMWARE_VERSION)}\r\n`;
            csvContent += `Date,${dateStr} ${timeFormatted}\r\n`;
            csvContent += `Service Phase,${phaseLabel}\r\n`;
            csvContent += `Included Tests,${coveredTests.join("; ")}\r\n`;
            csvContent += `Speeds Scale,${csvCell(speedsScale)}\r\n`;
            if (incExposure) {
                csvContent += `K-Factor,${csvCell(kFactorLabel)}\r\n`;
            }
            csvContent += `Comments,${csvCell(comments)}\r\n`;

            // SECTION 1: SHUTTER SPEED ACCURACY
            if (incSimple) {
                const simpleData = sessionHistory.filter(m => m._mode == 0 || m._mode == 5);
                if (simpleData.length > 0) {
                    csvContent += "\r\n[SHUTTER SPEED ACCURACY]\r\n";
                    csvContent += "Summary Statistics\r\n";
                    csvContent += "Nominal (1/ s),Shutter Speed (1/ s),Shutter Time (ms),Error (EV),Range (ms),Std Dev (ms),Tests\r\n";

                    const stats = aggregateSpeedStats(simpleData, false);
                    stats.rows.forEach(r => {
                        const avgSpeed = r.hasTime ? formatCsvSpeedFromUs(r.avgTime) : '--';
                        csvContent += `${formatCsvSpeed(r.nominal)},${avgSpeed},${formatCsvMs(r.avgTime)},${formatEvStr(r.avgEv)},${formatCsvMs(r.range, true)},${formatCsvMs(r.sd, true)},${r.count}\r\n`;
                    });

                    if (incShots) {
                        csvContent += "\r\nMeasurement Logs\r\n";
                        csvContent += "Shot #,Nominal (1/ s),Shutter Speed (1/ s),Shutter Time (ms),Error (EV)\r\n";
                        const sortedSimple = [...simpleData].reverse();
                        sortedSimple.forEach((m, i) => {
                            const shotNum = i + 1;
                            const nom = m.nominal || '--';
                            const spd = formatCsvSpeedFromUs(m.time);
                            const tMs = formatCsvMs(m.time);
                            const err = formatEvStr(m.ev_error);
                            csvContent += `${shotNum},${formatCsvSpeed(nom)},${spd},${tMs},${err}\r\n`;
                        });
                    }
                }
            }

            // SECTION 2: FOCAL PLANE SHUTTER & CURTAINS
            if (incFocal && sessionHistory.some(m => m._mode == 1 || m._mode == 2)) {
                const focalData = sessionHistory.filter(m => m._mode == 1 || m._mode == 2);
                if (focalData.length > 0) {
                    const edgeEvHeader = getFocalEdgeEvLabel(focalData, true);
                    const orient = getFocalOrientationLabel(focalData);
                    const orientSuffix = orient ? ` (${orient})` : '';
                    csvContent += `\r\n[FOCAL PLANE SHUTTER & CURTAINS${orientSuffix}]\r\n`;
                    csvContent += "Summary Statistics\r\n";
                    csvContent += `Nominal (1/ s),Avg Speed Center (1/ s),Avg Center B (ms),Avg Open To (ms),Avg Close Tc (ms),Center Error (EV),${csvCell(edgeEvHeader)},Tests\r\n`;

                    const fStats = aggregateFocalStats(focalData);
                    fStats.rows.forEach(r => {
                        const avgSpd = r.hasTb ? formatCsvSpeedFromUs(r.avgTb) : '--';
                        csvContent += `${formatCsvSpeed(r.nominal)},${avgSpd},${formatCsvMs(r.avgTb)},${formatCsvMs(r.avgTo)},${formatCsvMs(r.avgTc)},${formatEvStr(r.avgCenterEv)},${formatEvStr(r.avgEdgeEv)},${r.count}\r\n`;
                    });

                    if (incShots) {
                        csvContent += "\r\nMeasurement Logs\r\n";
                        csvContent += `Shot #,Nominal (1/ s),Speed Center (1/ s),Center Time B (ms),Edge A (ms),Edge C (ms),Opening To (ms),Closing Tc (ms),Center Error (EV),${csvCell(edgeEvHeader)}\r\n`;
                        const sortedFocal = [...focalData].reverse();
                        sortedFocal.forEach((m, i) => {
                            const shotNum = i + 1;
                            const nom = m.nominal || '--';
                            const centerUs = isValidTime(m.tb) ? m.tb : m.time;
                            const spd = formatCsvSpeedFromUs(centerUs);
                            const tCenter = formatCsvMs(centerUs);
                            const tA = formatCsvMs(m.ta);
                            const tC = formatCsvMs(m.tc);
                            const tTo = formatCsvMs(m.toc);
                            const tTc = formatCsvMs(m.tcc);
                            const errVal = m.ev_error !== undefined ? m.ev_error : m.ev_error_b;
                            const errStr = formatEvStr(errVal);
                            const edgeEvStr = formatEvStr(getFocalEdgeEvError(m));
                            csvContent += `${shotNum},${formatCsvSpeed(nom)},${spd},${tCenter},${tA},${tC},${tTo},${tTc},${errStr},${edgeEvStr}\r\n`;
                        });
                    }
                }
            }

            // SECTION 3: EXPOSURE ACCURACY
            if (incExposure) {
                const expData = sessionHistory.filter(m => m._mode == 4);
                if (expData.length > 0) {
                    csvContent += "\r\n[EXPOSURE ACCURACY]\r\n";
                    csvContent += "Summary Statistics\r\n";
                    csvContent += "Light Level (EV),Nominal Speed (1/ s),Avg Measured Speed (1/ s),Shutter Time (ms),Error (EV),Tests\r\n";

                    const expStats = aggregateExposureStats(expData);
                    expStats.rows.forEach(r => {
                        const avgSpd = r.hasTime ? formatCsvSpeedFromUs(r.avgTime) : '--';
                        csvContent += `${r.evVal},${formatCsvSpeed(r.nominal)},${avgSpd},${formatCsvMs(r.avgTime)},${formatEvStr(r.avgEv)},${r.count}\r\n`;
                    });

                    if (incShots) {
                        csvContent += "\r\nMeasurement Logs\r\n";
                        csvContent += "Shot #,Light Level (EV),Nominal Speed (1/ s),Measured Speed (1/ s),Measured Time (ms),Error (EV),K-Factor\r\n";
                        const sortedExp = [...expData].reverse();
                        sortedExp.forEach((m, i) => {
                            const shotNum = i + 1;
                            const evNum = parseInt(m.ev_setting || 0);
                            const nom = m.nominal || '--';
                            const tMs = formatCsvMs(m.time);
                            const spd = formatCsvSpeedFromUs(m.time);
                            const err = formatEvStr(m.ev_error);
                            const k = m.k_value || (currentSettings.kValue ? '14.03' : '12.50');
                            csvContent += `${shotNum},${evNum},${formatCsvSpeed(nom)},${spd},${tMs},${err},${csvCell(k)}\r\n`;
                        });
                    }
                }
            }

            const cleanCamId = camId.replace(/[^a-z0-9_.-]/gi, '_');
            const testsTag = coveredTests.join("_") || "TestResults";
            const filename = `${cleanCamId}_${testsTag}${phaseStr}_${dateStr}_${timeStr}.csv`;

            const blob = new Blob([csvContent], { type: 'text/csv;charset=utf-8;' });
            const url = URL.createObjectURL(blob);
            const link = document.createElement("a");
            link.setAttribute("href", url);
            link.setAttribute("download", filename);
            document.body.appendChild(link);
            link.click();
            document.body.removeChild(link);

            closeCsvExportModal();
        }

        function openWifiModal() {
            document.getElementById('wifi-modal').style.display = 'flex';
            scanWifiNetworks();
        }

        function closeWifiModal() {
            document.getElementById('wifi-modal').style.display = 'none';
        }

        function togglePasswordVisibility() {
            const pw = document.getElementById('wifi-password-input');
            pw.type = (pw.type === 'password') ? 'text' : 'password';
        }

        function handleSsidSelect(val) {
            const manualDiv = document.getElementById('wifi-manual-ssid-group');
            if (manualDiv) {
                manualDiv.style.display = (val === '__manual__') ? 'block' : 'none';
            }
        }

        async function scanWifiNetworks() {
            const scanBtn = document.getElementById('wifi-scan-btn');
            const select = document.getElementById('wifi-ssid-select');
            const statusMsg = document.getElementById('wifi-status-msg');
            if (scanBtn) { scanBtn.disabled = true; scanBtn.innerText = 'Scanning...'; }
            if (statusMsg) statusMsg.innerText = 'Scanning nearby networks...';
            try {
                let res = await fetch('/api/wifi/scan');
                let data = await res.json();
                if (res.status === 202) {
                    setTimeout(scanWifiNetworks, 2000);
                    return;
                }
                if (select) {
                    select.innerHTML = '';
                    if (Array.isArray(data) && data.length > 0) {
                        data.sort((a,b) => b.rssi - a.rssi);
                        data.forEach(net => {
                            if (!net.ssid) return;
                            const opt = document.createElement('option');
                            opt.value = net.ssid;
                            const lock = net.secure ? '🔒' : '🔓';
                            opt.innerText = `${net.ssid} (${net.rssi} dBm) ${lock}`;
                            select.appendChild(opt);
                        });
                        const manualOpt = document.createElement('option');
                        manualOpt.value = '__manual__';
                        manualOpt.innerText = '➕ Other (Manual SSID)...';
                        select.appendChild(manualOpt);
                        if (statusMsg) statusMsg.innerText = `Found ${data.length} networks.`;
                    } else {
                        select.innerHTML = '<option value="">No networks found</option>';
                        if (statusMsg) statusMsg.innerText = 'No networks found. Try scanning again.';
                    }
                }
            } catch(err) {
                if (statusMsg) statusMsg.innerText = 'Scan error: ' + err.message;
            } finally {
                if (scanBtn) { scanBtn.disabled = false; scanBtn.innerText = '🔄 Re-scan'; }
            }
        }

        async function submitWifiConnect() {
            const select = document.getElementById('wifi-ssid-select');
            let ssid = select ? select.value : '';
            if (ssid === '__manual__') {
                const manualInput = document.getElementById('wifi-manual-ssid-input');
                ssid = manualInput ? manualInput.value.trim() : '';
            }
            const passwordInput = document.getElementById('wifi-password-input');
            const password = passwordInput ? passwordInput.value : '';
            const connectBtn = document.getElementById('wifi-connect-btn');
            const statusMsg = document.getElementById('wifi-status-msg');
            
            if (!ssid) {
                alert('Please select or enter a Wi-Fi network name.');
                return;
            }
            
            if (connectBtn) { connectBtn.disabled = true; connectBtn.innerText = 'Connecting...'; }
            if (statusMsg) statusMsg.innerText = `Sending credentials for "${ssid}"...`;
            
            try {
                const res = await fetch('/api/wifi/connect', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify({ssid: ssid, password: password})
                });
                if (res.ok) {
                    if (statusMsg) statusMsg.innerHTML = `<strong>Connecting to "${ssid}"...</strong><br>If on Standalone AP, your phone will disconnect.<br>Please reconnect your device to <strong>${ssid}</strong> and open <a href="http://cameratester.local" style="color:var(--accent-primary);">http://cameratester.local</a>.`;
                } else {
                    if (statusMsg) statusMsg.innerText = 'Failed to submit Wi-Fi settings.';
                    if (connectBtn) { connectBtn.disabled = false; connectBtn.innerText = 'Save & Connect'; }
                }
            } catch(err) {
                if (statusMsg) statusMsg.innerHTML = `Connection requested!<br>Please reconnect your device to <strong>${ssid}</strong> and open <a href="http://cameratester.local" style="color:var(--accent-primary);">http://cameratester.local</a>.`;
            }
        }

        function openPdfExportModal() {
            const modal = document.getElementById('pdf-export-modal');
            if (!modal) return;

            const currentCamId = (document.getElementById('camera-id')?.value || '').trim();
            const modalCamInput = document.getElementById('pdf-camera-id-input');
            if (modalCamInput) modalCamInput.value = currentCamId;

            const isBefore = document.getElementById('phase-before')?.checked || false;
            const isAfter = document.getElementById('phase-after')?.checked || false;
            document.getElementById('pdf-radio-before').checked = isBefore;
            document.getElementById('pdf-radio-after').checked = isAfter;

            document.getElementById('pdf-cam-err').style.display = 'none';
            document.getElementById('pdf-phase-err').style.display = 'none';
            document.getElementById('pdf-validation-alert').style.display = 'none';
            if (modalCamInput) modalCamInput.style.borderColor = '';

            const simpleCount = sessionHistory.filter(m => m._mode == 0 || m._mode == 5).length;
            const focalCount = sessionHistory.filter(m => m._mode == 1 || m._mode == 2).length;
            const exposureCount = sessionHistory.filter(m => m._mode == 4).length;

            setExportSectionState('pdf-sec-simple', 'pdf-badge-simple', 'lbl-sec-simple', simpleCount);
            setExportSectionState('pdf-sec-focal', 'pdf-badge-focal', 'lbl-sec-focal', focalCount);
            setExportSectionState('pdf-sec-exposure', 'pdf-badge-exposure', 'lbl-sec-exposure', exposureCount);

            modal.style.display = 'flex';
        }

        function closePdfExportModal() {
            const modal = document.getElementById('pdf-export-modal');
            if (modal) modal.style.display = 'none';
        }

        function syncModalCameraId(val) {
            const mainInput = document.getElementById('camera-id');
            if (mainInput && mainInput.value !== val) mainInput.value = val;
            const pdfInput = document.getElementById('pdf-camera-id-input');
            if (pdfInput && pdfInput.value !== val) pdfInput.value = val;
            const csvInput = document.getElementById('csv-camera-id-input');
            if (csvInput && csvInput.value !== val) csvInput.value = val;
            localStorage.setItem('fct_camera_id', val);
            if (val.trim()) {
                const pdfErr = document.getElementById('pdf-cam-err');
                if (pdfErr) pdfErr.style.display = 'none';
                if (pdfInput) pdfInput.style.borderColor = '';
                const csvErr = document.getElementById('csv-cam-err');
                if (csvErr) csvErr.style.display = 'none';
                if (csvInput) csvInput.style.borderColor = '';
                const pdfAlert = document.getElementById('pdf-validation-alert');
                if (pdfAlert) pdfAlert.style.display = 'none';
                const csvAlert = document.getElementById('csv-validation-alert');
                if (csvAlert) csvAlert.style.display = 'none';
            }
        }

        function syncModalComments(val) {
            const pdfInput = document.getElementById('pdf-comments-input');
            if (pdfInput && pdfInput.value !== val) pdfInput.value = val;
            const csvInput = document.getElementById('csv-comments-input');
            if (csvInput && csvInput.value !== val) csvInput.value = val;
        }

        function syncModalPhase(phase) {
            handlePhaseChange(phase);
            const isBefore = (phase === 'before');
            const pdfB = document.getElementById('pdf-radio-before');
            if (pdfB) pdfB.checked = isBefore;
            const pdfA = document.getElementById('pdf-radio-after');
            if (pdfA) pdfA.checked = !isBefore;
            const csvB = document.getElementById('csv-radio-before');
            if (csvB) csvB.checked = isBefore;
            const csvA = document.getElementById('csv-radio-after');
            if (csvA) csvA.checked = !isBefore;

            const pdfErr = document.getElementById('pdf-phase-err');
            if (pdfErr) pdfErr.style.display = 'none';
            const csvErr = document.getElementById('csv-phase-err');
            if (csvErr) csvErr.style.display = 'none';
            const pdfAlert = document.getElementById('pdf-validation-alert');
            if (pdfAlert) pdfAlert.style.display = 'none';
            const csvAlert = document.getElementById('csv-validation-alert');
            if (csvAlert) csvAlert.style.display = 'none';
        }

        function createPrintChartImage({ type, labels, values, errorBars, xLabel, yLabel }) {
            if (typeof Chart === 'undefined' || !labels || labels.length === 0) return null;
            const safeValues = values.map(v => (typeof v === 'number' && Number.isFinite(v)) ? v : 0);
            const hasBars = Array.isArray(errorBars) && errorBars.length > 0;
            const bounds = hasBars ? computeErrorBarBounds(safeValues, errorBars) : { min: undefined, max: undefined };
            const width = 820;
            const height = 320;
            const wrapper = document.createElement('div');
            wrapper.style.cssText = `position:fixed;left:-9999px;top:0;width:${width}px;height:${height}px;pointer-events:none;visibility:hidden;`;
            const canvas = document.createElement('canvas');
            canvas.width = width;
            canvas.height = height;
            wrapper.appendChild(canvas);
            document.body.appendChild(wrapper);

            let tempChart = null;
            try {
                const whiteBgPlugin = {
                    id: 'whiteBgPrint',
                    beforeDraw: (chart) => {
                        const c = chart.ctx;
                        c.save();
                        c.fillStyle = '#ffffff';
                        c.fillRect(0, 0, chart.width, chart.height);
                        c.restore();
                    }
                };
                const printErrorBarPlugin = createErrorBarPlugin('#334155');
                const dataset = (type === 'bar')
                    ? {
                        label: yLabel,
                        data: safeValues,
                        errorBars: errorBars || [],
                        backgroundColor: (c) => getAccuracyColor(c.raw),
                        borderColor: (c) => getAccuracyColor(c.raw),
                        borderWidth: 1,
                        maxBarThickness: 50
                    }
                    : {
                        label: yLabel,
                        data: safeValues,
                        errorBars: errorBars || [],
                        borderColor: '#14b8a6',
                        pointBackgroundColor: (c) => getAccuracyColor(c.raw),
                        pointRadius: 6,
                        pointHoverRadius: 6,
                        tension: 0,
                        borderWidth: 3,
                        fill: false
                    };

                tempChart = new Chart(canvas, {
                    type: type,
                    data: { labels: labels, datasets: [dataset] },
                    options: {
                        responsive: false,
                        maintainAspectRatio: false,
                        animation: false,
                        devicePixelRatio: 2,
                        scales: {
                            y: {
                                beginAtZero: true,
                                suggestedMin: bounds.min,
                                suggestedMax: bounds.max,
                                grid: {
                                    color: (c) => c.tick.value === 0 ? '#0f172a' : '#e2e8f0',
                                    lineWidth: (c) => c.tick.value === 0 ? 2 : 1
                                },
                                ticks: { color: '#334155' },
                                title: {
                                    display: true,
                                    text: yLabel,
                                    color: '#0f172a',
                                    font: { family: 'sans-serif', size: 12, weight: 'bold' }
                                }
                            },
                            x: {
                                grid: { color: '#e2e8f0' },
                                ticks: { color: '#334155' },
                                title: {
                                    display: true,
                                    text: xLabel,
                                    color: '#0f172a',
                                    font: { family: 'sans-serif', size: 12, weight: 'bold' }
                                }
                            }
                        },
                        plugins: { legend: { display: false } }
                    },
                    plugins: [whiteBgPlugin, printErrorBarPlugin]
                });
                const dataUrl = canvas.toDataURL('image/png');
                return (dataUrl && dataUrl.startsWith('data:image/png;base64,') && dataUrl.length > 100) ? dataUrl : null;
            } catch (e) {
                console.error("Error rendering offscreen chart for print:", e);
                return null;
            } finally {
                if (tempChart) {
                    try { tempChart.destroy(); } catch (e) {}
                }
                if (wrapper.parentNode) wrapper.parentNode.removeChild(wrapper);
            }
        }

        function generatePdfReport() {
            const modalCamInput = document.getElementById('pdf-camera-id-input');
            const camId = (modalCamInput?.value || '').trim();
            const isBefore = document.getElementById('pdf-radio-before')?.checked;
            const isAfter = document.getElementById('pdf-radio-after')?.checked;

            let hasError = false;
            const alertBox = document.getElementById('pdf-validation-alert');
            let errMessages = [];

            if (!camId) {
                hasError = true;
                document.getElementById('pdf-cam-err').style.display = 'inline';
                if (modalCamInput) modalCamInput.style.borderColor = 'var(--danger)';
                errMessages.push('Camera ID is required.');
            }

            if (!isBefore && !isAfter) {
                hasError = true;
                document.getElementById('pdf-phase-err').style.display = 'inline';
                errMessages.push('Service Phase is required (Before or After Adjustment).');
            }

            const incSimple = document.getElementById('pdf-sec-simple')?.checked && !document.getElementById('pdf-sec-simple')?.disabled;
            const incFocal = document.getElementById('pdf-sec-focal')?.checked && !document.getElementById('pdf-sec-focal')?.disabled;
            const incExposure = document.getElementById('pdf-sec-exposure')?.checked && !document.getElementById('pdf-sec-exposure')?.disabled;
            const incShots = document.getElementById('pdf-sec-shots')?.checked;

            if (!incSimple && !incFocal && !incExposure) {
                hasError = true;
                errMessages.push('Please select at least one test section to include.');
            }

            if (hasError) {
                if (alertBox) {
                    alertBox.innerHTML = errMessages.join('<br>');
                    alertBox.style.display = 'block';
                }
                return;
            }

            if (alertBox) alertBox.style.display = 'none';
            closePdfExportModal();

            const comments = (document.getElementById('pdf-comments-input')?.value || '').trim() || 'n/a';
            const incErrorBars = !!document.getElementById('pdf-sec-errbars')?.checked;
            renderPrintableCertificate({
                camId: camId,
                phase: isBefore ? 'Before Adjustment' : 'After Adjustment',
                comments: comments,
                incSimple: incSimple,
                incFocal: incFocal,
                incExposure: incExposure,
                incShots: incShots,
                incErrorBars: incErrorBars
            });
        }

        function renderPrintableCertificate(opts) {
            const now = new Date();
            const dateStr = now.getFullYear() + "-" + String(now.getMonth()+1).padStart(2, '0') + "-" + String(now.getDate()).padStart(2, '0');
            const timeStr = String(now.getHours()).padStart(2, '0') + ":" + String(now.getMinutes()).padStart(2, '0');
            const timeFileStr = String(now.getHours()).padStart(2, '0') + String(now.getMinutes()).padStart(2, '0');
            const cleanCamId = (opts.camId || 'Camera').replace(/[^a-z0-9_.-]/gi, '_');
            const phaseStr = (opts.phase === 'Before Adjustment') ? '_Before' : (opts.phase === 'After Adjustment' ? '_After' : '');

            const coveredTests = [];
            if (opts.incSimple) coveredTests.push("ShutterSpeed");
            if (opts.incFocal) coveredTests.push("FocalPlane");
            if (opts.incExposure) coveredTests.push("Exposure");
            const testsTag = coveredTests.join("_") || "TestResults";
            const pdfFileName = `${cleanCamId}_${testsTag}${phaseStr}_${dateStr}_${timeFileStr}`;

            const speedsScale = getSpeedsScaleLabel();
            const expMetaRecs = opts.incExposure ? sessionHistory.filter(m => m._mode == 4) : [];
            const kFactorLabel = (expMetaRecs.length > 0 && expMetaRecs[0].k_value)
                ? expMetaRecs[0].k_value
                : ((currentSettings && currentSettings.kValue) ? '14.03' : '12.50');

            let sectionsHtml = '';

            // 1. Shutter Speed Accuracy
            if (opts.incSimple) {
                const simpleRecords = sessionHistory.filter(m => m._mode == 0 || m._mode == 5);
                if (simpleRecords.length > 0) {
                    const stats = aggregateSpeedStats(simpleRecords, false);
                    const simpleChartImg = createPrintChartImage({
                        type: 'line',
                        labels: stats.labels,
                        values: stats.rows.map(r => r.avgEv ?? 0),
                        errorBars: opts.incErrorBars ? stats.rows.map(r => ({ sd: r.sdEv || 0, count: r.count })) : [],
                        xLabel: 'Shutter Speed',
                        yLabel: 'EV Error'
                    });

                    let summaryRows = '';
                    stats.rows.forEach(r => {
                        summaryRows += `<tr>
                            <td style="font-weight:700;">${escapeHtml(r.nominal)}</td>
                            <td>${r.hasTime ? formatSpeed(r.avgTime) : '--'}</td>
                            <td>${r.hasTime ? formatTime(r.avgTime) : '--'}</td>
                            <td style="font-weight:600;">${formatEvStr(r.avgEv, ' EV')}</td>
                            <td>${r.hasTime ? formatTime(r.range) : '--'}</td>
                            <td>${r.hasTime ? ('&plusmn;' + formatTime(r.sd)) : '--'}</td>
                            <td>${r.count}</td>
                        </tr>`;
                    });

                    let chartBlock = simpleChartImg ? `<div style="text-align:center; margin: 10px 0 14px 0;"><img src="${simpleChartImg}" style="max-width:100%; max-height:280px; border:1px solid #e2e8f0; border-radius:4px;"></div>` : '';

                    let shotLogBlock = '';
                    if (opts.incShots) {
                        let shotRows = '';
                        const sortedShots = [...simpleRecords].reverse();
                        sortedShots.forEach((m, idx) => {
                            shotRows += `<tr>
                                <td>${idx + 1}</td>
                                <td>${escapeHtml(m.nominal || '--')}</td>
                                <td>${isValidTime(m.time) ? formatSpeed(m.time) : '--'}</td>
                                <td>${isValidTime(m.time) ? formatTime(m.time) : '--'}</td>
                                <td>${formatEvStr(m.ev_error, ' EV')}</td>
                            </tr>`;
                        });
                        shotLogBlock = `<div style="margin-top:14px;">
                            <div class="sub-heading">Individual Shutter Tests (${simpleRecords.length})</div>
                            <table class="data-table shot-log-table">
                                <thead><tr><th>#</th><th>Nominal</th><th>Measured Speed</th><th>Measured Time</th><th>Error</th></tr></thead>
                                <tbody>${shotRows}</tbody>
                            </table>
                        </div>`;
                    }

                    sectionsHtml += `<div class="report-section">
                        <div class="section-lead">
                            <h2>Shutter Speed Accuracy</h2>
                            ${chartBlock}
                            <div class="sub-block">
                                <div class="sub-heading">Summary Statistics</div>
                                <table class="data-table summary-table">
                                    <thead><tr><th>Nominal</th><th>Avg Speed</th><th>Avg Time</th><th>Error</th><th>Range</th><th>Std Dev</th><th>Tests</th></tr></thead>
                                    <tbody>${summaryRows}</tbody>
                                </table>
                            </div>
                        </div>
                        ${shotLogBlock}
                    </div>`;
                }
            }

            // 2. Focal Plane Shutter & Curtains
            if (opts.incFocal && sessionHistory.some(m => m._mode == 1 || m._mode == 2)) {
                const focalRecords = sessionHistory.filter(m => m._mode == 1 || m._mode == 2);
                if (focalRecords.length > 0) {
                    const edgeEvHeader = getFocalEdgeEvLabel(focalRecords, false);
                    const orient = getFocalOrientationLabel(focalRecords);
                    const orientTitle = orient ? ` &mdash; ${escapeHtml(orient)}` : '';
                    const fStats = aggregateFocalStats(focalRecords);

                    let summaryRows = '';
                    fStats.rows.forEach(r => {
                        summaryRows += `<tr>
                            <td style="font-weight:700;">${escapeHtml(r.nominal)}</td>
                            <td>${r.hasTb ? formatSpeed(r.avgTb) : '--'}</td>
                            <td>${r.hasTb ? formatTime(r.avgTb) : '--'}</td>
                            <td>${isValidTime(r.avgTo) ? formatTime(r.avgTo) : '--'}</td>
                            <td>${isValidTime(r.avgTc) ? formatTime(r.avgTc) : '--'}</td>
                            <td style="font-weight:600;">${formatEvStr(r.avgCenterEv, ' EV')}</td>
                            <td style="font-weight:600;">${formatEvStr(r.avgEdgeEv, ' EV')}</td>
                            <td>${r.count}</td>
                        </tr>`;
                    });

                    let shotLogBlock = '';
                    if (opts.incShots) {
                        let shotRows = '';
                        const sortedShots = [...focalRecords].reverse();
                        sortedShots.forEach((m, idx) => {
                            const shotNum = idx + 1;
                            const centerUs = isValidTime(m.tb) ? m.tb : m.time;
                            const spd = m.speed || (isValidTime(centerUs) ? formatSpeed(centerUs) : '--');
                            const tMs = isValidTime(centerUs) ? formatTime(centerUs) : '--';
                            const edges = `${isValidTime(m.ta) ? formatTime(m.ta) : '--'} / ${isValidTime(m.tc) ? formatTime(m.tc) : '--'}`;
                            const curt = `To: ${isValidTime(m.toc) ? formatTime(m.toc) : '--'} | Tc: ${isValidTime(m.tcc) ? formatTime(m.tcc) : '--'}`;
                            const errVal = m.ev_error !== undefined ? m.ev_error : m.ev_error_b;
                            const err = formatEvStr(errVal, ' EV');
                            const edgeEv = formatEvStr(getFocalEdgeEvError(m), ' EV');
                            shotRows += `<tr>
                                <td>${shotNum}</td>
                                <td style="font-weight:600;">${escapeHtml(m.nominal || '--')}</td>
                                <td>${escapeHtml(spd)}</td>
                                <td>${tMs}</td>
                                <td>${edges}</td>
                                <td>${curt}</td>
                                <td>${err}</td>
                                <td>${edgeEv}</td>
                            </tr>`;
                        });
                        shotLogBlock = `<div style="margin-top:14px;">
                            <div class="sub-heading">Focal Plane Shutter Actuations (${focalRecords.length} Tests)</div>
                            <table class="data-table shot-log-table">
                                <thead><tr><th>#</th><th>Nominal</th><th>Speed</th><th>Center (B)</th><th>Edges (A / C)</th><th>Curtains (Open / Close)</th><th>Center Error</th><th>${escapeHtml(edgeEvHeader)}</th></tr></thead>
                                <tbody>${shotRows}</tbody>
                            </table>
                        </div>`;
                    }

                    sectionsHtml += `<div class="report-section">
                        <div class="section-lead">
                            <h2>Focal Plane Shutter &amp; Curtains${orientTitle}</h2>
                            <div class="sub-block">
                                <div class="sub-heading">Summary Statistics</div>
                                <table class="data-table summary-table">
                                    <thead><tr><th>Nominal</th><th>Avg Speed</th><th>Avg Center (B)</th><th>Avg Open (To)</th><th>Avg Close (Tc)</th><th>Center Error</th><th>${escapeHtml(edgeEvHeader)}</th><th>Tests</th></tr></thead>
                                    <tbody>${summaryRows}</tbody>
                                </table>
                            </div>
                        </div>
                        ${shotLogBlock}
                    </div>`;
                }
            }

            // 3. Exposure Accuracy
            if (opts.incExposure) {
                const exposureRecords = sessionHistory.filter(m => m._mode == 4);
                if (exposureRecords.length > 0) {
                    const expStats = aggregateExposureStats(exposureRecords);
                    const exposureChartImg = createPrintChartImage({
                        type: 'bar',
                        labels: expStats.labels,
                        values: expStats.rows.map(r => r.avgEv ?? 0),
                        errorBars: opts.incErrorBars ? expStats.rows.map(r => ({ sd: r.sdEv || 0, count: r.count })) : [],
                        xLabel: 'EV Level',
                        yLabel: 'EV Error'
                    });

                    let summaryRows = '';
                    expStats.rows.forEach(r => {
                        summaryRows += `<tr>
                            <td style="font-weight:700;">${escapeHtml(r.label)}</td>
                            <td>${escapeHtml(r.nominal)}</td>
                            <td>${r.hasTime ? formatSpeed(r.avgTime) : '--'}</td>
                            <td>${r.hasTime ? formatTime(r.avgTime) : '--'}</td>
                            <td style="font-weight:600;">${formatEvStr(r.avgEv, ' EV')}</td>
                            <td>${r.count}</td>
                        </tr>`;
                    });

                    let chartBlock = exposureChartImg ? `<div style="text-align:center; margin: 10px 0 14px 0;"><img src="${exposureChartImg}" style="max-width:100%; max-height:260px; border:1px solid #e2e8f0; border-radius:4px;"></div>` : '';

                    let shotLogBlock = '';
                    if (opts.incShots) {
                        let shotRows = '';
                        const sortedShots = [...exposureRecords].reverse();
                        sortedShots.forEach((m, idx) => {
                            const measTime = isValidTime(m.time) ? formatTime(m.time) : '--';
                            const measSpeed = isValidTime(m.time) ? formatSpeed(m.time) : escapeHtml(m.speed || '--');
                            shotRows += `<tr>
                                <td>${idx + 1}</td>
                                <td>EV ${parseInt(m.ev_setting || 0)}</td>
                                <td>${escapeHtml(m.nominal || '--')}</td>
                                <td>${measSpeed}</td>
                                <td>${measTime}</td>
                                <td>${formatEvStr(m.ev_error, ' EV')}</td>
                            </tr>`;
                        });
                        shotLogBlock = `<div style="margin-top:14px;">
                            <div class="sub-heading">Individual Exposure Tests (${exposureRecords.length})</div>
                            <table class="data-table shot-log-table">
                                <thead><tr><th>#</th><th>EV Level</th><th>Nominal</th><th>Measured Speed</th><th>Measured Time</th><th>Error</th></tr></thead>
                                <tbody>${shotRows}</tbody>
                            </table>
                        </div>`;
                    }

                    sectionsHtml += `<div class="report-section">
                        <div class="section-lead">
                            <h2>Exposure Accuracy</h2>
                            ${chartBlock}
                            <div class="sub-block">
                                <div class="sub-heading">Summary Statistics</div>
                                <table class="data-table summary-table">
                                    <thead><tr><th>EV Level</th><th>Nominal Speed</th><th>Avg Measured Speed</th><th>Avg Time</th><th>Error</th><th>Tests</th></tr></thead>
                                    <tbody>${summaryRows}</tbody>
                                </table>
                            </div>
                        </div>
                        ${shotLogBlock}
                    </div>`;
                }
            }

            const reportHtml = `<!DOCTYPE html>
<html>
<head>
    <meta charset="utf-8">
    <title>${pdfFileName}</title>
    <style>
        @page { size: A4; margin: 15mm 15mm; }
        * { box-sizing: border-box; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
            background: #ffffff;
            color: #0f172a;
            margin: 0;
            padding: 20px 25px;
            font-size: 12px;
            line-height: 1.5;
        }
        .no-print {
            background: #f1f5f9;
            padding: 10px 16px;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            margin-bottom: 20px;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }
        .btn-print {
            background: #0f172a;
            color: #ffffff;
            border: none;
            padding: 8px 18px;
            border-radius: 5px;
            font-weight: 700;
            font-size: 12px;
            cursor: pointer;
        }
        .btn-print:hover { background: #1e293b; }
        .sub-heading {
            font-size: 11px;
            font-weight: 700;
            text-transform: uppercase;
            color: #475569;
            margin-bottom: 4px;
            page-break-after: avoid;
            break-after: avoid;
        }
        @media print {
            .no-print { display: none !important; }
            body { padding: 0; }
            .report-section { page-break-inside: auto; }
            .report-section + .report-section { page-break-before: always; break-before: page; }
            .section-lead, .sub-block, .summary-table { page-break-inside: avoid; break-inside: avoid; }
            .shot-log-table { page-break-inside: auto; }
            .shot-log-table thead { display: table-header-group; }
            .shot-log-table tr { page-break-inside: avoid; break-inside: avoid; }
            h2, .sub-heading { page-break-after: avoid; break-after: avoid; }
        }
        header {
            border-bottom: 2px solid #0f172a;
            padding-bottom: 10px;
            margin-bottom: 16px;
        }
        h1 {
            font-size: 20px;
            font-weight: 800;
            color: #0f172a;
            margin: 0 0 4px 0;
            letter-spacing: -0.01em;
            text-transform: uppercase;
        }
        .tester-info {
            font-size: 11px;
            color: #475569;
            margin-bottom: 12px;
        }
        .meta-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 8px 24px;
            background: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
            padding: 10px 14px;
            margin-top: 8px;
        }
        .meta-item { display: flex; align-items: baseline; gap: 10px; font-size: 11.5px; }
        .meta-label { color: #64748b; font-weight: 600; text-transform: uppercase; font-size: 10px; min-width: 120px; flex-shrink: 0; }
        .meta-value { font-weight: 700; color: #0f172a; text-align: left; }
        h2 {
            font-size: 13px;
            text-transform: uppercase;
            letter-spacing: 0.05em;
            color: #0f172a;
            border-bottom: 1.5px solid #0f172a;
            padding-bottom: 4px;
            margin: 22px 0 10px 0;
        }
        .data-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 11px;
            margin-bottom: 12px;
        }
        .data-table th {
            background: #f1f5f9;
            color: #334155;
            font-weight: 700;
            text-transform: uppercase;
            font-size: 10px;
            border: 1px solid #cbd5e1;
            padding: 5px 8px;
            text-align: left;
        }
        .data-table td {
            border: 1px solid #e2e8f0;
            padding: 5px 8px;
            text-align: left;
        }
        .data-table tr:nth-child(even) td { background: #fafafa; }
        footer {
            border-top: 1px solid #cbd5e1;
            padding-top: 8px;
            margin-top: 24px;
            display: flex;
            justify-content: space-between;
            font-size: 10px;
            color: #64748b;
        }
    </style>
</head>
<body>
    <div class="no-print">
        <span style="font-weight:600; font-size:12px;">Ready to print or save as PDF (A4 / Light Theme)</span>
        <button class="btn-print" onclick="window.print()">Print / Save as PDF</button>
    </div>

    <header>
        <h1>Camera Test Results</h1>
        <div class="tester-info">Test Report &bull; https://github.com/srozum/film_camera_tester</div>
        <div class="meta-grid">
            <div class="meta-item"><span class="meta-label">Camera ID / Serial:</span><span class="meta-value">${escapeHtml(opts.camId)}</span></div>
            <div class="meta-item"><span class="meta-label">Test Date & Time:</span><span class="meta-value">${dateStr} ${timeStr}</span></div>
            <div class="meta-item"><span class="meta-label">Service Phase:</span><span class="meta-value">${escapeHtml(opts.phase)}</span></div>
            <div class="meta-item"><span class="meta-label">Tester Platform:</span><span class="meta-value">${escapeHtml(TESTER_FIRMWARE_VERSION)}</span></div>
            <div class="meta-item"><span class="meta-label">Speeds Scale:</span><span class="meta-value">${escapeHtml(speedsScale)}</span></div>
            ${opts.incExposure ? `<div class="meta-item"><span class="meta-label">K-Factor:</span><span class="meta-value">${escapeHtml(kFactorLabel)}</span></div>` : ''}
            <div class="meta-item" style="grid-column: 1 / -1; border-top: 1px solid #e2e8f0; padding-top: 6px; margin-top: 2px;"><span class="meta-label">Comments:</span><span class="meta-value" style="font-weight: 500; text-align: left; white-space: pre-wrap;">${escapeHtml(opts.comments || 'n/a')}</span></div>
        </div>
    </header>

    ${sectionsHtml}

    <footer>
        <span>Generated by Film Camera Tester &bull; ${escapeHtml(TESTER_FIRMWARE_VERSION)} &bull; ${dateStr} ${timeStr}</span>
        <span>https://github.com/srozum/film_camera_tester</span>
    </footer>
</body>
</html>`;

            const printWin = window.open('', '_blank');
            if (printWin) {
                printWin.document.open();
                printWin.document.write(reportHtml);
                printWin.document.close();
                const triggerPrint = () => {
                    try {
                        printWin.focus();
                        printWin.print();
                    } catch (e) {}
                };
                const imgs = Array.from(printWin.document.images || []);
                if (imgs.length === 0 || imgs.every(img => img.complete)) {
                    setTimeout(triggerPrint, 200);
                } else {
                    let done = false;
                    const onReady = () => {
                        if (!done && imgs.every(img => img.complete)) {
                            done = true;
                            setTimeout(triggerPrint, 100);
                        }
                    };
                    imgs.forEach(img => { img.onload = onReady; img.onerror = onReady; });
                    setTimeout(() => { if (!done) { done = true; triggerPrint(); } }, 1200);
                }
            } else {
                alert('Pop-up blocked. Please allow pop-ups for this site to view/print the test results.');
            }
        }

        const savedCamId = localStorage.getItem('fct_camera_id') || '';
        const camIdInput = document.getElementById('camera-id'); if (camIdInput) camIdInput.value = savedCamId;
        connectWS();
    </script>
</body>
</html>
)rawliteral";

