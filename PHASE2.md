# SafeStep — Phase 2: Pedestrian request and obstacle detection

## Scope
This module extends the supplied Member 1 sketch, preserving pins D8–D12 and 5 s minimum green, 2 s yellow and 8 s walk. It adds a debounced pedestrian request, ultrasonic clearance check, and serial messages. Buzzer, OLED, light sensing and 3D model remain other phases.

## Wiring (Arduino Uno)
| Component | Terminal | Connection |
|---|---|---|
| Button | Contact 1 | D2 |
| Button | Contact that closes to 1 when pressed | GND |
| HC-SR04 | VCC | 5V |
| HC-SR04 | TRIG | D3 |
| HC-SR04 | ECHO | D4 |
| HC-SR04 | GND | GND |
| Car red | Anode via 220 ohm | D8 |
| Car yellow | Anode via 220 ohm | D9 |
| Car green | Anode via 220 ohm | D10 |
| Pedestrian red | Anode via 220 ohm | D11 |
| Pedestrian green | Anode via 220 ohm | D12 |
| All LEDs | Cathode | Common GND |

The button uses INPUT_PULLUP: released HIGH, pressed LOW. No external button resistor is needed. Four-leg switches have two internally connected pairs; use contacts from different electrical pairs.

## Logic
Let B be a pending request, R be the controller in CARS_RED, and O be an obstacle or invalid sensor reading. Start permission P = B AND R AND NOT O. This is a transition condition, not a continuous green-output equation. In the program, `checkRoad()` accepts only fresh valid readings greater than 20 cm and at most 400 cm. A missing echo is blocked; the prototype needs a detectable background target in the clear scenario. The threshold is an educational model choice, not a real-road clearance criterion.

| B | R | O | P |
|---|---|---|---|
|0|0|0|0|
|0|0|1|0|
|0|1|0|0|
|0|1|1|0|
|1|0|0|0|
|1|0|1|0|
|1|1|0|1|
|1|1|1|0|

`updateButton()` confirms 30 ms of stable input and calls `requestCrossing()` once per press. `checkRoad()` issues a 10 us TRIG pulse, measures ECHO with `pulseIn`, and estimates distance as echo duration / 58 (cm). Pings are at least 60 ms apart. The 25 ms timeout bounds blocking; the state machine uses `millis()`, not long delays. The request remains latched while blocked. Once walking starts, the original 8 s cycle is completed; new presses during the walk are ignored. No automatic walk request is injected.

## BenchTwin execution (pending)
1. Open https://benchtwin.com/ and preferably open Member 1's original bench or the site's Traffic Light starter. Do not change a shared bench without team approval.
2. Keep or create the 5 LED circuits with the exact pin map above. Add the button and HC-SR04. Connect common ground and sensor 5V.
3. In Code, replace the sketch with `traffic_light/traffic_light.ino` (single file, no external libraries). Run and open Serial Monitor at 9600.
4. Set sensor distance to 10 cm. Press button briefly. Cars turn yellow after the minimum 5 s green, then red after 2 s. Both red LEDs remain on; Serial reports CROSSING BLOCKED.
5. Move sensor distance to 50 cm. Pedestrian green begins with car red. After 8 s the original idle state returns. Test no press, exactly 20 cm, 21 cm and invalid echo if the simulator exposes it.
6. Save/export the actual .btw file and capture actual screenshots. Never label the local behavior demo as BenchTwin.

## Verification
`tests/RESULTS.txt` records 14 passing host C++ checks against the actual sketch with mocked Arduino GPIO, clock and serial functions. Reproduce using `g++ -std=c++11 -Wall -Wextra -Werror tests/host_test.cpp -o test && ./test` from the project root. No target-board compilation, physical hardware, BenchTwin simulation or GitHub upload was performed in this environment. The optional Wokwi diagram is prepared but not run. `demo.html` is a separate browser logic demonstration, not Arduino firmware emulation.

## GitHub integration
Keep `main` unchanged. Create `phase-2` from the team's latest main. In that branch, update the existing `Traffic_Light.ino.c++` with the contents of the new sketch (or agree with the team on moving it into the Arduino-standard `traffic_light/traffic_light.ino` path; avoid keeping two active copies). Add PHASE2.md, wiring.svg and the tests as desired. Commit and open a pull request; do not merge yourself. Confirm that the other phases are not editing these same pins or functions. The actual repository was unavailable to the assistant, so compare with the current main before replacing anything.

## Limits
A single ultrasonic sensor cannot establish actual road safety or detect all pedestrians/vehicles. No claim of real-world approval or physical validation is made. This is a classroom prototype only.
