# Qt Terminal with SSH Connection Manager

A modern Qt-based terminal emulator with built-in SSH connection management, featuring a split-pane interface with connection tree, detailed connection panel, and multi-tab terminal area.

![Qt Terminal Screenshot](screenshot.png)

## Features

### ✅ Implemented Features
- **🖥️ Multi-tab Terminal Interface** - Full qtermwidget integration with tabbed terminals
- **🌳 Split-Pane SSH Connection Manager** - Three-panel layout with connection tree, details panel, and terminals
- **📋 Connection Details Panel** - Live connection information with quick-connect buttons
- **📁 Visual Connection Organization** - Folder structure with distinctive emoji icons
- **🔑 Password Authentication** - Secure password storage with show/hide toggle (optional)
- **🔐 SSH Key Authentication** - Per-connection private key file (`ssh -i`) and SSH agent support
- **🔀 SSH Tunnels** - Per-connection port forwards (`-L`, `-R`) and SOCKS proxies (`-D`) that start with the SSH tab, with "Open in browser" for web pages
- **🖥️ BMC discovery** - The SSH scan can find BMCs (Redfish on port 443) through a head node and turn them into that node's tunnels
- **🏷 BMC names** - BMCs with a saved login report their own hostname and their server's, checked against DNS, so the scan never shows a guessed name
- **🛠 BMC actions** - Power status, on, off, cycle, reset and the serial console (SOL) for a BMC, run on the head node over Redfish (ipmitool as a fallback), with a confirmation before anything disruptive
- **🔌 One-Click SSH Connections** - Automatic SSH with password authentication using sshpass
- **🙈 Hidden Saved Passwords** - Saved passwords go to `sshpass -e` through the environment, never shown on screen, in shell history or in `ps`
- **📂 File Browser** - WinSCP-style SFTP browser docked beside the terminal: browse the server, drag files and folders down or up, edit remote files in your own editor, watch transfer progress
- **📡 SSH Host Scan** - Find hosts with SSH open in an IP range, with their MAC addresses, from this computer or through a saved connection, and import them as connections
- **📤 File Upload** - SCP upload from the SSH tab menu
- **🏠 Local Terminal Start Folder** - Local terminals open in your home folder, or a folder you pick with File → Start Folder...
- **💾 Persistent JSON Storage** - Automatic save/load of connections and settings
- **🔍 Connection Testing** - Ping a host from the connection dialog with **Test Connection**
- **⌨️ Rich Keyboard Shortcuts** - Standard terminal shortcuts plus connection management
- **🔤 Font Management** - Customizable fonts with zoom controls (Ctrl++ / Ctrl+-)
- **🎨 Multiple Color Schemes** - Various terminal color themes
- **📊 Comprehensive Status Bar** - Font info, tab count, connection count, and activity status
- **🚀 Auto Host Key Management** - Automatic SSH host key acceptance for new connections
- **💡 Smart Connection Validation** - Input validation and error handling with helpful feedback

### 🚧 Planned Features
- **📈 Connection History** - Track and quick-access recent connections
- **🔍 Quick Connect Search** - Fast connection search and filtering
- **🎯 Import/Export** - Share connection configurations (JSON, CSV, other formats)
- **🔒 Password Encryption** - Secure encrypted password storage options

## Interface Layout

The application features a modern three-panel layout:

### Left Panel (Split Vertically)
- **Top: Connection Tree** - Hierarchical view of SSH connections organized by folders
- **Bottom: Connection Details** - Live details of selected connection with action buttons

### Right Panel
- **Multi-Tab Terminal Area** - Terminal tabs with close buttons and context menus

### Navigation Features
- **Resizable Splitters** - Drag to resize panels with visual grip handles
- **Collapsible Panels** - Minimize panels as needed (panels maintain minimum widths)
- **Context Menus** - Right-click anywhere for relevant actions

## Connection Management

### Connection Organization
Connections are organized into folders with distinctive icons:

- **🏢 Production** - Live servers and production environments
- **🔧 Development** - Development and staging servers  
- **👤 Personal** - Personal VPS and cloud instances
- **🧪 Testing** - Test servers and QA environments
- **🚀 Staging** - Pre-production staging environments
- **📁 Custom** - User-defined folder names

### Connection Types
Connection types are automatically detected and iconized:
- **🖥️ Web Servers** - Web, WWW, HTTP servers
- **🗄️ Databases** - Database, DB, SQL servers  
- **💻 Development** - Dev boxes and development servers
- **🧪 Test Servers** - Testing and QA servers
- **☁️ Cloud/VPS** - Cloud instances and VPS servers

### Connection Details Panel
The bottom-left panel shows comprehensive connection information:
- **Connection Name** - Display name with folder context
- **Host Information** - Hostname/IP address and port
- **Authentication** - Username and password status (shows masked password if saved)
- **SSH Key** - Key file name and whether the SSH agent is used (or "Not used")
- **Quick Actions** - Connect, Edit, and Delete buttons
- **Real-time Updates** - Panel updates automatically when selecting different connections

## Password Authentication

### Password Security Features
- **Optional Storage** - Password field is completely optional
- **Show/Hide Toggle** - Connection dialog includes visibility toggle while typing
- **Status Indicators** - Connection tooltips and details panel show password status
- **Automatic Authentication** - Uses `sshpass` for seamless login when password is available
- **Password Kept Off Screen** - The password is handed to `sshpass -e` through the `SSHPASS` environment variable, so it never appears in the terminal, in shell history, or in the process list (`ps`); the local shell drops it once the SSH session ends

### Security Considerations
- **Local Storage** - Passwords stored in `~/.config/QtTerminalExample/connections.json`
- **Plain Text Warning** - Currently stored unencrypted (encryption planned)
- **File Permissions** - Ensure config directory has appropriate permissions (600/700)
- **Production Recommendation** - SSH keys preferred for production environments

### SSH Host Key Management
- **Automatic Acceptance** - Uses `-o StrictHostKeyChecking=accept-new` for new hosts
- **Known Hosts Integration** - New keys automatically added to `~/.ssh/known_hosts`
- **Security Balance** - Prevents hanging on first connections while maintaining security for changed keys
- **Manual Override** - Pre-populate known_hosts for maximum security if desired

## SSH Key Authentication

Open a connection with **Edit** (or create one with **New Connection**) and switch to the **🔑 SSH Key** tab in the Connection Details:

