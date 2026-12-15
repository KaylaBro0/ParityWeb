# Parity Web

Explore a deterministic single-tape Turing machine in your browser. The machine accepts binary strings with an even number of ones, including zero. The C++17 backend computes each transition from the table below and renders the tape, state diagram and active rule in HTML and SVG.

## Build and run on macOS

1. Open Terminal and check for Apple's Command Line Tools with `xcode-select -p`. If missing, run `xcode-select --install` and complete the installer.
2. Clone the repository with an authorized GitHub account, then enter its directory. If you downloaded a ZIP instead, extract it and open Terminal in the folder containing `run.sh`.

```sh
git clone https://github.com/KaylaBro0/ParityWeb.git
cd ParityWeb
```

3. Build and launch with one command.

```sh
sh run.sh
```

The script builds a temporary executable with Apple Clang, starts a server on 127.0.0.1 and opens your default browser. Keep Terminal running. If the browser does not open, visit the printed URL. Press Control-C to stop. No third-party libraries are needed.

To build and run manually from the project directory, keep `style.css` in that directory and use

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror main.cpp -o parity
./parity
```

## Formal definition

$$
M=(Q,\Sigma,\Gamma,\delta,q_0,q_{accept},q_{reject})
$$

| Component | Definition |
|---|---|
| $Q$ | Four states $\{q_{even},q_{odd},q_{accept},q_{reject}\}$, displayed as `qEven`, `qOdd`, `Accept`, `Reject` |
| $\Sigma$ | Input alphabet $\{0,1\}$ |
| $\Gamma$ | Tape alphabet $\{0,1,\sqcup\}$, with the blank $\sqcup$ displayed as `_` |
| $\delta$ | Deterministic transition function given below |
| $q_0$ | $q_{even}$, with the head on cell 0 |
| $q_{accept}$ | Halts and accepts when the blank is read in $q_{even}$ |
| $q_{reject}$ | Halts and rejects when the blank is read in $q_{odd}$ |

$$
\delta : \{q_{even},q_{odd}\}\times\Gamma \to Q\times\Gamma\times\{R,S\}
$$

Each entry gives **(next state, symbol written, movement)**. R moves right one cell and S stays on the same cell. Neither halting state has outgoing transitions.

| State | Read 0 | Read 1 | Read blank |
|---|---|---|---|
| qEven | (qEven, 0, R) | (qOdd, 1, R) | (Accept, _, S) |
| qOdd | (qOdd, 0, R) | (qEven, 1, R) | (Reject, _, S) |

Before each read, the state records the parity of the ones strictly left of the head. A zero preserves parity and a one flips it. At the first blank, the scanned prefix is the entire input. This recognizes the full-string pattern `0*(10*10*)*`.

## Input constraints

Enter **0–32 binary digits**. Spaces, underscores and other characters are invalid. The simulator appends one blank. Empty input starts on that blank and accepts after one cycle.

## Explore the machine

Enter `101` and choose **Load tape**. The dark teal cell is the head. The state records whether the number of ones to its left is even or odd. Orange highlights the next rule in both the table and the diagram. Read the rule before pressing **Step 1 cycle**.

| Cycle | Head | State | Symbol under head |
|---|---|---|---|
| 0 | 0 | qEven | 1 |
| 1 | 1 | qOdd | 0 |
| 2 | 2 | qOdd | 1 |
| 3 | 3 | qEven | blank |
| 4 | 3 | Accept | blank |

**Back** revisits the preceding configuration. **Reset** returns to cycle zero. **Run to end** displays the final result immediately. At halt the highlighted rule is the last one applied. Try the default example `10110` for Reject or clear the field and load the empty string for Accept.

## Limitations

- Fixed language and deterministic table. Exactly one rule per nonhalting state and symbol. No branching or custom patterns.
- Input is 0–32 binary digits. The tape has at most 33 cells including the automatic blank. The head starts at index 0 in qEven and never moves left.
- An input of length n halts after n + 1 transitions. The engine enforces a 33-transition ceiling. Neither halt state has outgoing rules.
- Single-user loopback server. Each request computes the trace and displays the requested cycle. Input and cycle appear in the URL and may remain in browser history.

## Tests

Run `sh run.sh --test` to check every binary string through length 10, two 32-digit cases, invalid inputs and rendered halt results. The tests exit without launching a browser.

The tests also check that every state and symbol pair has exactly one rule while running and none after halting. For all 2,049 valid test inputs, C++ std::regex_match independently checks the table-driven result against the displayed pattern.

The rendered-page tests check all 46 configurations across the empty string, 101, 100 and 32 ones. They verify tape cells, head position, current state, highlighted rule, cycle counter, step and completion links, and disabled controls at halt. Invalid requests are checked for an error message.
