# Rennhund Plus on BK7231N

This is experimental firmware for the **standard BK7231N** socket running OpenBeken 1.18.332 with a 128 KiB internal LittleFS volume. Use the spare first. No device has been flashed or tested. The welcome page and game stay on the socket.

## Before updating

1. Disconnect loads. Confirm the actual chip, current version, flash size, working HTTP access and web password if set. Record GPIO assignments, relay startup state, button behavior, meter calibration, energy reading, drivers, startup command and scripts. Save the original firmware and a full flash backup privately. Never copy calibration or full flash between sockets.
2. Run `lfs_size` with no arguments. Verify **both** the configured and current size are `0x20000`. If different, stop and check the layout. Do not format, resize or reset settings for an upgrade.
3. In a **new private backup folder outside Git**, run the following PowerShell commands. Replace the example address with the current address. If Basic auth is enabled, add `--user admin` to each curl command and enter the password when prompted. Keep the device idle and avoid writes during backup.

```powershell
$base = 'http://192.168.4.1'
curl.exe -fsS "$base/api/fsblock" -o littlefs.bin
curl.exe -fsS "$base/api/lfs/index.html" -o index.html
curl.exe -fsS "$base/api/lfs/rennhund-openbeken.html.gz" -o rennhund-openbeken.html.gz
curl.exe -fsS "$base/api/flash/0-200000" -o socket-full.bin
Get-Item littlefs.bin,index.html,rennhund-openbeken.html.gz,socket-full.bin | Select-Object Name,Length
Get-FileHash littlefs.bin,index.html,rennhund-openbeken.html.gz,socket-full.bin
```

Check for errors. Expect 131,072 bytes for the filesystem and 2,097,152 for full flash. Check the game still opens as gzip. Omit curl's `--compressed` so the stored bytes are retained. The supplied files are 2,843 and 109,626 bytes respectively. Save any other files separately too. Treat all dumps as sensitive. A verified independent serial backup is preferable for recovery, especially if the web read fails or is incomplete.

## Install and configure