- **Use SSH key authentication** - Turns the key options on for this connection
- **Private key** - Browse for a private key file (defaults to `~/.ssh`); it is passed to `ssh` and `scp` as `-i`. Leave it empty to use the agent and ssh's default keys (`~/.ssh/id_*`)
- **Use SSH agent** - Lets ssh use keys loaded in `ssh-agent` (`SSH_AUTH_SOCK`). Unchecked, the agent is ignored (`-o IdentityAgent=none`) and only the chosen key file is offered (`-o IdentitiesOnly=yes`)
- **Check Key** - Shows the key's type and fingerprint (`ssh-keygen -l`)

The tab checks the key as you pick it and warns when the file is missing, is a `.pub` public key, or has permissions that OpenSSH would refuse (fix with `chmod 600`). It also shows whether an agent is running.

The key settings apply to terminals, SCP upload and the file browser. A saved password is still used as a fallback if the server does not accept the key (by `sshpass` in terminals, directly by the file browser). Settings are saved with the connection in `connections.json` (`useKeyAuth`, `identityFile`, `useAgent`); connections saved by older versions load with key authentication off.

To set up a key for a server:
```bash
ssh-keygen -t ed25519 -f ~/.ssh/id_ed25519
ssh-copy-id -i ~/.ssh/id_ed25519.pub user@hostname
ssh-add ~/.ssh/id_ed25519   # optional: load it into ssh-agent
```

## SSH Tunnels

A connection can carry port forwards that start with its SSH tab. Right-click the connection and choose **🔀 Tunnels...** (it shows how many are on, such as **Tunnels (2)...**). Changes apply to SSH tabs opened afterwards:

- **➕ Add Forward** adds a row. Pick the type, the listen port and the destination:
  - **Local (-L)** opens a port on this PC that leads to *destination host:port as seen from the server*. The destination can be the server itself (`localhost`) or any host it can reach, such as a BMC on the management network: listen `8443`, destination `10.254.0.5` port `443`, then open https://localhost:8443.
  - **Remote (-R)** opens a port on the server that leads back to a host this PC can reach (`localhost` is this PC), for example a dev server on your machine.
- **🧦 Add SOCKS Proxy** adds a **SOCKS (-D)** row: a proxy on this PC whose traffic leaves from the server. Point a browser at it to open many BMCs or internal pages by their real IPs without a forward for each.
- **Web path** (optional, local forwards only) is the page **Open in browser** goes to, such as `/base-view` for BCM's Base View (listen `18081`, destination `localhost` port `8081`).
- **Name** (optional) labels the tunnel in the tunnels menu, such as a BMC's host name. **🔀 Forward BMCs...** in the SSH Scan tab fills it in.
- **On** turns a row off without deleting it. The hint under the table says what the selected row does, and rows with mistakes (empty host, a port used twice) are flagged when you press OK.

When the SSH tab opens, the enabled tunnels are added to its `ssh` command. A local port that is already taken (by another program, or another tab of the same connection) is left out with a clear message, and the login goes ahead without it. If ssh itself can't open a forward, such as a remote port that's taken on the server, the status bar says so and the details are in the terminal.

