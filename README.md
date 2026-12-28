# Pidge

[Download Pidge for your device](https://aveycole.github.io/pidge/) · [Invite a friend](https://aveycole.github.io/pidge/#invite) · [Host a server](#host-on-a-pi-or-pc)

## Drawing and household notes

- **Windows** — Click Draw or the pencil beside the message box, or press Ctrl+D. Drag with the mouse, finger or pen. Right-drag to erase. Ctrl+Z undoes a stroke and Ctrl+Y redoes it.
- **Android and G2** — Tap the pencil beside the message field. Draw with your finger, stylus or mouse. Tap Fine to cycle pen sizes. Tap Erase to switch to the eraser.
- **Web and Home** — Select the pencil next to the message field. Drag to write or sketch. The Board button opens household notes.
- **Wii and 3DS** — Select Draw a note in Messenger tools. Hold A with the Wii pointer or use the 3DS stylus.
- **KOReader** — Open Menu from Pidge Paper. The sketchpad uses monochrome ink. E-ink refresh speed varies.

On Windows, Android, Web and Home the message box expands into lined paper below the conversation. Select **Text** to resume typing. Switching between text and drawing in the same chat preserves both drafts. Send a sketch before changing chats or closing Pidge. On Windows, Escape returns to typing and Ctrl+Enter sends the drawing.

The entire message field is lined. Choose one of six round color swatches on the left, then draw anywhere in the field. Fine cycles through three widths. Undo and Redo keep up to ten steps. The picture follows the field size and keeps your strokes in proportion. Send posts a PNG photo to the current conversation. Other clients display it like any other photo. Each person draws and sends their own notes.

### Messenger tools

On Windows click the pigeon, then **Messenger tools**. On Android use the chat menu or the plus button. On Wii press **+** in chat. On 3DS tap **Chat options**. Open Messenger tools and select an action. Text fields ask for the value you need. You can leave an unfinished message in the composer.

Open **Rooms and household board** or **Household board** and choose **Create or find Household**. Open **#Household** from Buddies. Invite friends from the room menu. Invited members can read previous messages. Each room holds 24 notes of 140 characters each. Choose **Pin a note** to add one. Choose **View or edit pinned notes** and select a note to mark it done or reopen it. The author and room owner can remove it.

On Wii use the pointer or D-pad to select, A to confirm, B to go back and Left or Right to change pages. Hold A on the drawing pad to draw. Use **Search and history** to browse earlier messages and return to live chat.

### Smileys and Pidge Paper

Update the server first. Open Smileys on Windows or Android. In the message keyboard press 2 on Wii or X on 3DS. All four use 80 images. Older console clients receive readable names. See [credits](desktop/smileys/CREDITS.txt).

For the standalone KOReader zip, Run python prepare.py chat.example.org kindle with your own server hostname. Copy dist/kindle/pidgepaper.koplugin into koreader/plugins. Optional pidgepaper.sh for compatible launchers goes under documents.

Tap Write a message, then Smileys. Pick an image to add its label at the end of the draft. Send converts labels like [Grin] into Unicode. Bubbles show labels and a row of pictures as space permits.
Menu has profile, requests, buddy search, nudge, recent message search and reading settings. Buddies opens the Lobby or direct conversations. Close exits KOReader.

A self-hosted messenger for small groups. Use a display name, add buddies and chat in the Lobby or privately. The server owner approves new accounts. Existing users approve additional devices.

[Download Pidge](https://github.com/AveyCole/pidge/releases/latest) · [Set up a server](#host-on-a-pi-or-pc) · [Install the clients](#install-the-clients)

## Host on a Pi or PC

Use Python 3.11 or newer. Download and extract **Pidge-Server.zip** or the repository source. Open a terminal in the folder that contains server.py. Use a dedicated folder in your own user account. Always start in this same folder.

**Windows PowerShell**

```powershell
py -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe server.py
```

**Raspberry Pi OS or Linux**

```sh
sudo apt install python3-venv ffmpeg
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/python server.py
```

FFmpeg is optional for photo previews. On Windows install it separately if wanted. The last command starts Pidge. Leave it running. Press Ctrl+C to stop. Run only that last command on subsequent starts.

### Claim the first account

1. The first start creates `first.txt`. Its contents authorize the owner account for seven days. Keep the file private.
2. On the host open `http://127.0.0.1:31841/pidge/#YOUR_TOKEN` in a browser, replacing YOUR_TOKEN with the contents of first.txt. Keep the slash and hash. For a headless Pi forward port 31841 from your computer with `ssh -L 31841:127.0.0.1:31841 user@your-pi` and open that same local address on your computer.
3. Pick a display name and join. Keep this browser signed in until you link another owner device. The token works once. Remove first.txt after successful enrollment.
4. In another client select the existing-account option and enter the same name. Approve the matching code in Requests. For a new friend, have them request a new name. Verify each code with its requester before approving.

### If the first sign-in stalls

Leave the request screen open. Windows and Android keep the same request after a restart. Use **Check now** to refresh it. Only choose **Start over** when you want to abandon a code.

If the host approved an earlier code and no device ever signed in, select **Link an existing account** with the same name once. The host can approve the matching **first sign-in retry** in Requests. This replaces the unused login. Never approve a code that does not match the requester’s current screen. After the first sign-in, only an already signed-in device on that account can authorize another device.

The host needs the updated server for first sign-in retries. Stop Pidge, back up the private state folder, update the server files, and restart it from the same state folder. Never publish that folder. For older unclaimed profiles that predate this update, ask the host for help.


### Connect over Wi-Fi or from another network

The server listens only on 127.0.0.1 port 31841. Use a trusted HTTPS reverse proxy on the same computer. Clients require a DNS hostname with a valid certificate on port 443. Preserve the trailing slash in the browser address `https://YOUR_HOST/pidge/`. The iPad home view is at `/pidge/home.html` and the Kindle browser view at `/pidge/paper`.

For example, install [Caddy](https://caddyserver.com/docs/install), put the following in a file named Caddyfile and run `caddy run --config Caddyfile`. Replace the example hostname with your own. Set up DNS and certificate validation for that name using [Caddy’s HTTPS guide](https://caddyserver.com/docs/automatic-https). For a private deployment limit access to your LAN or VPN and use a certificate trusted by your clients.

```
chat.example.org {
    handle /pidge/* {
        reverse_proxy 127.0.0.1:31841
    }
    respond 404
}
```

An HTTPS tunnel can also forward to the loopback address. A publicly reachable host allows outsiders to submit requests. Approval controls access to messages. This experimental server is designed for trusted groups. It stores messages and files in SQLite and can read them. It does not provide end-to-end encryption. Avoid recording Authorization headers. Keep your data directory private and monitor disk space.

Stop Pidge before backing up pidge.sqlite and any adjacent SQLite journal files. Never publish those files, first.txt, friends.dat or device keys. Never point an existing client profile at another operator. Use a fresh profile when changing servers.

## Install the clients

For Windows and Android enter the trusted server hostname without https:// or /pidge/. There is no default server. For the other targets run `python prepare.py chat.example.org TARGET` from the source tree or server kit, replacing the hostname and TARGET. It writes to dist/TARGET and refuses to overwrite existing output. Generate separate device files for each install. To prepare another device use a different output parent with `--out second`.

| Device | Setup |
| --- | --- |
| Windows | Run Pidge.exe. The server and identity are saved under %LOCALAPPDATA%/Pidge Community. |
| Android | Install Pidge-Android.apk. Optional background alerts use a persistent notification. No Firebase project is required. |
| Retroid Pocket G2 | Install Pidge-G2.apk. Plum, Fern and Nightshift have a landscape chat sidebar. X writes, Start sends, Y opens settings and L/R scroll. |
| Roku | Use target **roku**. Sideload the resulting ZIP in Roku developer mode. Press OK to type and use Up/Down to select a conversation. |
| PS Vita | Use **vita**. Copy the generated PidgeCommunity folder to ux0:data/ and install Pidge.vpk with VitaShell on a homebrew-ready device. |
| Nintendo DSi XL | Use **dsi**. Copy pidge-host.txt, pidge-public.key and Pidge.nds to the SD root. Use a homebrew launcher and a compatible configured Wi-Fi network. |
| Wii | Use **wii**. Merge the generated apps folder and the Wii ZIP’s apps folder on SD. Keep friends.dat private. Start Pidge with the Homebrew Channel. |
| Nintendo 3DS | Use **3ds**. Merge the generated 3ds folder and the 3DS ZIP at the SD root. Use Homebrew Launcher or install its CIA. |
| Kindle | Use **kindle**. On a compatible KOReader install copy the resulting pidgepaper.koplugin into koreader/plugins. Use a fresh profile. |
| Apple Silicon and iPad | Use **apple**. Open the generated Xcode project on a Mac and supply your own signing team and unique bundle IDs. Source only. |

For console sign-in submit your name and check Requests on the approving device. Console previews support different features. Roku, DSi and Vita focus on text chat with existing buddies. DSi networking can block input while syncing. Older systems may lack a compatible TLS stack or trusted certificates. Physical hardware testing is pending. See [handheld controls](handheld-notes.txt).

## Development

Run `python test_server.py` in the virtual environment for an isolated two-user test. The clients use the /pidge/api and /pidge/console endpoints. Native build scripts record the development toolchain paths and require adjustment on other machines. Android uses Gradle 8.13, JDK 17, SDK 36 and separate signing. The phone and Retroid projects are in android/phone and android/retroid. Windows uses desktop/build.ps1. The console scripts use devkitPro or VitaSDK and mbedTLS 3.6.8 where applicable.

See android/assets/Pigeon-Credits.txt and the adjacent font licenses. Keep third-party notices with redistributed software.

### Windows smileys

Click Smileys or press Ctrl+E in a conversation. Choose a face with the mouse, or use arrows and Enter. Esc closes the grid. The picker inserts Unicode into your draft. Other devices display the characters supported by their own fonts.

[Twemoji 14.0.2](https://github.com/twitter/twemoji/tree/v14.0.2/assets/72x72) graphics by Twitter and other contributors, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The original PNG files are bundled for offline use.
