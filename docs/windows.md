# Tutorial: rcssserver on Windows with WSL2

This tutorial shows, step by step, how to build and run rcssserver and its monitor, rcssmonitor, on Windows.
It is written for those who have not used WSL or Ubuntu before.
At the end, rcssmonitor shows the soccer field on your Windows desktop, with the server running behind it.

rcssserver does not run directly on Windows: it runs on Linux.
WSL2 (Windows Subsystem for Linux 2) runs Linux inside Windows, and you install Ubuntu, a distribution of Linux, on it.
You build and run rcssserver and rcssmonitor in Ubuntu, in the same way as on a computer with Ubuntu.
The window of rcssmonitor opens on your Windows desktop, like the window of any other application.

These steps were checked on Windows 11 26H2 (build 26300), WSL 3.0.5 and Ubuntu 26.04.1 LTS in December 2026.
They are for rcssserver 20.0.0 or later.
The names of the menus and the buttons are those of Windows in English.

1. [Checking your Windows](#1-checking-your-windows)
2. [Installing WSL and Ubuntu](#2-installing-wsl-and-ubuntu)
3. [Using the terminal of Ubuntu](#3-using-the-terminal-of-ubuntu)
4. [Building and installing rcssserver](#4-building-and-installing-rcssserver)
5. [Building and installing rcssmonitor](#5-building-and-installing-rcssmonitor)
6. [Running the server and the monitor](#6-running-the-server-and-the-monitor)
7. [Connecting from programs on Windows](#7-connecting-from-programs-on-windows)
8. [Updating to a new version](#8-updating-to-a-new-version)
9. [Troubleshooting](#9-troubleshooting)

## 1. Checking your Windows

You need Windows 11, or Windows 10 version 2004 (build 19041) or later.
To show the windows of Linux programs, such as rcssmonitor, you need Windows 11, or Windows 10 build 19044 or later.

To see your version, press the Windows key and R together, type `winver`, and press Enter.
A small window shows the version and the build ("OS Build").

WSL2 needs the virtualization of the CPU.
To see whether it is on, open the Task Manager (press Ctrl, Shift and Esc together), select "Performance" and then "CPU", and find "Virtualization" under the graph.
If it says "Disabled", turn it on in the settings of the BIOS or UEFI of your computer, where it is often called Intel VT-x, AMD-V or SVM.
How to open these settings depends on the computer: see its manual.

The window of rcssmonitor also needs a driver of your GPU that supports WSL.
The latest driver from the maker of your GPU (Intel, AMD or NVIDIA) usually does ([Run Linux GUI apps on WSL](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps)).

## 2. Installing WSL and Ubuntu

1. Open the Start menu, and type `PowerShell`.
   Right-click "Windows PowerShell" in the results, and select "Run as administrator".
   Select "Yes" when Windows asks whether to allow it to make changes.
2. In the window that opens, type the following command, and press Enter:

   ```
   wsl --install
   ```

   This downloads and installs WSL and Ubuntu.
   It takes some minutes.
3. Restart Windows when you are asked to.
4. After the restart, a window of Ubuntu opens by itself.
   If it does not, open the Start menu, type `Ubuntu`, and open it.
   Ubuntu finishes its installation, and asks you for a user name and a password:
   - The user name is for Ubuntu only. Ubuntu may show your user name of Windows: press Enter to use it, or type another one in lowercase letters, e.g. `taro`.
   - Nothing appears while you type the password, not even `*`, but it is typed. Type it again when you are asked to.
   - Remember the password: Ubuntu asks for it when you install software (see `sudo` in [section 3](#3-using-the-terminal-of-ubuntu)).
5. When a line such as `taro@MYPC:~$` appears, Ubuntu is ready.
   This line is the prompt: Ubuntu waits for a command after it.

To check that Ubuntu runs on WSL 2, type the following command in PowerShell (it need not be run as administrator):

```
wsl -l -v
```

The column VERSION shows 2 for Ubuntu.

`wsl --install` installs the release of Ubuntu that WSL chooses by default, a recent LTS release.
To see which one, type `lsb_release -ds` in Ubuntu.
Other releases can be installed: `wsl --list --online` lists them, and e.g. `wsl --install -d Ubuntu-24.04` installs one.

If WSL is already installed, `wsl --update` updates it, and `wsl --install -d Ubuntu` installs Ubuntu.

## 3. Using the terminal of Ubuntu

**Opening the terminal.**
Open the Start menu, type `Ubuntu`, and open it.
A window opens: the terminal of Ubuntu.
It starts in your home directory of Ubuntu, `/home/<your user name>`, which is also written `~`.

**Opening another terminal.**
Some steps need two terminals at the same time, e.g. one for the server and one for a player.
Open the Start menu, type `Ubuntu`, and open it again, while the first terminal stays open: another terminal opens.
Both terminals are in the same Ubuntu, and see the same files.

**Typing commands.**
Type a command after the prompt, and press Enter.
In this tutorial, the boxes like the one below have the commands to type, one command on each line.
You can copy them from this page, and paste them into the terminal by pressing Ctrl and V together.

```
pwd
```

`pwd` shows where you are, e.g. `/home/taro`.

**`sudo`.**
A command that begins with `sudo` runs as the administrator of Ubuntu, e.g. to install software.
It asks for your password of Ubuntu, which is not shown while you type it.
After you type it once, it is not asked again for some minutes.

**Stopping a program.**
Press Ctrl and C together in the terminal where the program runs.

**Moving between directories.**
`cd <directory>` goes into a directory, `cd ..` goes up, and `cd` alone goes back to your home directory.
`ls` lists the files in the current directory.

**Seeing the files of Ubuntu from Windows.**
`explorer.exe .` (with the dot) opens the current directory of Ubuntu in the File Explorer of Windows.
The File Explorer also shows Ubuntu under "Linux", at the bottom of its left pane.

**Where to keep your files.**
Keep the files that you use in Ubuntu, e.g. the source code of rcssserver, in your home directory of Ubuntu.
The folders of Windows are seen in Ubuntu under `/mnt/c/`, but the tools of Linux work much more slowly on them ([Working across file systems](https://learn.microsoft.com/en-us/windows/wsl/filesystems)).

**Closing the terminal.**
Type `exit`, or close the window.

Before installing anything, update the software of Ubuntu:

```
sudo apt update
sudo apt upgrade
```

When `sudo apt upgrade` asks "Do you want to continue? [Y/n]", press Enter, which means yes.
`sudo apt install` below asks the same question.

## 4. Building and installing rcssserver

1. Install the tools and the libraries that rcssserver needs, and git, which downloads the source code:

   ```
   sudo apt install build-essential cmake bison flex libfl-dev libboost-dev zlib1g-dev
   sudo apt install git
   ```

2. Download the source code of rcssserver into your home directory.
   This makes the directory `rcssserver` there:

   ```
   cd
   git clone https://github.com/rcsoccersim/rcssserver.git
   cd rcssserver
   ```

3. Build rcssserver, and run its tests.
   This takes some minutes:

   ```
   ./cmake-helper.sh test
   ```

   At the end, `100% tests passed` is shown.
   `cmake-helper.sh` prints each command of CMake that it runs.

4. Install rcssserver:

   ```
   ./cmake-helper.sh install
   ```

   This installs `rcssserver`, the sample client `rcssclient`, and the script `rcsoccersim` into `~/.local/bin`, the directory `.local/bin` in your home directory.
   It needs no `sudo`.

5. Close the terminal, and open Ubuntu again.
   Then the installed programs can be started by their names.
   To check it, type `which rcssserver`: it shows e.g. `/home/taro/.local/bin/rcssserver`.

[docs/build.md](build.md) has the details, e.g. the options of CMake, and building with autotools.

## 5. Building and installing rcssmonitor

rcssmonitor shows the field and the players, and plays the game logs back.
It has its own repository: build and install it in Ubuntu as [its README](https://github.com/rcsoccersim/rcssmonitor) tells.
The steps are like those of rcssserver in [section 4](#4-building-and-installing-rcssserver):

- Install the packages that the README lists by `sudo apt install`. Some of them depend on the release of Ubuntu: `lsb_release -rs` shows yours, e.g. `24.04`.
- Download the source code into your home directory of Ubuntu by `git clone`, not into a folder of Windows.
- Install rcssmonitor, so that `rcsoccersim` ([section 6](#6-running-the-server-and-the-monitor)) finds it. To check it, type `which rcssmonitor`.

## 6. Running the server and the monitor

1. In the terminal of Ubuntu, type:

   ```
   cd
   rcsoccersim
   ```

   `rcsoccersim` starts the server, and then the monitor.
   The window of rcssmonitor opens on your Windows desktop, connects to the server, and shows the field.
   If its text is too small, see [section 9](#9-troubleshooting).

2. The server waits for the players.
   To try a player by hand, leave `rcsoccersim` running, and open another terminal of Ubuntu ([section 3](#3-using-the-terminal-of-ubuntu)).
   In the new terminal, type:

   ```
   rcssclient
   ```

   Then type `(init MyTeam)`, and press Enter.
   A player of the team MyTeam appears in the monitor.
   Type `(move -10 0)`, and press Enter: the player moves to the point.
   Press Ctrl and C together to stop `rcssclient`.
   A game is played by two teams of programs, which connect to the server in the same way.

3. To stop the server and the monitor, close the window of rcssmonitor, or press Ctrl and C together in the terminal of `rcsoccersim`.

The files of the server:

- The configuration files are in the directory `.rcssserver` in your home directory of Ubuntu (`~/.rcssserver/server.conf`, `~/.rcssserver/player.conf` and `~/.rcssserver/CSVSaver.conf`). The server makes them with the default values at its first start. You can edit them, or give a parameter on the command line, e.g. `rcssserver server::synch_mode=true`.
- The game log (`.rcg`) and the text log (`.rcl`) of each game are written in the directory where the server started, in the steps above your home directory. `explorer.exe .` shows them in the File Explorer. `rcssmonitor <file>.rcg` plays a game log back.

To start the server and the monitor separately, e.g. to give parameters to the server, type `rcssserver` in one terminal, and `rcssmonitor` in another.
[README.md](../README.md#arrow_forward-using-the-server) tells more about the server.

**rcssmonitor-web.**
[rcssmonitor-web](https://github.com/hidehisaakiyama/rcssmonitor-web) is a monitor that runs in a web browser, developed separately from rcssserver and rcssmonitor.
In a browser on Windows, it may draw the games more smoothly than rcssmonitor does through WSL.
It cannot be started together with the server by one command, as `rcsoccersim` does, however: start the server in Ubuntu with its WebSocket port, e.g. `rcssserver server::ws_port=6080`, and connect rcssmonitor-web to `localhost`, port 6080, as its README tells.

## 7. Connecting from programs on Windows

A program that runs on Windows, e.g. a team or a monitor built for Windows, can connect to the server in Ubuntu by TCP or WebSocket.
Start the server with their ports, e.g. `rcssserver server::tcp_port=6000 server::ws_port=6080` ([Connecting via TCP or WebSocket](../README.md#connecting-via-tcp-or-websocket)), and connect to `127.0.0.1`, port 6000 (TCP) or port 6080 (WebSocket).
WSL makes the ports of TCP in Ubuntu reachable from Windows ([Accessing network applications with WSL](https://learn.microsoft.com/en-us/windows/wsl/networking)).

By UDP, a program on Windows cannot connect to the server with the default settings of WSL.
The mirrored mode of the network of WSL, which needs Windows 11 22H2 or later, lets UDP through ([Mirrored mode networking](https://learn.microsoft.com/en-us/windows/wsl/networking#mirrored-mode-networking)):

1. In PowerShell, type the following command, write the two lines below in the file that opens, and save it:

   ```
   notepad $env:USERPROFILE\.wslconfig
   ```

   ```
   [wsl2]
   networkingMode=mirrored
   ```

2. Type `wsl --shutdown`, and open Ubuntu again.

Then a program on Windows connects to the server by UDP at `127.0.0.1`, port 6000.
Use `127.0.0.1`, not `localhost`, which may be the address of IPv6 `::1` on Windows: the server receives UDP on IPv4 only.

In the mirrored mode, rcssmonitor in Ubuntu does not receive the messages of the server by UDP, and `rcsoccersim` does not show the game.
Start the server and rcssmonitor separately, and connect rcssmonitor by TCP: type `rcssserver server::tcp_port=6000` in one terminal, and `rcssmonitor --connect --server-transport tcp --server-port 6000` in another.

To go back to the default mode, remove the two lines from `.wslconfig`, and type `wsl --shutdown`.

## 8. Updating to a new version

To update rcssserver to the latest source code:

```
cd ~/rcssserver
git pull
./cmake-helper.sh test
./cmake-helper.sh install
```

rcssmonitor is updated in the same way, in `~/rcssmonitor`.

If the new server stops at its start with "Version mismatched in the configuration file", your configuration files were written by an older version.
Remove them, and the server makes them again with the default values:

```
rm ~/.rcssserver/*.conf
```

## 9. Troubleshooting

- **`wsl --install` fails because of the virtualization.** Turn the virtualization on ([section 1](#1-checking-your-windows)), and run `wsl --install` again.
- **The window of rcssmonitor does not open.** In PowerShell, update WSL by `wsl --update`, and stop it by `wsl --shutdown`. Update the driver of your GPU. Then open Ubuntu again.
- **`rcssserver: command not found`.** Close the terminal and open Ubuntu again after installing ([section 4](#4-building-and-installing-rcssserver)), or start the server by its path: `~/.local/bin/rcssserver`.
- **Building is very slow.** The source code may be in a folder of Windows (`/mnt/c/...`). Download it into your home directory of Ubuntu ([section 3](#3-using-the-terminal-of-ubuntu)).
- **The server stops with "Version mismatched in the configuration file".** See [section 8](#8-updating-to-a-new-version).
- **The text of rcssmonitor is too small.** On a display of high resolution, give a scale factor to Qt, the library of its window, e.g. `QT_SCALE_FACTOR=2 rcsoccersim` or `QT_SCALE_FACTOR=2 rcssmonitor`. The right value depends on your display: try e.g. 1.5 or 2.
- **rcssmonitor is slow, e.g. in the 3D view or in full screen.** It may be drawn by the CPU, not by the GPU. Install `mesa-utils` by `sudo apt install mesa-utils`, and type `glxinfo -B | grep -i renderer`: it shows `llvmpipe` in that case. Then start the monitor with `GALLIUM_DRIVER=d3d12`, e.g. `GALLIUM_DRIVER=d3d12 rcsoccersim`, which lets it draw by the GPU through Direct3D 12; `GALLIUM_DRIVER=d3d12 glxinfo -B | grep -i renderer` shows e.g. `D3D12 (AMD Radeon TM Graphics)`.

To set `QT_SCALE_FACTOR` or `GALLIUM_DRIVER` in every terminal, add it to `~/.bashrc`, e.g. `echo 'export GALLIUM_DRIVER=d3d12' >> ~/.bashrc`, and open Ubuntu again.
