
# Modified from https://github.com/ayushsharma82/ElegantOTA
#
# Requires Python (sudo apt install python3-pip) and then create a virtual environment:
#  cd scripts
#  python3 -m venv venv
#  source ./venv/bin/activate
#  pip install -r requirements.txt
#
# Run using for example:
#  python3 upload_cli.py -i 10.10.10.175 -f ../build/firmware/EMS-ESP-3_7_0-dev_34-ESP32S3-16MB+.bin
#
# scripts/upload.py uses the same code for uploads from PlatformIO.
#
# Prefer a numeric IP over .local - mDNS (especially under WSL2) adds latency
# and can stall on IPv6 before falling back to IPv4.

import argparse
import hashlib
import socket
import sys
import threading
import time
from pathlib import Path
from urllib.parse import urlparse

import requests
from requests.adapters import HTTPAdapter
from requests_toolbelt import MultipartEncoder, MultipartEncoderMonitor
from termcolor import cprint
from tqdm import tqdm

USER_AGENT = 'Mozilla/5.0 (X11; Ubuntu; Linux x86_64; rv:109.0) Gecko/20100101 Firefox/118.0'
UPLOAD_BLOCK_SIZE = 16 * 1024
# Kept small, the progress bar counts bytes as soon as they're in this buffer.
UPLOAD_SNDBUF = 64 * 1024


def print_success(x):
    cprint(x, 'green')


def print_fail(x):
    cprint(f'Error: {x}', 'red')


UPLOAD_ERRORS = {
    400: "The device didn't accept the file. It isn't a firmware file, or the upload was cut off.",
    401: "The device didn't accept the sign-in. Check the username and password (-u and -p, or custom_username and "
         "custom_password in pio_local.ini).",
    403: "This user isn't an admin. Use an admin user (-u and -p, or custom_username and custom_password in pio_local.ini).",
    409: "The device is running the Recovery app, which can't install a recovery image into itself. "
         "Start EMS-ESP from the Recovery UI first, then upload again.",
    412: "The device refused it because it isn't an official EMS-ESP build. Firmware from 2 Nov 2026 onwards installs it anyway "
         "when uploaded with this script. An older 3.9.0 dev build only accepts it after running 'allow unsigned' in its console, "
         "or flash it over USB once.",
    423: "Another upload or update is running on the device. Try again when it has finished.",
    428: "The device asked for the password again. Upload again.",
    500: "The device couldn't install the file. It may be built for a different board (for example an S3 build on an ESP32), "
         "or the MD5 didn't match. The device's log says why.",
    507: "The file doesn't fit in the device's firmware partition.",
}


def upload_error(code):
    return f"Upload failed (HTTP {code}). " + UPLOAD_ERRORS.get(code, "The device's log says why.")


def resolve_ipv4(host):
    """Resolve hostname to IPv4 so we skip mDNS/IPv6 retries on every request."""
    if host.startswith('['):
        return host
    if ':' in host and host.count(':') == 1:
        host = host.rsplit(':', 1)[0]
    try:
        socket.inet_pton(socket.AF_INET, host)
        return host
    except OSError:
        pass
    infos = socket.getaddrinfo(host, 80, socket.AF_INET, socket.SOCK_STREAM)
    if not infos:
        raise socket.gaierror(f'No IPv4 address for {host}')
    return infos[0][4][0]


class FastHTTPAdapter(HTTPAdapter):
    """Larger write chunks and socket send buffer for streaming POSTs."""

    def init_poolmanager(self, connections, maxsize, block=False, **pool_kwargs):
        socket_options = [
            (socket.IPPROTO_TCP, socket.TCP_NODELAY, 1),
            (socket.SOL_SOCKET, socket.SO_SNDBUF, UPLOAD_SNDBUF),
        ]
        pool_kwargs.setdefault('socket_options', socket_options)
        pool_kwargs.setdefault('blocksize', UPLOAD_BLOCK_SIZE)
        super().init_poolmanager(connections, maxsize, block=block, **pool_kwargs)


