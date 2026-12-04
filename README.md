# aCalc

A simple command-line calculator for Termux, written in C.

## Installation

Update Termux packages and install Git:

```bash
pkg update && pkg upgrade -y
pkg install git
```

Clone the repository and run the installer:

```bash
git clone https://github.com/user01234-sl/Advance-Calculator.git aCalc
cd aCalc
bash install-aCalc.sh
```

The installer compiles `acalc.c` and installs the `acalc` command into Termux's `$PREFIX/bin` directory. You can then run it from any directory.

## Usage

```bash
acalc add 10 5
acalc sub 10 5
acalc mul 10 5
acalc div 10 5
acalc pow 2 8
acalc sqrt 144
acalc round 4.6
acalc ceil 4.1
acalc floor 4.9
acalc help
```

## Calculation history

Successful calculations are appended to `~/calc_history.txt`.

Show the history:

```bash
acalc history
```

Clear the history:

```bash
acalc history clear
```