1. Download the **OpenBK7231N** firmware artifact from the [branch runs](https://github.com/philippbj/OpenBK7231T_App_WPA2-AP/actions?query=branch%3Arennhund-wpa2). Extract the ZIP. Compare `Get-FileHash .\*.rbl` to the included `SHA256SUMS`. Use the latest successful reviewed version, not a phase 2 or 3 build.
2. On the existing socket open `/ota`, choose the local file upload and select **only the .rbl**. Start OTA once. Maintain stable power until reboot and reconnection. Do not upload a ZIP, QIO, UA, another chip's firmware or a filesystem dump to OTA. Avoid all file writes during OTA. The installed bootloader and physical flash remain unverified.
3. Reconnect using the existing Wi-Fi settings. No AP secret is provisioned in the image. Stock behavior applies until configured, including an open setup network if no station SSID exists. Use a trusted isolated network. Visit `/index`, confirm the GPIO and metering configuration, then open `/cfg_wifi` and **Standalone WPA2 access point**. Enter the SSID, a unique strong passphrase and a permitted 2.4 GHz channel such as 6. Save, wait for confirmation, then restart from `/index`.
4. Join the new network, accept staying connected without internet, and open **http://192.168.4.1/** explicitly. There is no captive portal, DNS forwarding or internet sharing. The built-in interface works locally. The separately hosted OpenBeken Web App may need internet or a local copy.
5. For a gift, remove personal Wi-Fi and MQTT credentials, other secrets and unnecessary automation from the socket. Verify both station slots. Keep an independent web admin password if desired. HTTP authentication applies to the game too. Anyone with web admin access can operate the relay, read configuration and change firmware.

### Console alternative

```text
WPA_AP "Rennhund Plus" "<replace with a unique passphrase>" 6
WPA_AP off
```

These are separate operations. Run one, then restart. The first saves or replaces the profile. The second clears it and returns to the saved station settings at next boot. **An empty station SSID then opens an unsecured AP.** Configure station credentials first. The ordinary Wi-Fi form edits station settings separately. The protected profile takes priority until disabled. The legacy OpenAP command is blocked while protected mode is selected.

SSID length is 1–32 bytes. Passphrases are 8–63 printable ASCII characters. Quote fields containing spaces. Double quotes cannot be embedded. Channel is 1–13, default 1 when omitted. Invalid input leaves the last profile untouched. The shared tokenizer needs `TOKENIZER_ALLOW_QUOTES` for subsequent quoted fields. A dedicated bounded parser rejects unterminated quotes, overflow and extra fields and keeps dollar expressions literal.

The command is registered before startup scripts. It is idempotent and does not reboot the socket. Use it once rather than storing credentials in startup commands or `autoexec.bat`. A script can reapply its settings on each boot. Remove any such line before changing or disabling the AP. Network selection precedes the normal delayed scripts. A profile saved by those scripts takes effect on the following boot.

The new form posts directly to the authenticated Wi-Fi handler without including the key in the URL or HTML. The firmware truncates log messages at the command name. This does not secure console history, scripts, MQTT, raw flash, dumps or unencrypted HTTP. Avoid GET-based command tools and reused credentials. The passphrase is stored in cleartext in the configuration, like station credentials.

## Recovery, rollback and restoration

- **Forgotten AP key or failed AP startup** — with the enclosure closed and loads disconnected, interrupt four consecutive starts after the boot counter advances but before boot success. Leave the fifth boot powered. The firmware enters safe mode at more than four incomplete starts, counting the current boot. The default success threshold is five seconds and is configurable. Timing depends on the device. Wait for the open device-name AP, connect in a controlled area and open `http://192.168.4.1/cfg_wifi`. Save a replacement or disable WPA2, then use Restart on `/index`. Safe mode skips normal scripts, the REST API and the welcome page. The Wi-Fi form works independently of REST by design. Do not use Exit safe mode as a substitute for rebooting.
- **Security trade-off** — anyone who can repeatedly interrupt power can trigger recovery. Nearby clients can join the open network. Existing HTTP authentication still applies unless the existing flag to bypass it in safe mode is set. Reset or invalidation of the entire stock configuration can also restore open provisioning. Protect physical access and rotate any credentials submitted over an open connection. If web access is unavailable, use serial recovery.
- **Stock rollback** — save known station credentials, clear the protected profile and any WPA_AP script lines, then use the same local OTA procedure with [official OpenBK7231N 1.18.332](https://github.com/openshwprojects/OpenBK7231T_App/releases/download/1.18.332/OpenBK7231N_1.18.332.rbl). Its SHA-256 is `418894473d2f9d66c5ede19034879981302c6e34e0b1f09dbe51b83819acc79e`. Stock ignores the custom profile and redirects root to `/index`. Recheck settings, calibration and files.
- **Serial recovery** — disconnect mains completely before opening or connecting UART. Only use an appropriate isolated low-voltage setup with the [BK7231 GUI flash tool](https://github.com/openshwprojects/BK7231GUIFlashTool) and the [BK7231N instructions](../FLASHING.md). Back up the entire device first. The standard QIO image starts at physical 0 and replaces the bootloader. UA is the packaged application at physical `0x11000`, for tools explicitly supporting that format and offset. Avoid full-chip erasure. Only restore full dumps to their original device.
- **Missing files** — first verify the mounted 128 KiB filesystem. Restore only missing files using the LittleFS file manager or the two individual POST commands below from the backup folder. Upload the game before the welcome page. The stock file upload path can create a filesystem on mount failure, so do not use it to troubleshoot a failed mount. Verify downloaded hashes afterward.
- **Damaged filesystem** — only with a verified same-device 131,072-byte block backup and the same configured size, use the separate block restore below. It replaces the entire volume. Stop scripts and writes first. The handler unmounts and remounts without formatting. Check the returned size and reboot. If the size setting was lost or the device cannot mount afterward, stop and recover from the verified backup.

```powershell
# Individual file restoration on a mounted volume
curl.exe -fsS --data-binary '@rennhund-openbeken.html.gz' "$base/api/lfs/rennhund-openbeken.html.gz"
curl.exe -fsS --data-binary '@index.html' "$base/api/lfs/index.html"
```

```powershell
# Alternative whole-volume restore only after the checks above
if ((Get-Item littlefs.bin).Length -ne 131072) { throw 'Incorrect backup size' }
curl.exe -fsS --data-binary '@littlefs.bin' "$base/api/fsblock"
```

## Source and build review

The [release baseline](https://github.com/openshwprojects/OpenBK7231T_App/tree/1.18.332) is `c8aaa90`. The branch replaces the multiplatform workflow with one Ubuntu 22.04 default build, using the release Makefile, pinned Berry and SDK submodules, SDK GCC 4.9 and original packager. The Makefile downloads mbedTLS v2.28.5. No driver was removed. Pushes build automatically. The file declares manual dispatch, but [GitHub requires the workflow on the default branch](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow) for manual triggering. The fork's default branch was left unchanged. Re-run a completed run if needed.

| Phase | GitHub Actions | RBL bytes |
|---|---|---:|
| Unchanged application | [833e08f](https://github.com/philippbj/OpenBK7231T_App_WPA2-AP/actions/runs/52980056020) | 525,008 |
| Welcome only | [5d0c28a](https://github.com/philippbj/OpenBK7231T_App_WPA2-AP/actions/runs/52980415047) | 525,216 |
| Initial WPA2 | [b106b90](https://github.com/philippbj/OpenBK7231T_App_WPA2-AP/actions/runs/52981001376) | 527,152 |
| Recovery and package checks | [d3cf670](https://github.com/philippbj/OpenBK7231T_App_WPA2-AP/actions/runs/52981552206) | 527,312 |

The reviewed recovery build has 105 compiler warning lines matching the baseline after removing line numbers. These include existing SDK warnings. Host tests exercise command parsing. A mocked form submission checked the generated POST and disable requests. None of these tests establish radio behavior or electrical operation.

- [Root handler](../src/httpserver/http_fns.c) uses `ENABLE_LFS_WELCOME` and a read-only regular-file check after existing HTTP authentication. No global HTTP override or embedded HTML. Disabling either custom flag at compile time removes that feature.
- [PR #1927](https://github.com/openshwprojects/OpenBK7231T_App/pull/1927) inspired the command and SoftAP setup. This implementation avoids its nullable key copy, key logging, unchecked lengths and channel conversion. [The HAL](../src/hal/bk7231/hal_wifi_bk7231.c) starts the SDK AP directly and checks reported cipher, key, SSID, DHCP flag, channel and IP. A mismatch requests shutdown. [Boot logic](../src/user_main.c) suppresses open and station retries even on failure. Safe mode deliberately bypasses the profile.
- [SDK WLAN](https://github.com/openshwprojects/OpenBK7231N/blob/a24675411ad4e20e476686184bbd0a77b5ab9803/platforms/bk7231n/bk7231n_os/beken378/func/wlan_ui/wlan_ui.c) selects open below eight bytes and WPA2 AES otherwise. [Hostapd](https://github.com/openshwprojects/OpenBK7231N/blob/a24675411ad4e20e476686184bbd0a77b5ab9803/platforms/bk7231n/bk7231n_os/beken378/func/hostapd-2.5/hostapd/main_none.c) maps this to WPA2-PSK with CCMP. The DHCP flag is configuration readback, not proof of a lease.
- The [configuration record](../src/new_pins.h) uses 102 previously reserved bytes at the end and retains its 3,584-byte size, existing offsets and checksum mechanism. Other releases could repurpose this space. Back up before any future change.

### Physical flash ranges

Addresses below use **exclusive ends**. Compare the [SDK table](https://github.com/openshwprojects/OpenBK7231N/blob/a24675411ad4e20e476686184bbd0a77b5ab9803/platforms/bk7231n/bk7231n_os/beken378/func/user_driver/BkDriverFlash.c), [OTA writer](../src/hal/bk7231/hal_ota_bk7231.c), [LittleFS](../src/littlefs/our_lfs.h) and [EasyFlash](../libraries/easyflash/inc/ef_cfg.h).

| Start | End | Purpose |
|---|---|---|
| 0x000000 | 0x011000 | Bootloader, 68 KiB physical |
| 0x011000 | 0x132000 | Nominal SDK application. Use 0x12A000 as conservative end |
| 0x12A000 | 0x1D0000 | Nominal OTA slot, 664 KiB |
| 0x12A000 | 0x1B0000 | OTA area before the expanded volume, 536 KiB |
| 0x1B0000 | 0x1D0000 | LittleFS at 128 KiB. Stock 32 KiB starts at 0x1C8000 |
| 0x1D0000 | 0x1D1000 | RF calibration sector |
| 0x1D1000 | 0x1D2000 | NET_PARAM, OpenBeken configuration, GPIO, meter calibration and AP profile |
| 0x1D2000 | 0x1E5000 | Outside identified allocations. Preserve |
| 0x1E5000 | 0x1ED000 | EasyFlash environment including boot counters and saved variables |
| 0x1ED000 | 0x200000 | Remaining device-specific space. Preserve |

The SDK application and OTA entries overlap by 32 KiB. The reviewed package contains 836,305 raw application bytes within 1,083,136 logical bytes. With CRC and padding, UA occupies 1,150,832 bytes. QIO is 1,220,464 bytes and ends 144 bytes before OTA. This small physical gap reflects fixed packaging. The RBL writes through exclusive end `0x1AB000` after 4 KiB rounding, leaving 20,480 bytes before LittleFS.

**Future OTA can overwrite LittleFS.** The stock REST writer checks the nominal partition end, not the current filesystem start. Never exceed **548,864 RBL bytes** with this layout. CI checks the three files, RBL lengths, raw capacity and matching QIO/UA sections. It does not constrain another firmware's OTA writer or prove what an installed bootloader erases. No partition, driver, calibration or automatic formatting changes were made.

## Physical-device checklist

- [ ] Use the spare first. Verify backups, original calibration, boot success timing and GPIO settings. Apply only the reviewed RBL.
- [ ] Verify the advertised network uses WPA2-Personal and CCMP on the selected channel. Forget cached credentials. Reject no password and a wrong password, accept the correct one. Watch for any transient open AP during normal boots.
- [ ] Obtain a DHCP lease in 192.168.4.0/24 with gateway 192.168.4.1. Test reconnect, two clients, several full power cycles with time to mark boot success and at least five minutes offline without the home router.
- [ ] Check HTTP authentication on root, native pages, Wi-Fi form and REST. Verify `/` redirects once to `/api/lfs/index.html`. Test both links, gzip game loading, input, sound and gameplay without internet. Check `/index`, `/index?native=1`, `/index?state=1`, `/cfg` and live updates.
- [ ] Check 128 KiB capacity and hashes. Upload, read and delete a disposable file. After backup, remove only `index.html` and confirm root returns to `/index`. Restore it and check the welcome page returns. Test unmounted fallback only when no files are in use.
- [ ] Verify relay, physical button, startup state and metering against the original readings with an appropriate load. Check voltage, current, power, energy retention, existing startup commands, autoexec and REST.
- [ ] Change the AP name, password and channel. Reject short/long keys, malformed quotes and invalid channels without losing the previous profile. Check logs for secrets. Confirm OpenAP cannot override protected mode. Disable WPA2, test station mode, then re-enable.
- [ ] Test safe mode, root fallback, password replacement via `/cfg_wifi`, restart and normal protected boot. Verify the open recovery network disappears. Test another OTA and stock rollback on the spare, then verify settings and LittleFS again.