def build_headers(host_ip, emsesp_url, access_token=None):
    """Headers used for all requests."""
    headers = {
        'Host': host_ip,
        'User-Agent': USER_AGENT,
        'Accept': '*/*',
        'Accept-Language': 'en-US',
        'Referer': emsesp_url,
        'Content-Type': 'application/json',
        'Connection': 'keep-alive'
    }
    if access_token:
        headers['Authorization'] = f'Bearer {access_token}'
    return headers


def post_file(session, upload_url, host_ip, emsesp_url, access_token, filename, data, progress_desc=None, terminal=None):
    """POST one multipart file to /rest/uploadFile (WebUI-compatible). The progress bar goes to terminal, or stderr."""
    encoder = MultipartEncoder(fields={
        'file': (filename, data, 'application/octet-stream')
    })

    bar = None
    done = threading.Event()
    if progress_desc is not None:
        bar = tqdm(
            file=terminal,
            desc=progress_desc,
            total=encoder.len,
            dynamic_ncols=True,
            unit='B',
            unit_scale=True,
            unit_divisor=1024
        )
        monitor = MultipartEncoderMonitor(encoder)
        status_headers = build_headers(host_ip, emsesp_url, access_token)

        def show_progress():
            # The device reports the percentage it has written as status 100 + percentage. Older firmware and
            # Recovery don't, then show the bytes sent. A VPN or proxy can take those much faster than the device.
            reported = False
            with requests.Session() as status_session:
                while not done.wait(1):
                    try:
                        status = status_session.get(
                            f"{emsesp_url}/rest/systemStatus", headers=status_headers, timeout=3).json()['status']
                    except (requests.RequestException, ValueError, KeyError):
                        status = 0
                    if status > 100:
                        reported = True
                        bar.n = monitor.len * (status - 100) // 100
                    elif not reported and time.perf_counter() - started > 3:
                        bar.n = monitor.bytes_read
                        if bar.n == monitor.len:
                            bar.set_description_str('Sent, waiting for the device', refresh=False)
                    bar.refresh()

        progress = threading.Thread(target=show_progress, daemon=True)
        body = monitor
        content_type = monitor.content_type
        content_length = monitor.len
    else:
        body = encoder
        content_type = encoder.content_type
        content_length = encoder.len

    headers = build_headers(host_ip, emsesp_url, access_token)
    headers.update({
        'Content-Type': content_type,
        'Content-Length': str(content_length),
        'Origin': emsesp_url
    })

    started = time.perf_counter()
    if bar is not None:
        progress.start()
    try:
        response = session.post(upload_url, data=body, headers=headers, timeout=None)
        elapsed = time.perf_counter() - started
    finally:
        done.set()
        if bar is not None:
            progress.join()
    if bar is not None:
        if response.status_code == 200:
            bar.n = encoder.len
        bar.close()
    return response, encoder.len, elapsed


