# Time-to-Full Prediction Formula & ThingSpeak MATLAB Analysis

Predicting **when** a waste bin will reach 100% capacity allows municipal teams to schedule pickups proactively and bundle nearby bins into optimized collection routes.

---

## 1. Mathematical Formula

Given two fill-level measurements $L_{\text{prev}}$ (at time $t_{\text{prev}}$) and $L_{\text{curr}}$ (at time $t_{\text{curr}}$):

### Step A — Fill Rate (% per hour)

$$\text{Fill Rate} = \frac{\text{Current Level} - \text{Previous Level}}{\Delta t_{\text{hours}}}$$

Where:
$$\Delta t_{\text{hours}} = \frac{t_{\text{curr}} - t_{\text{prev}}}{3600 \text{ seconds}}$$

### Step B — Estimated Time to Full (hours)

$$\text{Time to Full (hours)} = \frac{100 - \text{Current Level}}{\text{Fill Rate}}$$

### Worked Example

- Previous Level: `44.0%` at `09:00`
- Current Level: `58.0%` at `10:00` ($\Delta t = 1.0\text{ hour}$)
- **Fill Rate:** `(58.0 - 44.0) / 1.0 = 14.0 %/hour`
- **Remaining Capacity:** `100 - 58.0 = 42.0%`
- **Estimated Time to Full:** `42.0 / 14.0 = 3.0 hours` (Expected full at `13:00`)

### Edge Cases Handled

| Condition | Interpretation |
| :--- | :--- |
| `Current Level >= 100%` (or `> 80%` alert) | **Bin Full** — Immediate pickup required (`0.0 hours`) |
| `Fill Rate <= 0` | **Stable or Recently Emptied** — No overflow projected |
| Very small $\Delta t$ | Uses a rolling window (e.g., last 10–20 samples) to smooth out sensor jitter |

---

## 2. ThingSpeak MATLAB Analysis Code Snippet

In ThingSpeak, go to **Apps → MATLAB Analysis → New → Custom (no starter code)** and paste the script below to compute the fill rate and estimated **Time-to-Full** from **Field 1** (`Fill Level %`) history:

```matlab
% Smart Waste Management — Time-to-Full Estimation (ThingSpeak MATLAB Analysis)
% Reads Field 1 (Fill Level %) from the last 20 entries and estimates hours until 100% full.

readChannelID = 1234567;        % Replace with your ThingSpeak Channel ID
readAPIKey    = 'YOUR_READ_KEY'; % Leave '' if channel is public
writeAPIKey   = 'YOUR_WRITE_KEY';
fieldID       = 1;              % Field 1 = Bin Fill Level (%)

% 1. Fetch the last 20 fill-level readings with timestamps
[levels, timestamps] = thingSpeakRead(readChannelID, ...
    'Fields', fieldID, ...
    'NumPoints', 20, ...
    'ReadKey', readAPIKey);

% Remove any NaN entries
validIdx   = ~isnan(levels);
levels     = levels(validIdx);
timestamps = timestamps(validIdx);

if numel(levels) < 2
    disp('Not enough data points to estimate fill rate yet.');
    return;
end

% 2. Calculate elapsed time in hours and fill rate (%/hour)
currentLevel = levels(end);
prevLevel    = levels(1);
deltaHours   = hours(timestamps(end) - timestamps(1));

if deltaHours <= 0
    disp('Time difference is zero; waiting for newer telemetry.');
    return;
end

% Linear regression slope (more robust than 2-point diff) or direct rate:
% Direct rate: fillRate = (currentLevel - prevLevel) / deltaHours;
elapsedHrsVec = hours(timestamps - timestamps(1));
polyCoeff     = polyfit(elapsedHrsVec, levels, 1);
fillRate      = polyCoeff(1); % % per hour

fprintf('Current Fill Level: %.1f%%\n', currentLevel);
fprintf('Estimated Fill Rate: %.2f %%/hour\n', fillRate);

% 3. Estimate Time to Full (hours)
if currentLevel >= 100
    timeToFullHours = 0;
    disp('STATUS: Bin is already FULL (100%). Dispatch immediately!');
elseif fillRate > 0.1
    timeToFullHours = (100 - currentLevel) / fillRate;
    fprintf('Estimated Time to Full: ~ %.1f hours\n', timeToFullHours);
else
    timeToFullHours = NaN;
    disp('STATUS: Bin level is stable or decreasing (recently emptied).');
end

% 4. (Optional) Write Estimated Time-to-Full to Field 5 for dashboard trending
if ~isnan(timeToFullHours)
    thingSpeakWrite(readChannelID, timeToFullHours, ...
        'Fields', 5, ...
        'WriteKey', writeAPIKey);
end
```

### Scheduling Automatic Runs

Use **ThingSpeak TimeControl** (`Apps → TimeControl`) to execute this MATLAB Analysis script automatically every **15 or 30 minutes**, and pair it with **ThingSpeak React** to send an email/webhook alert whenever `Field 5 (Time to Full) < 2 hours`.