While the tab is open, a **🔀 N tunnels** button in the status bar (also **Tunnels** in the tab's right-click menu) lists each tunnel and whether its port is listening, with:

- **Open http://localhost:PORT / https://...** for local forwards, in your normal browser (in Windows under WSL). Common TLS ports such as 443 and 8443 list https first.
- **Copy address** for other clients, such as a database tool.
- **Copy proxy address** and **How to use this SOCKS proxy** for SOCKS tunnels (Firefox, Chrome and curl settings).

Tunnels close when the SSH session in the tab ends. They are saved in `connections.json` as a `tunnels` list per connection; the file browser, SCP and host scans never open them.

## File Browser

The file browser is a WinSCP-style SFTP panel for the SSH tab you're looking at. Open it with **View → File Browser** (`Ctrl+Shift+B`) or right-click a terminal tab → **📂 File Browser...** (on a local tab it shows just the local folder). It docks on the right of the terminal; drag its title bar to move it to the left or bottom, or float it.

- **Remote folder (top)** - The server's files with size, modified time, permissions and owner. Double-click a folder (or press `Enter`) to open it, `Backspace` or the ↑ button to go up, or type a path and press `Enter`. Click a column to sort; folders stay on top.
- **Local folder (middle)** - Where downloads go. Drag files or folders from the remote list and drop them here, or onto a local subfolder. Double-click to move between local folders.
- **Upload** - Drag files or folders from the local list, or from your file manager, onto the remote list (or onto a remote subfolder). Or right-click the remote list → **Upload Files...** / **Upload Folder...**, or right-click local files → **Upload to <remote folder>**. Replacing a file on the server asks first when it's in the folder you're looking at; folders are merged.
- **View** - Select a remote file and press `F3`, or right-click → **View**. It opens a read-only copy in your editor; nothing goes back to the server.
- **Edit** - Select a remote file and press `F4`, or right-click → **Edit**. It opens in your editor, and every time you save there it's uploaded back to the server, like WinSCP. **Edit With...** sets the editor command (used by View too) (such as `gedit`, `kate`, `code` or `xterm -e vim`); left empty, the system's default application for the file type is used. The local copy is kept in a private temporary folder and deleted when the tab closes, so save before closing it.
- **Edit a local file** - Select a file in the local list and press `F4`, or right-click → **Edit** (or **Edit With...**). It opens directly in your editor; there's no copy and nothing is uploaded, so saving writes the local file itself.
- **Hidden files** - Dotfiles such as `.ssh` and `.bashrc` are shown in both lists. Press `Ctrl+Alt+H`, or right-click either list → **Show Hidden Files**, to hide or show them in both at once, like WinSCP. The choice applies to every SSH tab's browser and is remembered.
- **Right-click** a remote file or folder for **Download to <local folder>**, **Download To...** (pick another folder), **Edit** and **Copy Path**. Double-clicking a remote file also downloads it.
- **Transfers (bottom)** - Each download (↓) and upload (↑) with its progress. Right-click to cancel one, or to copy the error of a failed one. Folders transfer with everything inside them. Items that can't be copied (unreadable files, pipes and other special files) are skipped and the rest still comes across; the row then says **N skipped** in amber, and hovering over it or double-clicking it lists each item and why. In a downloaded folder, symlinks are recreated as symlinks with the same target, like `cp -a`; in an uploaded folder, links to folders are skipped.

Each SSH tab gets its own browser, connected with the tab's saved login: SSH key file, ssh-agent and your default keys, then the password. It opens one connection for browsing and one for transfers, so you can keep browsing while a big file moves. These are separate logins, so they show up in `w` on the server next to the terminal's. Closing the panel logs them out (a transfer still running finishes first), and reopening it logs back in to the folder you were in; the local folder, transfer list and files open for editing are kept. Saving a file you're editing while the panel is closed logs in just long enough to upload it. Transfers are written as `name.part` and renamed when complete, so an interrupted one never leaves a cut-off file under the real name. A file replaced on the server keeps its permissions (and its owner, when logged in as root); a symlink stays a symlink, and a writable file in a folder you can't write to (say, in `/etc`) is written in place. A new server's host key is saved to `~/.ssh/known_hosts`, the same as `ssh -o StrictHostKeyChecking=accept-new`; a changed key is refused. Settings in `~/.ssh/config` (such as `Host` aliases, `User`, `Port` and `IdentityFile`) apply to the browser too.

On a local tab (or an SSH tab after `exit`) the browser keeps the local folder list, with a note in place of the remote list, so you can still look through and edit local files. If you then type `ssh` in any tab yourself, the browser follows when the user, host and port match a saved connection (the one the tab came from first): the tab becomes that connection's SSH tab once the login finishes. A host that isn't saved has no login for the browser to use, so the panel says so instead; save it as a connection to browse it. A `Host` alias from `~/.ssh/config` only matches a connection saved with the same alias as its host.

If the server stops answering for 30 seconds, the browser gives up and says which step it was waiting on; when the login works but SFTP never starts, it explains the usual cause (a login script on the server, such as `~/.bashrc`, that waits for input or runs a long command). Closing a tab whose server doesn't answer doesn't freeze the window.

The file browser uses [libssh](https://www.libssh.org/) for SFTP.

## SSH Host Scan

Find the machines in an IP range that accept SSH, like mRemoteNG's Port Scan but for SSH only. Open it with **Connections → Scan for SSH Hosts...**, right-click a folder → **Scan for SSH Hosts into <folder>...**, or right-click a connection → **Scan for SSH Hosts from Here...**. It opens as a **🔍 SSH Scan** tab beside the terminal tabs, so the results stay put while you work in a terminal, and a scan keeps running when you switch tabs. Close the tab to stop a scan.

- **IP range** - Start and end IPv4 address, up to 4096 addresses (a /20). Scanning from this computer, it starts out as the subnet of your real network connection: wired Ethernet is preferred over Wi-Fi, and adapters with no link, VPNs and container/VM bridges (such as `docker0`) are skipped. The subnet's real size is used (a /23 gives x.x.192.1 to x.x.193.254), and anything bigger than a /20 falls back to the /24 around your address. Scanning through a saved connection, it is the /24 around that host. As you type the start address, the end follows it: after the first three numbers it becomes `.254` of the same /24. Type your own end address to stop that, or clear the end box to make it follow again.
- **SSH port and timeout** - The port to check (22 unless set) and how long to wait for each host.
- **Scan from** - **This computer**, or **Through** a saved connection: the scan then runs on that server (a head node or jump box) and finds the hosts only it can reach. It uses only standard Linux tools there: `ping`, a TCP check of the port (bash's `/dev/tcp` with `timeout`, or `nc`), and the ARP table in `/proc/net/arp`. Nothing is installed.
- **Results** - One row per host that answered a ping, has the port open, or is in the ARP table, with its **IP address**, **MAC address** and **SSH open**. MAC addresses come from the scanning host's ARP table, so they show only for hosts on its own subnet (and for the scanning host itself). Hosts with the port open start checked; hosts that already have a connection are marked **(saved)**. When the port isn't open, the SSH column says why: **No (refused)** means the host answered but nothing listens on the port, **No (timed out)** means no answer within the timeout (often a firewall dropping it; try a longer timeout), and **No (unreachable)** means the network reported the host unreachable. Hover over the value for the same explanation.
- **Errors** - If logging in to the scan-from connection fails, or the scan script fails or is cut off there, the tab says so in red with the exit status and the server's error output (for example, an account with no login shell). Hosts found before a failure stay listed.
- **Import** - Pick a folder and username and press **Import**. While the File Browser panel is open, these options sit in it (titled **Import Scanned Hosts - SSH Scan**) so the window keeps the same layout as on terminal tabs; with the panel closed they're at the bottom of the scan tab. Each checked host becomes an SSH connection named after its IP address, using the scanned port. Hosts that already have a connection are skipped. Imported connections connect directly from this computer; going through the jump host isn't supported yet.
- **Find BMCs** - Tick it to also check port 443 on every host and ask each web server there for Redfish (`https://IP/redfish/v1/`), the management API that BMCs serve (NVIDIA, OpenBMC, iDRAC, iLO, XClarity and others). Two more columns appear: **Name**, the host's name from `/etc/hosts` or DNS on the scanning host (on a BCM head node, the BMC names it knows), and **BMC**, with the vendor and product it reports, **Web only (443)** for a web server that isn't one, or **Web (443)** when the scanning host has no `curl` to ask. Sort by the BMC column to put them together.
- **🏷 BMC names** - DNS often has no name for a BMC, and a wrong name invites a power cycle of the wrong node, so the scan only shows names from two sources: DNS on the scanning host, and the BMC itself. After the scan, each Redfish BMC with a saved BMC login (the one **🛠 BMC actions** uses) is asked over Redfish, logged in, for its own `HostName`/`FQDN` (`/redfish/v1/Managers/<id>/EthernetInterfaces`) and for the `HostName` of the server it manages (`/redfish/v1/Systems/<id>`, shown in the **Server (from BMC)** column). It runs where the scan ran, like the power commands, with the password on the script's standard input. Hover a name to see where it came from:
  - The BMC's name fills an empty Name cell. When DNS has a name too and they agree, the DNS name stays.
  - When they disagree, the BMC's own name shows in orange with ⚠, and the tooltip gives both, so check before acting on that host.
  - **Login after the scan** - When some BMCs found have no saved login, the scan asks for one **per kind of BMC** (the vendor and product in the BMC column, such as *Pegatron Corp. GB BMC* or *Nvidia BlueField-3 DPU*), since a rack mixes BMCs with different accounts. Each login is tried only on BMCs of its kind, and with **Remember** it is saved only for those that accept it. Then, once per scan, it asks the same way for BMCs whose *saved* login was refused. The username saved for another BMC of the same kind is filled in. **Not now** skips that kind for this scan; tick **Don't ask after scans** to stop asking, and turn it back on with **Ask for a BMC login after scans** in a BMC row's right-click menu. The status line counts the BMCs left without a name and why.
  - **Not unique** - When two or more BMCs report the same name (often a factory default such as `gb200nvl-bmc`), each shows it in orange with ⚠ and the tooltip says it doesn't tell the nodes apart; go by the IP address. The Server column marks a repeated server name the same way.
  - A BMC without a saved login, that refused it, that has no hostname set, or that reports only `localhost` gets no name from the BMC; the tooltip says which. Right-click one or more BMC rows and choose **🏷 Read name from BMC** (or **Read names from N BMCs**) to log in: one login is tried on each BMC that has no working saved one, and with **Remember** it is saved for each BMC that accepts it.
  - The server name is what the server's OS or firmware last gave its BMC, so a node reinstalled since then may still show its old name until it boots again.
- **🔀 Forward BMCs...** - After a BMC scan through a connection (such as a BCM head node), this button turns the BMCs into tunnels on that connection, so this PC can open their web pages. Redfish BMCs start checked, and ones the connection forwards already are greyed out. Choose either:
  - **A local port for each checked BMC**: one `-L` forward per BMC to its port 443, on free local ports from 18443 up, named after the BMC. Open each from the SSH tab's **🔀 N tunnels** button (more than five tunnels get a submenu each).
  - **One SOCKS proxy for all of them**: a single `-D` tunnel (or the one the connection already has), simplest for a whole rack. Set a browser's SOCKS5 proxy to it, then open each BMC by its IP; **📋 Copy BMC addresses** copies their `https://IP/` addresses.

  Leave **Open an SSH tab to ... now** ticked to start them right away. The tunnels are saved with the connection, so they start with its SSH tabs from then on; edit or remove them with **🔀 Tunnels...**.

## BMC Actions

Check a node's power, turn it on, off or around, or open its serial console, without opening the BMC's web page. Right-click a BMC row in the SSH Scan results, or open the SSH tab's **🔀 N tunnels** button, and choose **🛠 BMC actions** (it is on each forward to port 443, and on the SOCKS proxy for the BMCs it reaches):

- **🔎 Power status**, **▶ Power on**, **⏻ Shut down (graceful)...**, **⏹ Power off (force)...**, **🔁 Power cycle...** and **↻ Reset...**. Shut down, Power off, Power cycle and Reset ask "Really ...?" first, with No as the default. Tick **Don't ask again for this BMC** there to skip the question for that BMC from then on (its menu entries lose their "..."); **Ask before shut down, power off, cycle and reset again** in its menu turns it back on.
- **Where it runs** - On the connection the scan ran through, or the SSH tab's own server (such as a BCM head node), since this PC usually can't reach the BMCs. It logs in to that connection like the file browser does, so it needs the connection's saved password or SSH key. A scan from this computer runs them here.
- **How** - Redfish first, with `curl` there: it finds the system under `/redfish/v1/Systems`, reads its `PowerState`, and posts `ComputerSystem.Reset` with `On`, `GracefulShutdown`, `ForceOff`, `PowerCycle` or `ForceRestart` (picking `ForceOn` when the BMC only allows that). If Redfish can't be reached or refuses, it falls back to `ipmitool -I lanplus -C 17 ... chassis power status|on|soft|off|cycle|reset` (cipher suite 17, the one OpenBMC and other current BMCs require). When a reset gets no answer at all it is not repeated over IPMI, since the BMC may have done it; check the status first. A few seconds after an action it reads the power state again and shows it, and the scan's BMC column adds it (for example **🟢 On**).
- **🖥 Serial console (SOL)** - Opens a **SOL: <BMC>** tab with the node's serial console, so you can watch it boot or log in on its console. It runs `ipmitool -I lanplus -C 17 -H <BMC> -U <user> -f <file> sol activate` on the same connection, over `ssh -t -e none` so ssh's own `~` escapes are off. **Leave the console by typing `~.` (tilde, then period) at the start of a line** (press Enter first if you're not sure); `~?` lists ipmitool's other `~` commands. Only one SOL session can be open at a time, and the BMC's own web console often holds it, so it runs `sol deactivate` first and takes the console over (that closes the other session). When the console ends, the tab waits for Enter and then closes. It uses the same saved BMC login. The password goes into a file only you can read (`/tmp/bmcsol.*`) on that host, which is removed when the console ends, so it never shows on a command line.
- **BMC login** - The first time, it asks for the BMC's own username and password (not an SSH login). **Remember for this BMC** saves them per BMC address in the app's settings, apart from connections.json and in plain text like saved SSH passwords; **Forget saved BMC login** in the same menu removes them. If the BMC refuses them, the saved login is removed and it offers to try again with the username filled in. The password goes to the server on the script's standard input, never on a command line there: curl reads it from a config here-doc and ipmitool from `IPMI_PASSWORD`.

## Requirements

### System Requirements
- **Qt 5.12+** (Qt 6 is not supported; the build looks for Qt 5 only)
- **lxqt-build-tools 0.9+** and **Qt 5 Linguist tools**, needed to build the bundled qtermwidget
- **Linux/Unix** system (build verified on Ubuntu 24.04; lxqt-build-tools 0.9+ means Ubuntu 22.04+ or Debian 12+)
- **C++11** compatible compiler (GCC 7+ or Clang 7+)
- **CMake 3.10+**

qtermwidget is bundled in the `qtermwidget/` folder and built together with the app, so you don't need a system qtermwidget package.

### Runtime Dependencies  
- **OpenSSH client** - For SSH connections (`openssh-client` package)
- **libssh 0.9+** - For the file browser and host scan (`libssh-4`; `libssh-dev` is only needed to build)
- **sshpass** - For automatic password authentication (optional but recommended)
- **ping utility** - For connection testing (usually pre-installed)

## Installation

### Install System Dependencies

**Ubuntu/Debian:**
```bash
sudo apt update
sudo apt install build-essential cmake qtbase5-dev qttools5-dev lxqt-build-tools \
                 libssh-dev openssh-client sshpass iputils-ping
```

**Fedora/RHEL:**
```bash
sudo dnf install qt5-qtbase-devel qt5-linguist lxqt-build-tools gcc-c++ make cmake \
                 libssh-devel openssh-clients sshpass iputils
```

**Arch Linux:**
```bash
sudo pacman -S qt5-base qt5-tools lxqt-build-tools cmake libssh openssh sshpass iputils
```

### Build Application

```bash
git clone https://github.com/JuihoChen/QtTerminalExample.git
cd QtTerminalExample
mkdir build && cd build
cmake ..
make -j$(nproc)
```

The build must happen in a separate `build` folder; the bundled qtermwidget refuses in-source builds. The build also copies the terminal color schemes into `build/color-schemes/`, next to the program, so you don't need to run `make install`.

### Run Tests

The build also makes a small Qt Test suite. From the `build` folder:
```bash
ctest --output-on-failure
```

It checks the shell command building and quoting, connection validation, loading `connections.json` (including files from older versions), the host scan's IP address helpers and script (it scans `127.0.0.1` on a port the test opens), the file browser's path and permission helpers, the port field, the BMC power script (against stand-in `curl` and `ipmitool` commands: Redfish and IPMI paths, a refused login, and that the password never appears in their arguments), and the BMC name script (against a stand-in `curl`: names read, refused and unreachable BMCs, invalid or `localhost` names left out, the password never in its arguments). A smoke test also starts the app on Qt's offscreen platform with an empty config folder. None of it needs an SSH server or a display. Pass `-DBUILD_TESTS=OFF` to `cmake` to skip building the tests.

GitHub Actions builds the app and runs these tests on Ubuntu 24.04 after every push and pull request (`.github/workflows/build.yml`).

### Run Application
From the `build` folder:
```bash
./QtTerminalExample
```

### Desktop Shortcut (Optional)
Run this from the `build` folder after building. It adds "Qt Terminal SSH Manager" to your app menu with the app's own icon (the build copies `qtterminal.png` next to the program), so it stands apart from the regular terminal, and puts a launcher on your desktop:
```bash
BIN="$PWD/QtTerminalExample"
mkdir -p ~/.local/share/applications
cat > ~/.local/share/applications/qt-terminal.desktop << EOF
[Desktop Entry]
Name=Qt Terminal SSH Manager
Comment=Terminal with SSH Connection Management
Exec=$BIN
Path=$(dirname "$BIN")
Icon=$(dirname "$BIN")/qtterminal.png
Type=Application
Terminal=false
Categories=System;TerminalEmulator;
StartupWMClass=QtTerminal
EOF
chmod +x ~/.local/share/applications/qt-terminal.desktop
update-desktop-database ~/.local/share/applications 2>/dev/null

# Optional: desktop icon (GNOME/Ubuntu)
cp ~/.local/share/applications/qt-terminal.desktop ~/Desktop/
gio set ~/Desktop/qt-terminal.desktop metadata::trusted true 2>/dev/null
```

- Then search for "Qt Terminal" in the app menu. If the desktop icon shows a warning, right-click it and choose **Allow Launching**.
- `StartupWMClass=QtTerminal` matches the app's window class, so the dock groups the running window with the launcher instead of showing a second, generic icon. If you pinned an older launcher, unpin it and pin the app again from the menu.
- To use a theme icon instead, set `Icon=` to a name such as `network-server`, `network-workgroup` or `utilities-system-monitor`.
- If you move or rebuild the project in a different folder, run the commands again so `Exec` points at the new location.

**WSL (WSLg):** Windows builds its Start menu entries, and their icons, only from launchers in `/usr/share/applications` and `/usr/local/share/applications`. It doesn't look in `~/.local/share/applications`, so after the commands above also run:
```bash
sudo cp ~/.local/share/applications/qt-terminal.desktop /usr/share/applications/
```
- "Qt Terminal SSH Manager (Ubuntu)" then shows up in the Windows Start menu with the app icon, usually within a few seconds (run `wsl --shutdown` from Windows and reopen WSL if it doesn't). Use `/usr/share/applications` rather than `/usr/local/share/applications`: the latter often doesn't exist on WSL, and WSLg only notices it if it existed when WSL started.
- For a Windows desktop shortcut, right-click the Start menu entry, choose **Open file location**, and copy the shortcut from that folder to your desktop. A shortcut made before the icon was set keeps its old icon, so delete it and copy it again.
- The running window's taskbar icon comes from the same launcher, matched by its file name `qt-terminal.desktop`, so keep that name. This needs Qt's Wayland plugin (`sudo apt install qtwayland5`); without it the app falls back to X11 and the taskbar shows a plain penguin. Restart the app after changing either.
- Shortcuts that WSLg makes carry a small penguin on the icon. For a desktop shortcut without it, run `./wsl-desktop-shortcut.sh` from the project folder (after building). It puts "Qt Terminal SSH Manager" on your Windows desktop, starting the program through `wslg.exe` with `icons/qtterminal.ico`, and keeps a copy of the icon in `%LOCALAPPDATA%\QtTerminal`. Pass the program's path if it isn't `build/QtTerminalExample`; the path must not contain spaces.
- To drop the penguin badge from the Start menu entry and the taskbar as well, turn it off in WSLg's settings file, `%USERPROFILE%\.wslgconfig` (this applies to all Linux apps), then run `wsl --shutdown` from Windows and reopen WSL:
  ```bash
  WINHOME=$(wslpath "$(cmd.exe /c 'echo %USERPROFILE%' 2>/dev/null | tr -d '\r')")
  cat >> "$WINHOME/.wslgconfig" << 'EOF'
  [system-distro-env]
  WESTON_RDPRAIL_SHELL_BLEND_OVERLAY_ICON_TASKBAR=false
  WESTON_RDPRAIL_SHELL_BLEND_OVERLAY_ICON_APPLIST=false
  EOF
  ```

## Usage Guide

### Terminal Operations
- **New Tab** - File → New Tab or right-click tab bar (see [Known Issues](#known-issues) about its shortcut)
- **Start Folder** - File → Start Folder... picks the folder new local terminals open in (default: your home folder; falls back to home if the folder is gone)
- **Close Tab** - `Ctrl+W` or click × on tab or right-click → Close Tab
- **Switch Tabs** - `Ctrl+PageUp/PageDown` or click tab headers
- **Copy** - `Ctrl+C` in terminal or right-click → Copy
- **Interrupt** - `Ctrl+Z` sends the interrupt signal (what `Ctrl+C` does in other terminals), because `Ctrl+C` copies. Suspending a program with `Ctrl+Z` isn't available
- **Paste** - `Ctrl+V` in terminal or right-click → Paste
- **Select All** - `Ctrl+A` or right-click → Select All (so `Ctrl+A` doesn't move to the start of the line)
- **Find** - `Ctrl+Shift+F`, the 🔍 Find button at the right end of the menu bar, Edit → Find... or right-click → Find... opens a find bar under the terminal. It searches the screen and the scrollback, newest output first: `Enter` goes up to older matches and `Shift+Enter` comes back down. **Aa** matches case and **.\*** treats the text as a regular expression. `Esc` closes the bar and returns to the terminal. On tabs without a terminal, such as SSH Scan, the Find button is greyed out
- **Clear Terminal** - Right-click → Clear wipes the screen and the scrollback; `Ctrl+L` asks the shell to clear the screen and keeps the scrollback

### Font and Display
- **Increase Font** - `Ctrl++` or View → Zoom In
- **Decrease Font** - `Ctrl+-` or View → Zoom Out
- **Reset Font** - `Ctrl+0` or View → Reset Zoom
- **Font Dialog** - View → Font... for comprehensive font selection
- **Color Schemes** - View → Color Scheme to cycle through themes

### Connection Management
- **New Connection** - `Ctrl+N` or Connections → New Connection
- **Quick Connect** - Select connection → click "🔌 Quick Connect" button
- **Double-Click Connect** - Double-click any connection for instant SSH
- **Edit Connection** - Select connection → click "✏️ Edit" or right-click → Edit
- **Delete Connection** - Select connection → click "🗑️ Delete" or right-click → Delete
- **Test Connectivity** - Use "Test Connection" button in connection dialog (pings the host)
- **Add to Folder** - Right-click folder → "Add Connection to [Folder]"
- **Folder Kept** - New Connection starts in the folder selected in the tree, and Edit Connection keeps the connection's current folder

### File Transfer Operations
- **Browse, Download, Upload and Edit** - `Ctrl+Shift+B`, or right-click a terminal tab → "📂 File Browser..." (see [File Browser](#file-browser))
- **Upload File** - Right-click SSH tab → "📤 Upload File to Server"

### Interface Management
- **Resize Panels** - Drag the splitter handles between panels
- **Connection Details** - Click any connection to see details in bottom-left panel
- **Refresh Connections** - `F5` or Connections → Refresh
- **Status Information** - Check status bar for font, tab count, and connection count

## Configuration

### Connection Storage
- **File Location** - `~/.config/QtTerminalExample/connections.json`
- **Format** - JSON with connection details, passwords, and organization
- **Backup Strategy** - Regularly backup your connections file
- **Missing File** - The application creates a few sample connections if the file doesn't exist
- **Damaged File** - ⚠️ If the file can't be read as JSON (for example after a hand edit with a typo), it is kept as `connections.json.damaged-<date-time>` next to it, a warning says why it couldn't be read, and the sample connections are shown instead. Fix the file and copy it back while the program is closed to get your connections back. Saves go through a temporary file, so a crash mid-save can't leave a cut-off file

### Security Configuration
Secure your connection data:
```bash
# Set proper permissions on config directory
chmod 700 ~/.config/QtTerminalExample
chmod 600 ~/.config/QtTerminalExample/connections.json

# Backup connections securely
cp ~/.config/QtTerminalExample/connections.json ~/connections-backup.json.$(date +%Y%m%d)
```

### Application Settings
- **Qt Settings Storage** - Window geometry, fonts, UI preferences, and the local terminal start folder
- **Automatic Persistence** - Settings saved automatically on exit
- **Manual Reset** - Delete `~/.config/QtTerminalExample/` to reset all settings

## Advanced Features

### SSH Connection Options
All SSH connections use optimized settings:
- **Keep-Alive** - `ServerAliveInterval=60` and `ServerAliveCountMax=3`
- **Host Key Policy** - `StrictHostKeyChecking=accept-new` for new connections
- **SSH Key Options** - `-i <key>`, plus `-o IdentityAgent=none -o IdentitiesOnly=yes` when the agent is turned off
- **Hidden Password** - `sshpass -e` reads the saved password from `SSHPASS`, which the local shell unsets when ssh exits
- **Connection Timeout** - The file browser gives up on an unreachable server after 15 seconds
- **Multi-Port Support** - Custom SSH ports supported with validation

### Terminal Enhancements
- **Large History Buffer** - 200,000 line history per terminal
- **No Blink on New Tabs** - A new tab keeps the previous picture until its shell prompt is drawn (at most 500 ms)
- **Desktop Launch Ready** - Sets a default `TERM` when started from a desktop shortcut
- **Display Platform** - Runs on X11 (`xcb`) by default, and on Wayland under WSL, where X11 leaves closed menus on screen briefly; set `QT_QPA_PLATFORM` (for example `QT_QPA_PLATFORM=wayland ./QtTerminalExample`) to use another
- **Smart Font Scaling** - Synchronized font changes across all terminals

### Error Handling & Recovery
- **Connection Validation** - Host, port and key file are checked in the connection dialog
- **Friendly Error Messages** - File browser and host scan errors say what failed and suggest a fix

## Keyboard Shortcuts Reference

| Action | Shortcut | Context |
|--------|----------|---------|
| **File Operations** |  |  |
| New Tab | File → New Tab | Global (see [Known Issues](#known-issues)) |
| Close Tab | `Ctrl+W` | Global |
| Quit Application | `Ctrl+Q` | Global |
| **Connection Management** |  |  |
| New Connection | `Ctrl+N` | Global |
| Refresh Connections | `F5` | Global |
| **Terminal Operations** |  |  |
| Copy | `Ctrl+C` | In Terminal |
| Paste | `Ctrl+V` | In Terminal |
| Select All | `Ctrl+A` | In Terminal |
| Interrupt (like `Ctrl+C` elsewhere) | `Ctrl+Z` | In Terminal |
| Clear screen (shell) | `Ctrl+L` | In Terminal |
| Find in terminal | `Ctrl+Shift+F` | Global |
| Older / newer match | `Enter` / `Shift+Enter` | Find bar |
| **View Controls** |  |  |
| Zoom In | `Ctrl++` | Global |
| Zoom Out | `Ctrl+-` | Global |
| Reset Zoom | `Ctrl+0` | Global |
| File Browser | `Ctrl+Shift+B` | Global |
| Open folder / download file | `Enter` | Remote file list |
| Parent folder | `Backspace` | Remote file list |
| View remote file | `F3` | Remote file list |
| Edit remote file | `F4` | Remote file list |
| Edit local file | `F4` | Local file list |
| Show/hide hidden files | `Ctrl+Alt+H` | File browser |

## Troubleshooting

### Installation Issues

**CMake can't find `lxqt-build-tools` or `Qt5LinguistTools`**
```bash
# Ubuntu/Debian - both are needed by the bundled qtermwidget
sudo apt install lxqt-build-tools qttools5-dev
```
lxqt-build-tools must be version 0.9 or newer. Ubuntu 20.04 ships an older one, so use Ubuntu 22.04+ or build lxqt-build-tools from source.

**CMake can't find `libssh`** (`The following required packages were not found: libssh>=0.9`)
```bash
sudo apt install libssh-dev       # Ubuntu/Debian
sudo dnf install libssh-devel     # Fedora/RHEL
brew install libssh pkg-config    # macOS
```

**CMake can't find `Qt5`**
```bash
sudo apt install qtbase5-dev
```
Qt 6 alone is not enough; the project builds against Qt 5.

**"Cannot find color-schemes in any location!" / terminal is black on white**

The `build/color-schemes/` folder next to the program is missing. Run `make` again to copy it, and start the program from the `build` folder (or through the desktop shortcut above).

### Runtime Issues

**SSH tab shows `sshpass: command not found` with a saved password**

A connection with a saved password is started through `sshpass`, and the app doesn't check that it's installed. Install it:
```bash
sudo apt install sshpass
```
Or clear the saved password and type it when ssh asks. The file browser doesn't need sshpass.

**"Connection hangs on first SSH attempt"**
- This occurs when SSH encounters an unknown host key
- The application automatically handles this with `StrictHostKeyChecking=accept-new`
- For maximum security, manually verify host keys first:
```bash
ssh-keyscan -H hostname >> ~/.ssh/known_hosts
```

**"Permission denied" for connections.json**
```bash
# Fix file permissions
chmod 600 ~/.config/QtTerminalExample/connections.json
chmod 700 ~/.config/QtTerminalExample/
```

### Connection Problems

**"Authentication failed" with correct password**
- Server might have disabled password authentication
- Check server SSH config: `PasswordAuthentication yes`
- Try manual SSH connection to verify: `ssh user@host`
- Consider using SSH keys for better security

**"Host unreachable" errors**
- Verify network connectivity: `ping hostname`
- Check firewall settings on both client and server
- Ensure SSH service is running on server: `sudo systemctl status ssh`

**"File transfer fails"**
- The file browser uses SFTP; check that the server has it enabled (`Subsystem sftp` in `sshd_config`). Test with `sftp user@host`
- **Upload File to Server** in the tab menu uses `scp`; test with `scp file user@host:/path/`
- Check file permissions on the remote server and free disk space on both sides
- Right-click a failed row in Transfers → copy the error for the exact reason

## Known Issues

- **`Ctrl+N` is bound to both New Tab and New Connection**, so the shortcut may do nothing. Use File → New Tab and Connections → New Connection... (or the tab bar and tree right-click menus) instead.

## Development

### Project Structure
```
QtTerminalExample/
├── main.cpp                 # Application entry point with platform setup
├── terminalwindow.h/.cpp    # Main window with three-panel interface
├── terminalwindow_*.cpp     # Main window split by area: ui, menus, terminal, ssh,
│                            #   connections, appearance, filebrowser, filetransfer
├── connectiondialog.h/.cpp  # Connection add/edit dialog with password and SSH Key tabs
├── hostscantab.h/.cpp       # SSH host scan tab (direct or through a saved connection) and import
├── commandsafety.h          # Safe ssh/scp command building and the SSHPASS environment
├── sshconnection.h          # Connection data (host, login, password, key settings)
├── AboutDialog.h/.cpp       # About dialog with the app version
├── enhanced_qtermwidget.h/.cpp # Enhanced terminal widget with improved selection
├── filebrowserpane.h/.cpp   # File browser: remote list, local drop target, transfers
├── remotefilemodel.h/.cpp   # Remote folder listing model and sorting
├── sftpworker.h/.cpp        # libssh SFTP connection, run on a worker thread
├── CMakeLists.txt           # CMake build configuration
├── qtermwidget/             # Bundled qtermwidget library (built with the app)
└── README.md               # This comprehensive documentation
```

### Key Classes
- **TerminalWindow** - Main application window with split-pane interface
- **ConnectionDialog** - Add/edit connection dialog with validation
- **EnhancedQTermWidget** - Enhanced terminal widget with improved text selection
- **TerminalPositionManager** - Coordinate conversion for terminal interactions
- **SSHConnection** - Connection data structure with password support
- **GripSplitter/GripSplitterHandle** - Custom splitter with visual drag handles
- **FileBrowserPane** - One SSH tab's file browser, shown in the File Browser dock
- **SftpWorker** - libssh session (login, SFTP listing, downloads, uploads, running a command) living on its own thread
- **HostScanTab** - SSH host scan tab and import into a connection folder

### Code Features
- **Modern Qt Practices** - Uses Qt 5.12+ features and best practices
- **Memory Management** - Proper object ownership and cleanup
- **Error Handling** - Comprehensive error handling throughout
- **Validation** - Input validation and user feedback
- **Security Focus** - Safe command construction and password handling

## Version History

### v0.9 (Current)
- ✅ **Find in Terminal** - A find bar with match case and regex, opened from `Ctrl+Shift+F` or the 🔍 Find button in the menu bar (greyed out on tabs without a terminal)
- ✅ **New Tab Button** - A browser-style "+" after the last tab
- ✅ **Port Picker** - Port fields are editable lists of common ports
- ✅ **Scan Range** - The default range comes from your real network (wired before Wi-Fi, skipping docker, VPNs and unplugged adapters) at its real subnet size, and the end address follows the start as you type
- ✅ **File Browser** - Logs out when the panel closes and back in when it opens, survives a dropped idle connection, shows file type icons, and opens from the right-click menu of local tabs too
- ✅ **Tabs Close on Exit** - A tab closes when its shell exits, even after a failed SSH login
- ✅ **WSL** - Dialogs and message boxes open inside the main window, the app icon shows in the Start menu and taskbar, and the desktop shortcut has no penguin badge
- ✅ **Refresh on F5** - Connections → Refresh is `F5` only, so `Ctrl+R` reaches the shell

### v0.8
- ✅ **About Dialog** - Shows the git commit and build time of the running build (refreshed on every `make`), the Qt version, key shortcuts and the GitHub link
- ✅ **App Icon** - A bundled terminal-with-globe icon for the window, taskbar and desktop launcher, so it no longer depends on emoji fonts
- ✅ **Hidden Files** - The file browser shows dot files, with `Ctrl+Alt+H` to hide them
- ✅ **Edit Local Files** - `F4` in the lower (local) file list opens the file in your editor
- ✅ **File Browser Follows Tabs** - Follows a hand-typed `ssh`, keeps the local folder on local tabs, and no longer freezes when a server doesn't answer
- ✅ **Scan Improvements** - Explains why SSH isn't open, reports scan failures, and puts the import options in the side panel
- ✅ **Shell History Kept** - Shells get time to save their history when a tab or the window closes

### v0.7
- ✅ **File Browser** - WinSCP-style SFTP browser (libssh) with drag-and-drop downloads and uploads and a transfer list; replaces the Browse/Download dialogs
- ✅ **View and edit remote files** - `F3` opens a read-only copy; `F4` opens a remote file in your editor and uploads it on every save
- ✅ **Start Folder** - Local terminals start in your home folder; File > Start Folder... picks another
- ✅ **Hidden Saved Passwords** - Passwords reach `sshpass -e` through `SSHPASS`, so they never show in the terminal, shell history or `ps`
- ✅ **Display Platform** - `QT_QPA_PLATFORM` is honored; X11 stays the default, Wayland under WSL
- ✅ **Folder Transfers** - Unreadable or special files are skipped (and listed) instead of stopping the whole folder; symlinks shown in the local list
- ✅ **SSH Host Scan** - Find hosts with SSH open (IP, MAC) from this computer or through a saved connection, and import them into a folder
- ✅ **Smooth New Tabs** - The terminal area no longer blinks blank when a new tab opens
- ✅ **Fixes** - Default `TERM` when launched from a desktop shortcut, connection folders kept in New/Edit Connection, file browser no longer hangs on "Connecting..." or asks for a key passphrase

### v0.6
- ✅ **SSH Key Authentication** - SSH Key tab with private key file selection, ssh-agent option and key checks

### v0.5
- ✅ **Split-Pane Interface** - Three-panel layout with connection tree, details panel, and terminals
- ✅ **Connection Details Panel** - Live connection information with quick-action buttons
- ✅ **Enhanced File Transfer** - Visual remote file browser with directory navigation
- ✅ **Improved Error Handling** - Comprehensive error messages and validation
- ✅ **Visual Splitters** - Custom grip handles for panel resizing
- ✅ **Tab Context Menus** - File transfer options in terminal tab menus

### v0.4
- ✅ **Password Support** - Complete password field implementation
- ✅ **sshpass Integration** - Automatic password authentication
- ✅ **Connection Testing** - Ping-based connectivity testing
- ✅ **Enhanced Security** - SSH host key management and validation

### v0.3
- ✅ **SSH Connections** - Full SSH terminal implementation
- ✅ **Connection Management** - Add/edit/delete dialogs
- ✅ **JSON Persistence** - Reliable connection storage

### v0.2
- ✅ **Connection Tree** - Folder-based organization with emoji icons
- ✅ **Basic UI** - Multi-tab terminal interface

### v0.1
- ✅ **Terminal Foundation** - Basic qtermwidget integration

## Security Best Practices

### Password Security
1. **File Permissions** - Lock down the config folder and keep backups private (see [Security Configuration](#security-configuration))
2. **SSH Keys Preferred** - For production environments (see [SSH Key Authentication](#ssh-key-authentication))

### Network Security
- **VPN Usage** - Use VPN for connections over untrusted networks
- **Key Rotation** - Regularly rotate SSH keys and passwords
- **Monitoring** - Monitor server logs for unauthorized access attempts
- **Firewall Rules** - Implement proper firewall rules on servers

## Feature Comparison

| Feature | Status | Description |
|---------|--------|-------------|
| **Core Functionality** |  |  |
| Multi-tab Terminal | ✅ Complete | Full qtermwidget integration with tabbed interface |
| Split-Pane Interface | ✅ Complete | Three-panel layout with resizable splitters |
| SSH Connections | ✅ Complete | One-click SSH with automatic authentication |
| Connection Tree | ✅ Complete | Hierarchical folder organization with emoji icons |
| **Connection Management** |  |  |
| Connection Details Panel | ✅ Complete | Live connection information with action buttons |
| Password Storage | ✅ Complete | Optional password field with show/hide toggle |
| Hidden Saved Passwords | ✅ Complete | `sshpass -e` via environment; never on screen, in history or `ps` |
| Connection Folders | ✅ Complete | New/Edit Connection keep the selected folder |
| Connection Testing | ✅ Complete | Ping-based connectivity validation |
| JSON Persistence | ✅ Complete | Automatic save/load with error recovery |
| **File Transfer** |  |  |
| File Browser (SFTP) | ✅ Complete | WinSCP-style dock: drag-and-drop downloads/uploads, folders, transfer list |
| View/Edit Remote Files | ✅ Complete | `F3` read-only view; `F4` edit, uploaded back on every save |
| SCP Upload | ✅ Complete | Upload a file from the SSH tab menu |
| SSH Host Scan | ✅ Complete | Find SSH hosts (IP, MAC) directly or through a saved connection, and import them |
| Error Handling | ✅ Complete | Comprehensive error messages and recovery |
| **Advanced Features** |  |  |
| SSH Key Support | ✅ Complete | Per-connection key file (`ssh -i`) and SSH agent integration |
| Local Start Folder | ✅ Complete | Choose where local terminals open (File → Start Folder...) |
| Display Platform Choice | ✅ Complete | X11 by default (Wayland under WSL), `QT_QPA_PLATFORM` overrides |
| Password Encryption | 🚧 Planned | Secure encrypted storage implementation |
| Connection History | 🚧 Planned | Recent connections and usage tracking |
| Import/Export | 🚧 Planned | Configuration sharing and migration tools |


## Acknowledgments

- **[Qt Framework](https://www.qt.io/)** - Cross-platform application framework
- **[qtermwidget](https://github.com/lxqt/qtermwidget)** - Terminal widget implementation
- **[mRemoteNG](https://mremoteng.org/)** - Inspiration for connection management UX
- **[sshpass](https://sourceforge.net/projects/sshpass/)** - Password automation for SSH
- **OpenSSH Community** - SSH protocol implementation and tools


## License

This project is licensed under the MIT License.

## Author

**Qt Terminal with SSH Connection Manager**  
*Modern terminal emulation with integrated SSH connection management*

Created with ❤️ for efficient Linux system administration and development workflows.

---

*Streamline your SSH workflow with visual connection management* 🚀