def upload(ip, username, password, filename, firmware, terminal=None):
    """Upload firmware to an EMS-ESP device and restart it. Prints what goes wrong and returns False then."""
    host_name = urlparse(f"http://{ip}").hostname or ip
    try:
        host_ip = resolve_ipv4(host_name)
    except OSError as e:
        print_fail(f"Could not resolve {host_name} to IPv4: {e}")
        return False

    if host_ip != host_name:
        print_success(f"Resolved {host_name} -> {host_ip}")

    emsesp_url = f"http://{host_ip}"
    session = requests.Session()
    session.mount('http://', FastHTTPAdapter(pool_connections=2, pool_maxsize=2))

    try:
        response = session.post(
            f"{emsesp_url}/rest/signIn",
            json={"username": username, "password": password},
            headers=build_headers(host_ip, emsesp_url),
            timeout=15)
        if response.status_code != 200:
            print_fail(f"Authentication failed (code {response.status_code})")
            return False

        access_token = response.json().get('access_token')
        headers = build_headers(host_ip, emsesp_url, access_token)

        # recovery also has /rest/signIn. EMS-ESP serves the SPA (HTTP 200 HTML) for unknown
        # paths, so only treat it as Recovery when the JSON body has recovery_version
        running_recovery = False
        try:
            probe = session.get(f"{emsesp_url}/rest/recovery/status", headers=headers, timeout=15)
            running_recovery = (
                probe.status_code == 200 and 'recovery_version' in probe.json())
        except ValueError:
            pass
        print_success(
            "Authentication with Recovery successful" if running_recovery
            else "Authentication with EMS-ESP successful")

        # firmware uploads need the password entered again (404 on firmware older than 3.10.0)
        response = session.post(
            f"{emsesp_url}/rest/confirmPassword",
            json={"password": password},
            headers=headers,
            timeout=15)
        if response.status_code not in (200, 404):
            print_fail(f"Password confirmation failed (code {response.status_code})")
            return False

        if running_recovery and 'recovery' in filename.lower():
            print_fail(UPLOAD_ERRORS[409])
            return False

        md5 = hashlib.md5(firmware).hexdigest()
        # Device enables MD5 check only after a file whose name ends in .md5
        # (same as the WebUI). An ElegantOTA "MD5" form field is ignored.
        md5_name = Path(filename).with_suffix('.md5').name
        upload_url = f"{emsesp_url}/rest/uploadFile?custom=1"  # you chose the file, so install it even if it's a custom build

        print(f"Uploading MD5 ({md5})")
        response, _, _ = post_file(
            session, upload_url, host_ip, emsesp_url, access_token,
            md5_name, (md5 + '\n').encode('ascii'))
        if response.status_code != 200:
            print_fail(upload_error(response.status_code))
            return False
        print_success("MD5 accepted")

        print(f"Uploading firmware ({filename})", flush=True)
        response, size, elapsed = post_file(
            session, upload_url, host_ip, emsesp_url, access_token,
            filename, firmware, progress_desc='Upload Progress', terminal=terminal)
        print()
        if response.status_code != 200:
            print_fail(upload_error(response.status_code))
            return False

        kibs = (size / 1024) / elapsed if elapsed > 0 else 0
        try:
            is_recovery = response.json().get('recovery', False)
        except ValueError:
            is_recovery = False
        if is_recovery:
            # EMS-ESP wrote it into the factory partition and keeps running, there's nothing to restart into
            print_success(
                f"Recovery installed in the boot partition ({kibs:.0f} KiB/s in {elapsed:.1f}s). EMS-ESP keeps running.")
            return True

        print_success(
            f"Upload successful ({kibs:.0f} KiB/s in {elapsed:.1f}s). Rebooting device.")
        try:
            response = session.get(f"{emsesp_url}/api/system/restart", headers=headers, timeout=10)
            if response.status_code != 200:
                print_fail(f"Restart failed (code {response.status_code})")
        except requests.RequestException:
            pass  # the device often drops the connection as it reboots
        return True

    except requests.RequestException as e:
        print_fail(f"Network error: {e}")
        return False
    finally:
        session.close()


def main():
    parser = argparse.ArgumentParser(description="EMS-ESP Firmware Upload")
    parser.add_argument("-f", "--file", metavar="FILE",
                        required=True, type=Path, help="firmware file")
    parser.add_argument("-i", "--ip", metavar="IP", type=str,
                        default="ems-esp.local", help="IP address of EMS-ESP")
    parser.add_argument("-u", "--username", metavar="USERNAME",
                        type=str, default="admin", help="admin user")
    parser.add_argument("-p", "--password", metavar="PASSWORD",
                        type=str, default="admin", help="admin password")
    args = parser.parse_args()

    print("\nEMS-ESP Firmware Upload")
    try:
        firmware = args.file.read_bytes()
    except OSError as e:
        print_fail(f"Could not read the file: {e}")
        return 1
    return 0 if upload(args.ip, args.username, args.password, args.file.name, firmware) else 1


if __name__ == "__main__":
    sys.exit(main())
